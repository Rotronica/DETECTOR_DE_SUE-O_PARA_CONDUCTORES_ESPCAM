/*
 * Sketch de Prueba Mejorado para Detección de Rostros y Ojos
 * Con configuración optimizada para mejores landmarks
 */

#include "esp_camera.h"
#include "fd_forward.h"
#include "fr_forward.h"

// Select camera model
#define CAMERA_MODEL_AI_THINKER

#include "camera_pins.h"

// Configuración MTMN optimizada para detección de rostros
static mtmn_config_t mtmn_config = {0};

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("=== PRUEBA DETECCIÓN MEJORADA DE ROSTROS Y OJOS ===");
  Serial.println("ESP32 iniciado correctamente!");
  Serial.printf("Chip ID: %06X\n", (uint32_t)(ESP.getEfuseMac() >> 32));
  Serial.printf("Flash Size: %d bytes\n", ESP.getFlashChipSize());
  Serial.printf("Free Heap: %d bytes\n", ESP.getFreeHeap());
  
  // Configurar cámara con mejor resolución
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  
  if(psramFound()){
    config.frame_size = FRAMESIZE_VGA;  // 640x480 para mejor detección
    config.jpeg_quality = 10;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_SVGA;  // 800x600 para mejor detección
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }

  Serial.println("Inicializando cámara...");
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    return;
  } else {
    Serial.println("✅ Camera init successful!");
    
    sensor_t * s = esp_camera_sensor_get();
    if (s) {
      Serial.printf("Sensor PID: 0x%02X\n", s->id.PID);
      Serial.printf("Sensor VER: 0x%02X\n", s->id.VER);
    }
  }
  
  // Configuración MTMN optimizada para mejores landmarks
  mtmn_config.type = FAST;
  mtmn_config.min_face = 80;  // Rostros más grandes para mejor precisión
  mtmn_config.pyramid = 0.707;
  mtmn_config.pyramid_times = 4;
  mtmn_config.p_threshold.score = 0.6;  // Umbral más alto para mayor precisión
  mtmn_config.p_threshold.nms = 0.7;
  mtmn_config.p_threshold.candidate_number = 20;
  mtmn_config.r_threshold.score = 0.7;  // Umbral más alto para mayor precisión
  mtmn_config.r_threshold.nms = 0.7;
  mtmn_config.r_threshold.candidate_number = 10;
  mtmn_config.o_threshold.score = 0.7;  // Umbral más alto para mayor precisión
  mtmn_config.o_threshold.nms = 0.7;
  mtmn_config.o_threshold.candidate_number = 1;
  
  Serial.println("=== CONFIGURACIÓN MTMN OPTIMIZADA ===");
  Serial.printf("Tipo: %s\n", (mtmn_config.type == FAST) ? "FAST" : "NORMAL");
  Serial.printf("Tamaño mínimo de rostro: %d\n", mtmn_config.min_face);
  Serial.printf("Umbral P: %.2f\n", mtmn_config.p_threshold.score);
  Serial.printf("Umbral R: %.2f\n", mtmn_config.r_threshold.score);
  Serial.printf("Umbral O: %.2f\n", mtmn_config.o_threshold.score);
  Serial.println("=====================================");
  
  Serial.println("💡 INSTRUCCIONES:");
  Serial.println("1. Mantén una distancia de 40-60 cm de la cámara");
  Serial.println("2. Asegúrate de tener buena iluminación");
  Serial.println("3. Mira directamente a la cámara");
  Serial.println("4. Mantén tu rostro centrado y completo en el frame");
  Serial.println("5. Los landmarks de ojos deben estar separados por >20 píxeles");
  Serial.println("=========================");
}

