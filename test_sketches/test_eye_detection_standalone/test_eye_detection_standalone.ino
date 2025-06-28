#include "esp_camera.h"
#include "fd_forward.h"
#include "fr_forward.h"

// Configuración de pines para ESP32-CAM AI-Thinker
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// Configuración de detección facial
#define FACE_WIDTH_320 320
#define FACE_HEIGHT_240 240
#define FACE_WIDTH_160 160
#define FACE_HEIGHT_120 120

// Configuración de detección de ojos
#define EYE_REGION_HEIGHT_RATIO 0.15  // 15% de la altura del rostro
#define EYE_REGION_Y_RATIO 0.25       // 25% desde la parte superior del rostro
#define LEFT_EYE_X_RATIO 0.25         // 25% del ancho del rostro
#define RIGHT_EYE_X_RATIO 0.75        // 75% del ancho del rostro

// Umbrales para detección de ojos cerrados
#define EYE_CLOSED_THRESHOLD 0.3      // Umbral para considerar ojos cerrados
#define EYE_SYMMETRY_THRESHOLD 0.1    // Umbral para simetría entre ojos

// Variables globales
static mtmn_config_t mtmn_config = {0};
static int8_t detection_enabled = 1;
static int8_t recognition_enabled = 0;
static int8_t is_enrolling = 0;
static face_recognition_state_t recognition_state = {0};

// Variables para calibración
static bool calibration_mode = false;
static float eye_closed_threshold = EYE_CLOSED_THRESHOLD;
static float eye_symmetry_threshold = EYE_SYMMETRY_THRESHOLD;
static int calibration_samples = 0;
static float calibration_sum_left = 0;
static float calibration_sum_right = 0;

void setup() {
    Serial.begin(115200);
    Serial.println("=== SISTEMA DE DETECCIÓN DE OJOS CERRADOS STANDALONE ===");
    
    // Configurar cámara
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
    
    // Configuración para mejor calidad de detección
    config.frame_size = FRAMESIZE_VGA;  // 640x480
    config.jpeg_quality = 10;           // Calidad alta
    config.fb_count = 2;
    
    // Inicializar cámara
    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("Error al inicializar cámara: 0x%x", err);
        return;
    }
    
    // Configurar detección facial
    mtmn_config.type = FAST;
    mtmn_config.min_face = 80;
    mtmn_config.pyramid = 0.7;
    mtmn_config.pyramid_times = 4;
    mtmn_config.p_threshold.score = 0.6;
    mtmn_config.p_threshold.nms = 0.7;
    mtmn_config.p_threshold.candidate_number = 20;
    mtmn_config.r_threshold.score = 0.7;
    mtmn_config.r_threshold.nms = 0.7;
    mtmn_config.r_threshold.candidate_number = 10;
    mtmn_config.o_threshold.score = 0.7;
    mtmn_config.o_threshold.nms = 0.7;
    mtmn_config.o_threshold.candidate_number = 1;
    
    Serial.println("✅ Cámara inicializada correctamente");
    Serial.println("✅ Detección facial configurada");
    Serial.println("=== INICIANDO DETECCIÓN DE OJOS CERRADOS ===");
    Serial.println("Instrucciones:");
    Serial.println("1. Colócate a ~50-80cm de la cámara");
    Serial.println("2. Asegúrate de tener buena iluminación");
    Serial.println("3. Mantén tu rostro centrado");
    Serial.println("4. El sistema detectará automáticamente cuando cierres los ojos");
    Serial.println("Comandos disponibles:");
    Serial.println("  calibrate/cal - Iniciar calibración");
    Serial.println("  threshold - Mostrar umbrales actuales");
    Serial.println("  help - Mostrar ayuda");
    Serial.println();
}

// Función para analizar la región de los ojos en la imagen (simplificada)
float analyze_eye_region_simple(camera_fb_t *fb, int eye_x, int eye_y, int region_size) {
    if (!fb || !fb->buf) return 0.0;
    
    // Calcular límites de la región
    int start_x = max(0, eye_x - region_size/2);
    int end_x = min(fb->width - 1, eye_x + region_size/2);
    int start_y = max(0, eye_y - region_size/2);
    int end_y = min(fb->height - 1, eye_y + region_size/2);
    
    // Análisis simple basado en el brillo promedio de la región
    // Los ojos cerrados tienden a ser más oscuros que los abiertos
    long total_brightness = 0;
    int pixel_count = 0;
    
    for (int y = start_y; y <= end_y; y++) {
        for (int x = start_x; x <= end_x; x++) {
            int pixel_index = y * fb->width + x;
            if (pixel_index < fb->len) {
                // Convertir YUV a brillo (aproximación simple)
                uint8_t pixel = fb->buf[pixel_index];
                total_brightness += pixel;
                pixel_count++;
            }
        }
    }
    
    if (pixel_count == 0) return 0.0;
    
    float avg_brightness = (float)total_brightness / pixel_count;
    return avg_brightness / 255.0; // Normalizar a 0-1
}

