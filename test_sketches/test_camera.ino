/*
 * Sketch de Prueba para ESP32-CAM con Cámara
 * Para verificar que el ESP32 y la cámara funcionan correctamente
 */

#include "esp_camera.h"

// Select camera model
#define CAMERA_MODEL_AI_THINKER

#include "camera_pins.h"

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("=== PRUEBA ESP32-CAM CON CAMARA ===");
  Serial.println("ESP32 iniciado correctamente!");
  Serial.printf("Chip ID: %06X\n", (uint32_t)(ESP.getEfuseMac() >> 32));
  Serial.printf("Flash Size: %d bytes\n", ESP.getFlashChipSize());
  Serial.printf("Free Heap: %d bytes\n", ESP.getFreeHeap());
  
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
  
  if(psramFound()){
    config.frame_size = FRAMESIZE_UXGA;
    config.jpeg_quality = 10;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_SVGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }

  Serial.println("Inicializando cámara...");
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    Serial.println("Verificando configuración de pines...");
    Serial.printf("PWDN: %d, RESET: %d, XCLK: %d\n", PWDN_GPIO_NUM, RESET_GPIO_NUM, XCLK_GPIO_NUM);
    Serial.printf("SIOD: %d, SIOC: %d\n", SIOD_GPIO_NUM, SIOC_GPIO_NUM);
    Serial.printf("Y9: %d, Y8: %d, Y7: %d, Y6: %d, Y5: %d, Y4: %d, Y3: %d, Y2: %d\n", 
                  Y9_GPIO_NUM, Y8_GPIO_NUM, Y7_GPIO_NUM, Y6_GPIO_NUM, 
                  Y5_GPIO_NUM, Y4_GPIO_NUM, Y3_GPIO_NUM, Y2_GPIO_NUM);
    Serial.printf("VSYNC: %d, HREF: %d, PCLK: %d\n", VSYNC_GPIO_NUM, HREF_GPIO_NUM, PCLK_GPIO_NUM);
  } else {
    Serial.println("✅ Camera init successful!");
    
    sensor_t * s = esp_camera_sensor_get();
    if (s) {
      Serial.printf("Sensor PID: 0x%02X\n", s->id.PID);
      Serial.printf("Sensor VER: 0x%02X\n", s->id.VER);
    }
  }
  
  Serial.println("=========================");
}

void loop() {
  Serial.println("ESP32-CAM funcionando - " + String(millis()) + " ms");
  
  // Intentar capturar una imagen cada 5 segundos
  static unsigned long lastCapture = 0;
  if (millis() - lastCapture > 5000) {
    lastCapture = millis();
    
    Serial.println("Capturando imagen...");
    camera_fb_t * fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Camera capture failed");
    } else {
      Serial.printf("Imagen capturada: %dx%d, %d bytes\n", fb->width, fb->height, fb->len);
      esp_camera_fb_return(fb);
    }
  }
  
  delay(2000);
} 