void loop() {
  Serial.println("Capturando imagen para detección...");
  
  camera_fb_t * fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Camera capture failed");
    delay(2000);
    return;
  }
  
  Serial.printf("Frame capturado: %dx%d, formato: %d, len: %d\n", 
               fb->width, fb->height, fb->format, fb->len);
  
  // Convertir a RGB888 para detección
  dl_matrix3du_t *image_matrix = dl_matrix3du_alloc(1, fb->width, fb->height, 3);
  if (!image_matrix) {
    Serial.println("dl_matrix3du_alloc failed");
    esp_camera_fb_return(fb);
    delay(2000);
    return;
  }
  
  if(!fmt2rgb888(fb->buf, fb->len, fb->format, image_matrix->item)){
    Serial.println("fmt2rgb888 failed");
    dl_matrix3du_free(image_matrix);
    esp_camera_fb_return(fb);
    delay(2000);
    return;
  }
  
  esp_camera_fb_return(fb);
  
  // Detectar rostros
  Serial.println("Detectando rostros...");
  box_array_t *net_boxes = face_detect(image_matrix, &mtmn_config);
  
  if (net_boxes) {
    Serial.printf("✅ Rostros detectados: %d\n", net_boxes->len);
    
    for (int i = 0; i < net_boxes->len; i++) {
      Serial.printf("Rostro %d:\n", i);
      Serial.printf("  Box: (%.1f, %.1f, %.1f, %.1f)\n", 
                   net_boxes->box[i].box_p[0], net_boxes->box[i].box_p[1],
                   net_boxes->box[i].box_p[2], net_boxes->box[i].box_p[3]);
      Serial.printf("  Score: %.3f\n", net_boxes->score[i]);
      
      if (net_boxes->landmark) {
        Serial.printf("  Landmarks disponibles: SÍ\n");
        Serial.printf("    Ojo izquierdo: (%.1f, %.1f)\n", 
                     net_boxes->landmark[i].landmark_p[0], 
                     net_boxes->landmark[i].landmark_p[1]);
        Serial.printf("    Ojo derecho: (%.1f, %.1f)\n", 
                     net_boxes->landmark[i].landmark_p[2], 
                     net_boxes->landmark[i].landmark_p[3]);
        Serial.printf("    Nariz: (%.1f, %.1f)\n", 
                     net_boxes->landmark[i].landmark_p[4], 
                     net_boxes->landmark[i].landmark_p[5]);
        
        // Calcular distancia entre ojos para verificar landmarks
        float eye_distance = abs(net_boxes->landmark[i].landmark_p[2] - net_boxes->landmark[i].landmark_p[0]);
        Serial.printf("    Distancia entre ojos: %.1f píxeles\n", eye_distance);
        
        if (eye_distance > 20) {
          Serial.println("    ✅ Landmarks de ojos válidos");
          
          // Calcular ratios para detección de ojos cerrados
          float left_eye_y = net_boxes->landmark[i].landmark_p[1];
          float right_eye_y = net_boxes->landmark[i].landmark_p[3];
          float nose_y = net_boxes->landmark[i].landmark_p[5];
          
          float left_eye_to_nose = abs(left_eye_y - nose_y);
          float right_eye_to_nose = abs(right_eye_y - nose_y);
          float face_height = abs(nose_y - min(left_eye_y, right_eye_y));
          
          if (face_height > 0) {
            float left_ratio = left_eye_to_nose / face_height;
            float right_ratio = right_eye_to_nose / face_height;
            
            Serial.printf("    Ratios - Izquierdo: %.3f, Derecho: %.3f\n", left_ratio, right_ratio);
            
            // Umbral simple para detección
            float threshold = 0.15;
            bool left_closed = left_ratio < threshold;
            bool right_closed = right_ratio < threshold;
            
            Serial.printf("    Estado - Izquierdo: %s, Derecho: %s\n", 
                         left_closed ? "CERRADO" : "ABIERTO",
                         right_closed ? "CERRADO" : "ABIERTO");
          }
        } else {
          Serial.println("    ⚠️ Landmarks de ojos muy cercanos (posible error)");
          Serial.println("    💡 Sugerencias:");
          Serial.println("      - Aumenta la distancia a la cámara");
          Serial.println("      - Mejora la iluminación");
          Serial.println("      - Centra mejor tu rostro");
        }
      } else {
        Serial.printf("  Landmarks disponibles: NO\n");
      }
    }
    
    // Liberar memoria
    free(net_boxes->score);
    free(net_boxes->box);
    free(net_boxes->landmark);
    free(net_boxes);
  } else {
    Serial.println("❌ No se detectaron rostros");
    Serial.println("💡 Sugerencias:");
    Serial.println("   - Asegúrate de estar bien iluminado");
    Serial.println("   - Mira directamente a la cámara");
    Serial.println("   - Mantén una distancia de 40-60 cm");
    Serial.println("   - Verifica que tu rostro esté completo en el frame");
  }
  
  dl_matrix3du_free(image_matrix);
  
  Serial.println("Esperando 5 segundos para próxima captura...");
  delay(5000);
} 