// Función para detectar ojos cerrados usando análisis de imagen simplificado
bool detect_eyes_closed_simple(box_array_t *boxes, camera_fb_t *fb) {
    if (!boxes || boxes->len == 0 || !fb) return false;
    
    for (int i = 0; i < boxes->len; i++) {
        // Obtener coordenadas del rostro
        int face_x = (int)boxes->box[i].box_p[0];
        int face_y = (int)boxes->box[i].box_p[1];
        int face_w = (int)boxes->box[i].box_p[2] - face_x + 1;
        int face_h = (int)boxes->box[i].box_p[3] - face_y + 1;
        
        Serial.printf("Rostro detectado: (%d, %d, %d, %d)\n", face_x, face_y, face_w, face_h);
        
        // Calcular regiones de los ojos basadas en la geometría del rostro
        int eye_region_y = face_y + (int)(face_h * EYE_REGION_Y_RATIO);
        int eye_region_height = (int)(face_h * EYE_REGION_HEIGHT_RATIO);
        int eye_center_y = eye_region_y + eye_region_height / 2;
        
        int left_eye_x = face_x + (int)(face_w * LEFT_EYE_X_RATIO);
        int right_eye_x = face_x + (int)(face_w * RIGHT_EYE_X_RATIO);
        
        Serial.printf("Regiones de ojos calculadas:\n");
        Serial.printf("  Ojo izquierdo: (%d, %d)\n", left_eye_x, eye_center_y);
        Serial.printf("  Ojo derecho: (%d, %d)\n", right_eye_x, eye_center_y);
        
        // Tamaño de la región a analizar (ajustar según resolución)
        int region_size = max(20, min(face_w, face_h) / 8);
        
        // Analizar cada ojo
        float left_eye_brightness = analyze_eye_region_simple(fb, left_eye_x, eye_center_y, region_size);
        float right_eye_brightness = analyze_eye_region_simple(fb, right_eye_x, eye_center_y, region_size);
        
        Serial.printf("Análisis de brillo - Ojo izquierdo: %.3f, Ojo derecho: %.3f\n", 
                     left_eye_brightness, right_eye_brightness);
        
        // Verificar si hay landmarks disponibles para comparación
        if (boxes->landmark) {
            int left_eye_landmark_x = (int)boxes->landmark[i].landmark_p[0];
            int left_eye_landmark_y = (int)boxes->landmark[i].landmark_p[1];
            int right_eye_landmark_x = (int)boxes->landmark[i].landmark_p[2];
            int right_eye_landmark_y = (int)boxes->landmark[i].landmark_p[3];
            
            int landmark_distance = abs(right_eye_landmark_x - left_eye_landmark_x);
            Serial.printf("Landmarks disponibles - Distancia: %d píxeles\n", landmark_distance);
            
            if (landmark_distance > 20) {
                Serial.println("✅ Landmarks válidos - usando landmarks para análisis");
                // Usar landmarks si son válidos
                left_eye_brightness = analyze_eye_region_simple(fb, left_eye_landmark_x, left_eye_landmark_y, region_size);
                right_eye_brightness = analyze_eye_region_simple(fb, right_eye_landmark_x, right_eye_landmark_y, region_size);
                Serial.printf("Análisis con landmarks - Ojo izquierdo: %.3f, Ojo derecho: %.3f\n", 
                             left_eye_brightness, right_eye_brightness);
            } else {
                Serial.println("⚠️ Landmarks inválidos - usando método geométrico");
            }
        } else {
            Serial.println("ℹ️ No hay landmarks disponibles - usando método geométrico");
        }
        
        // Calcular simetría entre ojos
        float eye_symmetry = abs(left_eye_brightness - right_eye_brightness);
        
        // Detectar si los ojos están cerrados
        // Ojos cerrados = menor brillo (más oscuro)
        bool left_eye_closed = left_eye_brightness < eye_closed_threshold;
        bool right_eye_closed = right_eye_brightness < eye_closed_threshold;
        bool eyes_symmetrical = eye_symmetry < eye_symmetry_threshold;
        
        bool both_eyes_closed = left_eye_closed && right_eye_closed && eyes_symmetrical;
        
        Serial.printf("Detección - Izquierdo cerrado: %s, Derecho cerrado: %s, Simetría: %.3f, Ambos: %s\n",
                     left_eye_closed ? "SÍ" : "NO",
                     right_eye_closed ? "SÍ" : "NO",
                     eye_symmetry,
                     both_eyes_closed ? "SÍ" : "NO");
        
        // Procesar calibración si está activa
        if (calibration_mode) {
            calibration_sum_left += left_eye_brightness;
            calibration_sum_right += right_eye_brightness;
            calibration_samples++;
            
            Serial.printf("Calibración: muestra %d/10 - Izquierdo: %.3f, Derecho: %.3f\n", 
                         calibration_samples, left_eye_brightness, right_eye_brightness);
            
            if (calibration_samples >= 10) {
                // Finalizar calibración
                float avg_left = calibration_sum_left / calibration_samples;
                float avg_right = calibration_sum_right / calibration_samples;
                eye_closed_threshold = min(avg_left, avg_right) * 0.8; // 80% del brillo promedio
                eye_symmetry_threshold = abs(avg_left - avg_right) * 1.5; // 1.5x la diferencia promedio
                
                Serial.printf("✅ Calibración completada:\n");
                Serial.printf("  Umbral ojos cerrados: %.3f\n", eye_closed_threshold);
                Serial.printf("  Umbral simetría: %.3f\n", eye_symmetry_threshold);
                
                calibration_mode = false;
                calibration_samples = 0;
                calibration_sum_left = 0;
                calibration_sum_right = 0;
            }
            return false; // No activar alarma durante calibración
        }
        
        return both_eyes_closed;
    }
    
    return false;
}

