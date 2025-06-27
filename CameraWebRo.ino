#include "esp_camera.h"
#include <WiFi.h>
#include <WiFiClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>

//
// WARNING!!! Make sure that you have either selected ESP32 Wrover Module,
//            or another board which has PSRAM enabled
//

// Select camera model
//#define CAMERA_MODEL_WROVER_KIT
//#define CAMERA_MODEL_ESP_EYE
//#define CAMERA_MODEL_M5STACK_PSRAM
//#define CAMERA_MODEL_M5STACK_WIDE
#define CAMERA_MODEL_AI_THINKER

#include "camera_pins.h"
#include "sleep_detection_index.h"
#include "config.h"

// Variables para la detección de sueño
bool sleepDetectionEnabled = false;
bool alarmActive = false;
unsigned long lastBlinkTime = 0;
unsigned long eyesClosedStartTime = 0;

void startCameraServer();
void setupBuzzer();
void playAlarm();
void stopAlarm();
void scanWiFiNetworks();

void setup() {
  Serial.begin(DEBUG_SERIAL_BAUD);
  Serial.setDebugOutput(IS_DEBUG_ENABLED());
  Serial.println();
  Serial.println("=== INICIANDO SISTEMA DE DETECCION DE SUENO ===");

  // Imprimir configuración
  printConfig();

  // Configurar buzzer
  setupBuzzer();

  // Escanear redes WiFi disponibles
  scanWiFiNetworks();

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
  config.xclk_freq_hz = CAMERA_XCLK_FREQ;
  config.pixel_format = PIXFORMAT_JPEG;
  //init with high specs to pre-allocate larger buffers
  if(psramFound()){
    config.frame_size = FRAMESIZE_UXGA;
    config.jpeg_quality = 10;
    config.fb_count = 2;
  } else {
    config.frame_size = CAMERA_FRAME_SIZE;
    config.jpeg_quality = CAMERA_JPEG_QUALITY;
    config.fb_count = 1;
  }

#if defined(CAMERA_MODEL_ESP_EYE)
  pinMode(13, INPUT_PULLUP);
  pinMode(14, INPUT_PULLUP);
#endif

  // camera init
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
    return;
  } else {
    Serial.println("Camera init successful!");
  }

  sensor_t * s = esp_camera_sensor_get();
  if (s) {
    Serial.printf("Sensor PID: 0x%02X\n", s->id.PID);
    Serial.printf("Sensor VER: 0x%02X\n", s->id.VER);
    
    // Configuraciones específicas para diferentes sensores
    if (s->id.PID == OV3660_PID) {
      Serial.println("Detected OV3660 sensor");
      s->set_vflip(s, 1);
      s->set_brightness(s, CAMERA_BRIGHTNESS);
      s->set_saturation(s, CAMERA_SATURATION);
    } else if (s->id.PID == OV2640_PID) {
      Serial.println("Detected OV2640 sensor");
      s->set_brightness(s, CAMERA_BRIGHTNESS);
      s->set_contrast(s, CAMERA_CONTRAST);
      s->set_saturation(s, CAMERA_SATURATION);
      s->set_special_effect(s, 0);
      s->set_wb_mode(s, 0);
      s->set_ae_level(s, 0);
    } else {
      Serial.printf("Unknown sensor PID: 0x%02X\n", s->id.PID);
    }
    
    // Configuración de frame size
    s->set_framesize(s, CAMERA_FRAME_SIZE);
    Serial.printf("Frame size set to: %d\n", CAMERA_FRAME_SIZE);
    Serial.printf("JPEG quality set to: %d\n", CAMERA_JPEG_QUALITY);
  } else {
    Serial.println("Failed to get sensor!");
  }

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.println("Conectando al WiFi...");
  Serial.printf("SSID: %s\n", WIFI_SSID);
  Serial.printf("Password: %s\n", WIFI_PASSWORD);
  
  int attempts = 0;
  const int maxAttempts = 30; // 15 segundos máximo
  
  while (WiFi.status() != WL_CONNECTED && attempts < maxAttempts) {
    delay(500);
    Serial.print(".");
    attempts++;
    
    // Mostrar progreso cada 5 intentos
    if (attempts % 10 == 0) {
      Serial.printf("\nIntento %d/%d\n", attempts, maxAttempts);
    }
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("");
    Serial.println("WiFi conectado exitosamente!");
    Serial.printf("Direccion IP: %s\n", WiFi.localIP().toString().c_str());
    Serial.printf("Direccion MAC: %s\n", WiFi.macAddress().c_str());
    Serial.printf("Señal RSSI: %d dBm\n", WiFi.RSSI());
  } else {
    Serial.println("");
    Serial.println("Error: No se pudo conectar al WiFi!");
    Serial.printf("Estado WiFi: %d\n", WiFi.status());
    
    // Mostrar posibles causas
    switch (WiFi.status()) {
      case WL_NO_SSID_AVAIL:
        Serial.println("Causa: SSID no encontrado");
        break;
      case WL_CONNECT_FAILED:
        Serial.println("Causa: Contraseña incorrecta");
        break;
      case WL_DISCONNECTED:
        Serial.println("Causa: Desconectado");
        break;
      default:
        Serial.printf("Causa: Error desconocido (código %d)\n", WiFi.status());
        break;
    }
    
    // Intentar reconectar
    Serial.println("Intentando reconectar...");
    WiFi.disconnect();
    delay(1000);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    
    attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
      delay(500);
      Serial.print(".");
      attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
      Serial.println("");
      Serial.println("Reconexion exitosa!");
      Serial.printf("Direccion IP: %s\n", WiFi.localIP().toString().c_str());
    } else {
      Serial.println("");
      Serial.println("Error: No se pudo reconectar al WiFi!");
      Serial.println("Verifica las credenciales en config.h");
      return; // No continuar si no hay WiFi
    }
  }

  startCameraServer();

  Serial.print("Sistema de Detección de Sueño Listo! Accede a: 'http://");
  Serial.print(WiFi.localIP());
  Serial.println("' para comenzar");
  Serial.println("La página principal ahora es la interfaz de detección de sueño");
}