void loop() {
    static unsigned long last_capture = 0;
    static bool last_eye_state = false;
    unsigned long current_time = millis();
    
    // Procesar comandos del Serial Monitor
    processSerialCommands();
    
    // Capturar cada 3 segundos
    if (current_time - last_capture < 3000) {
        delay(100);
        return;
    }
    
    last_capture = current_time;
    
    Serial.println("\n--- Capturando imagen ---");
    
    // Capturar imagen
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
        Serial.println("❌ Error al capturar imagen");
        return;
    }
    
    Serial.printf("✅ Imagen capturada: %dx%d, formato: %d, tamaño: %d bytes\n", 
                 fb->width, fb->height, fb->format, fb->len);
    
    // Detectar rostros usando la función estándar
    box_array_t *boxes = face_detect(fb, &mtmn_config);
    
    if (boxes) {
        Serial.printf("✅ Rostros detectados: %d\n", boxes->len);
        
        // Detectar ojos cerrados
        bool eyes_closed = detect_eyes_closed_simple(boxes, fb);
        
        if (eyes_closed && !last_eye_state) {
            Serial.println("🚨 ALERTA: OJOS CERRADOS DETECTADOS!");
            Serial.println("🚨 ¡DESPIERTA! ¡DESPIERTA! ¡DESPIERTA!");
        } else if (!eyes_closed && last_eye_state) {
            Serial.println("✅ Ojos abiertos detectados");
        }
        
        last_eye_state = eyes_closed;
        
        // Liberar memoria
        free(boxes->score);
        free(boxes->box);
        if (boxes->landmark) {
            free(boxes->landmark);
        }
        free(boxes);
    } else {
        Serial.println("❌ No se detectaron rostros");
        last_eye_state = false;
    }
    
    // Liberar memoria de la imagen
    esp_camera_fb_return(fb);
    
    Serial.println("Esperando 3 segundos para próxima captura...");
}

// Función para iniciar calibración (se puede llamar desde Serial Monitor)
void start_calibration() {
    Serial.println("🎯 INICIANDO CALIBRACIÓN");
    Serial.println("Por favor:");
    Serial.println("1. Mantén los ojos ABIERTOS durante 10 capturas");
    Serial.println("2. Mantén tu rostro centrado y bien iluminado");
    Serial.println("3. No muevas la cabeza");
    
    calibration_mode = true;
    calibration_samples = 0;
    calibration_sum_left = 0;
    calibration_sum_right = 0;
}

// Función para procesar comandos del Serial Monitor
void processSerialCommands() {
    if (Serial.available()) {
        String command = Serial.readStringUntil('\n');
        command.trim();
        
        if (command == "calibrate" || command == "cal") {
            start_calibration();
        } else if (command == "threshold") {
            Serial.printf("Umbral actual - Ojos cerrados: %.3f, Simetría: %.3f\n", 
                         eye_closed_threshold, eye_symmetry_threshold);
        } else if (command == "help") {
            Serial.println("Comandos disponibles:");
            Serial.println("  calibrate/cal - Iniciar calibración");
            Serial.println("  threshold - Mostrar umbrales actuales");
            Serial.println("  help - Mostrar esta ayuda");
        }
    }
} 