void loop() {
  // Manejar la detección de sueño
  if (sleepDetectionEnabled && !alarmActive) {
    // La detección real se hace en el stream_handler
    // Aquí solo manejamos el estado global
    unsigned long currentTime = millis();
    
    // Verificar si la alarma ha estado activa por mucho tiempo
    if (alarmActive && currentTime - eyesClosedStartTime > ALARM_DURATION) {
      stopAlarm();
      alarmActive = false;
      eyesClosedStartTime = 0;
      Serial.println("Alarma detenida por timeout");
    }
  }
  
  // Pequeña pausa para no saturar el CPU
  delay(100);
}

// Configurar el buzzer
void setupBuzzer() {
  ledcSetup(BUZZER_CHANNEL, BUZZER_FREQ, BUZZER_RESOLUTION);
  ledcAttachPin(BUZZER_PIN, BUZZER_CHANNEL);
  ledcWrite(BUZZER_CHANNEL, 0); // Inicialmente apagado
  Serial.println("Buzzer configurado en pin " + String(BUZZER_PIN));
}

// Reproducir alarma
void playAlarm() {
  Serial.println("Reproduciendo alarma de sueño...");
  
  // Secuencia de tonos de alarma mejorada
  for (int i = 0; i < ALARM_REPEAT_COUNT; i++) {
    // Tono alto
    ledcWriteTone(BUZZER_CHANNEL, ALARM_FREQ_HIGH);
    delay(ALARM_TONE_DURATION);
    
    // Tono bajo
    ledcWriteTone(BUZZER_CHANNEL, ALARM_FREQ_LOW);
    delay(ALARM_TONE_DURATION);
    
    // Pausa entre repeticiones
    if (i < ALARM_REPEAT_COUNT - 1) {
      ledcWrite(BUZZER_CHANNEL, 0);
      delay(100);
    }
  }
  
  ledcWrite(BUZZER_CHANNEL, 0);
  Serial.println("Alarma completada");
}

// Detener alarma
void stopAlarm() {
  ledcWrite(BUZZER_CHANNEL, 0);
  Serial.println("Alarma detenida");
}

void scanWiFiNetworks() {
  Serial.println("Escaneando redes WiFi disponibles...");
  int n = WiFi.scanNetworks();
  
  if (n == 0) {
    Serial.println("No se encontraron redes WiFi");
  } else {
    Serial.printf("Se encontraron %d redes WiFi:\n", n);
    for (int i = 0; i < n; ++i) {
      Serial.printf("%d: %s (%d dBm) %s\n", 
        i + 1, 
        WiFi.SSID(i).c_str(), 
        WiFi.RSSI(i), 
        (WiFi.encryptionType(i) == WIFI_AUTH_OPEN) ? "Abierta" : "Protegida"
      );
      delay(10);
    }
  }
}
