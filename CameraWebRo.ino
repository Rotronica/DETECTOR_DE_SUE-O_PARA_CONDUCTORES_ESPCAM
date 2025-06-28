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

// Variables para control de alarma sin bloqueo
static bool alarmPlaying = false;
static unsigned long alarmStartTime = 0;
static int alarmStep = 0;
static bool alarmToneState = false;

void startCameraServer();
void setupBuzzer();
void playAlarm();
void updateAlarm();
void stopAlarm();
void setupAlertLED();
void turnOnAlertLED();
void turnOffAlertLED();
void scanWiFiNetworks();
void setupWiFi();
void checkWiFiConnection();
void attemptWiFiReconnection();
String getRSSILevel(int rssi);
String getEncryptionType(wifi_auth_mode_t encryptionType);
String getWiFiStatusString(wl_status_t status);
void showWiFiErrorDiagnosis(wl_status_t status);
String getConnectedWiFiEncryption();
void restartServerIfNeeded();

void setup() {
  Serial.begin(DEBUG_SERIAL_BAUD);
  Serial.setDebugOutput(IS_DEBUG_ENABLED());
  Serial.println();
  Serial.println("=== INICIANDO SISTEMA DE DETECCION DE SUENO ===");

  // Imprimir configuración
  printConfig();

  // Configurar buzzer
  setupBuzzer();

  // Configurar LED de alerta
  setupAlertLED();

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

  // Configuración WiFi mejorada
  setupWiFi();

  startCameraServer();

  Serial.print("Sistema de Detección de Sueño Listo! Accede a: 'http://");
  Serial.print(WiFi.localIP());
  Serial.println("' para comenzar");
  Serial.println("La página principal ahora es la interfaz de detección de sueño");
}

void loop() {
  // Verificar conexión WiFi y reconectar si es necesario
  checkWiFiConnection();
  
  // Actualizar la alarma (sistema no bloqueante)
  updateAlarm();
  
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
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW); // Inicialmente apagado
  Serial.println("Buzzer configurado en pin " + String(BUZZER_PIN));
}

// Reproducir alarma (versión no bloqueante)
void playAlarm() {
  if (!alarmPlaying) {
    Serial.println("Reproduciendo alarma de sueño...");
    alarmPlaying = true;
    alarmStartTime = millis();
    alarmStep = 0;
    alarmToneState = false;
    
    // Encender LED de alerta
    turnOnAlertLED();
    
    // Iniciar primer tono
    digitalWrite(BUZZER_PIN, HIGH);
    alarmToneState = true;
  }
}

// Función para manejar la alarma en el loop principal (no bloqueante)
void updateAlarm() {
  if (!alarmPlaying) return;
  
  unsigned long currentTime = millis();
  unsigned long elapsedTime = currentTime - alarmStartTime;
  
  // Calcular el paso actual basado en el tiempo transcurrido
  int expectedStep = elapsedTime / (ALARM_TONE_DURATION * 2 + 100); // 2 tonos + pausa
  
  if (expectedStep >= ALARM_REPEAT_COUNT) {
    // Alarma completada
    digitalWrite(BUZZER_PIN, LOW);
    alarmPlaying = false;
    Serial.println("Alarma completada");
    return;
  }
  
  // Controlar el estado del tono
  unsigned long stepStartTime = expectedStep * (ALARM_TONE_DURATION * 2 + 100);
  unsigned long stepElapsed = elapsedTime - stepStartTime;
  
  if (stepElapsed < ALARM_TONE_DURATION) {
    // Primer tono (alto)
    if (!alarmToneState) {
      digitalWrite(BUZZER_PIN, HIGH);
      alarmToneState = true;
    }
  } else if (stepElapsed < ALARM_TONE_DURATION * 2) {
    // Segundo tono (bajo)
    if (alarmToneState) {
      digitalWrite(BUZZER_PIN, LOW);
      alarmToneState = false;
    }
  }
  // Entre pasos hay una pausa automática
}

// Detener alarma
void stopAlarm() {
  digitalWrite(BUZZER_PIN, LOW);
  alarmPlaying = false;
  alarmToneState = false;
  turnOffAlertLED(); // Apagar LED de alerta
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

// Configuración WiFi mejorada
void setupWiFi() {
  Serial.println("=== CONFIGURACION WIFI MEJORADA ===");
  
  // Configurar modo WiFi
  WiFi.mode(WIFI_STA);
  
  // Configuraciones avanzadas para mejor estabilidad
  WiFi.setSleep(false); // Deshabilitar sleep para mejor estabilidad
  WiFi.setAutoReconnect(true); // Reconexión automática
  WiFi.persistent(true); // Guardar configuración en memoria
  
  // Configurar potencia de transmisión (compatible con esta versión)
  // WiFi.setTxPower(WIFI_POWER_19_5dBm); // Comentado - puede no estar disponible
  
  Serial.printf("Configurando WiFi con SSID: %s\n", WIFI_SSID);
  Serial.printf("Auto-reconexión: Habilitada\n");
  Serial.printf("Sleep WiFi: Deshabilitado\n");
  
  // Iniciar conexión
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  // Esperar conexión con timeout mejorado
  Serial.println("Conectando al WiFi...");
  int attempts = 0;
  const int maxAttempts = 60; // 30 segundos máximo
  
  while (WiFi.status() != WL_CONNECTED && attempts < maxAttempts) {
    delay(500);
    Serial.print(".");
    attempts++;
    
    // Mostrar progreso cada 10 intentos
    if (attempts % 10 == 0) {
      Serial.printf("\nIntento %d/%d\n", attempts, maxAttempts);
    }
    
    // Si han pasado 15 segundos, intentar reconectar
    if (attempts == 30) {
      Serial.println("\nReintentando conexión...");
      WiFi.disconnect();
      delay(1000);
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("");
    Serial.println("✅ WiFi conectado exitosamente!");
    Serial.printf("📡 Direccion IP: %s\n", WiFi.localIP().toString().c_str());
    Serial.printf("🔗 Direccion MAC: %s\n", WiFi.macAddress().c_str());
    Serial.printf("📶 Señal RSSI: %d dBm (%s)\n", WiFi.RSSI(), getRSSILevel(WiFi.RSSI()));
    
    // Obtener tipo de encriptación del WiFi conectado
    String encryptionType = getConnectedWiFiEncryption();
    Serial.printf("🔒 Tipo de encriptación: %s\n", encryptionType.c_str());
    
    Serial.println("🌐 DNS: Google DNS (8.8.8.8, 8.8.4.4)");
    
  } else {
    Serial.println("");
    Serial.println("❌ Error: No se pudo conectar al WiFi!");
    Serial.printf("🔍 Estado WiFi: %d (%s)\n", WiFi.status(), getWiFiStatusString(WiFi.status()));
    
    // Mostrar posibles causas y soluciones
    showWiFiErrorDiagnosis(WiFi.status());
    
    // Intentar reconexión con configuración alternativa
    attemptWiFiReconnection();
  }
  
  Serial.println("=== FIN CONFIGURACION WIFI ===");
}

// Verificar conexión WiFi periódicamente
void checkWiFiConnection() {
  static unsigned long lastCheck = 0;
  static int disconnectCount = 0;
  static bool wasConnected = false;
  const unsigned long checkInterval = 10000; // Verificar cada 10 segundos
  
  if (millis() - lastCheck >= checkInterval) {
    lastCheck = millis();
    
    if (WiFi.status() != WL_CONNECTED) {
      disconnectCount++;
      Serial.printf("⚠️ WiFi desconectado (intento %d). RSSI: %d dBm\n", disconnectCount, WiFi.RSSI());
      
      if (disconnectCount >= 3) {
        Serial.println("🔄 Intentando reconexión automática...");
        WiFi.disconnect();
        delay(2000);
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        disconnectCount = 0;
      }
      
      // Si estaba conectado antes, marcar que se desconectó
      if (wasConnected) {
        wasConnected = false;
        Serial.println("💡 El servidor sigue funcionando pero no es accesible sin WiFi");
      }
      
    } else {
      // WiFi está conectado
      if (!wasConnected) {
        // Se acaba de reconectar
        Serial.println("✅ WiFi reconectado exitosamente");
        Serial.printf("📡 Nueva IP: %s\n", WiFi.localIP().toString().c_str());
        Serial.printf("📶 Nueva señal RSSI: %d dBm (%s)\n", WiFi.RSSI(), getRSSILevel(WiFi.RSSI()));
        Serial.println("🌐 El servidor ahora es accesible en:");
        Serial.printf("   http://%s\n", WiFi.localIP().toString().c_str());
        wasConnected = true;
        disconnectCount = 0;
      }
      
      // Mostrar información de conexión cada minuto
      static int infoCounter = 0;
      infoCounter++;
      if (infoCounter >= 6) { // Cada minuto (6 * 10 segundos)
        Serial.printf("📊 Estado WiFi: Conectado | RSSI: %d dBm | IP: %s\n", 
                     WiFi.RSSI(), WiFi.localIP().toString().c_str());
        infoCounter = 0;
      }
    }
  }
}

// Intentar reconexión WiFi con configuración alternativa
void attemptWiFiReconnection() {
  Serial.println("🔄 Intentando reconexión con configuración alternativa...");
  
  // Configuración alternativa
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  // WiFi.setTxPower(WIFI_POWER_19_5dBm); // Comentado - puede no estar disponible
  
  // Intentar múltiples veces con diferentes configuraciones
  for (int attempt = 1; attempt <= 3; attempt++) {
    Serial.printf("Intento de reconexión %d/3...\n", attempt);
    
    WiFi.disconnect();
    delay(2000);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    
    int waitAttempts = 0;
    while (WiFi.status() != WL_CONNECTED && waitAttempts < 40) {
      delay(500);
      Serial.print(".");
      waitAttempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
      Serial.println("");
      Serial.println("✅ Reconexión exitosa!");
      Serial.printf("📡 Nueva IP: %s\n", WiFi.localIP().toString().c_str());
      Serial.printf("📶 Nueva señal RSSI: %d dBm\n", WiFi.RSSI());
      return;
    }
    
    Serial.println("");
    Serial.printf("❌ Intento %d falló\n", attempt);
  }
  
  Serial.println("❌ No se pudo reconectar después de 3 intentos");
  Serial.println("💡 Verifica:");
  Serial.println("   - Credenciales WiFi en config.h");
  Serial.println("   - Distancia al router");
  Serial.println("   - Interferencias electromagnéticas");
  Serial.println("   - Estado del router");
}

// Obtener nivel de señal RSSI
String getRSSILevel(int rssi) {
  if (rssi >= -50) return "Excelente";
  else if (rssi >= -60) return "Muy Buena";
  else if (rssi >= -70) return "Buena";
  else if (rssi >= -80) return "Regular";
  else if (rssi >= -90) return "Débil";
  else return "Muy Débil";
}

// Obtener tipo de encriptación
String getEncryptionType(wifi_auth_mode_t encryptionType) {
  switch (encryptionType) {
    case WIFI_AUTH_OPEN: return "Abierta";
    case WIFI_AUTH_WEP: return "WEP";
    case WIFI_AUTH_WPA_PSK: return "WPA-PSK";
    case WIFI_AUTH_WPA2_PSK: return "WPA2-PSK";
    case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2-PSK";
    case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2-Enterprise";
    // WIFI_AUTH_WPA3_PSK y WIFI_AUTH_WPA2_WPA3_PSK no están disponibles en esta versión
    default: return "Desconocida";
  }
}

// Obtener string del estado WiFi
String getWiFiStatusString(wl_status_t status) {
  switch (status) {
    case WL_IDLE_STATUS: return "IDLE";
    case WL_NO_SSID_AVAIL: return "NO_SSID_AVAIL";
    case WL_SCAN_COMPLETED: return "SCAN_COMPLETED";
    case WL_CONNECTED: return "CONNECTED";
    case WL_CONNECT_FAILED: return "CONNECT_FAILED";
    case WL_CONNECTION_LOST: return "CONNECTION_LOST";
    case WL_DISCONNECTED: return "DISCONNECTED";
    default: return "UNKNOWN";
  }
}

// Mostrar diagnóstico de errores WiFi
void showWiFiErrorDiagnosis(wl_status_t status) {
  Serial.println("🔍 Diagnóstico de errores WiFi:");
  
  switch (status) {
    case WL_NO_SSID_AVAIL:
      Serial.println("   ❌ SSID no encontrado");
      Serial.println("   💡 Soluciones:");
      Serial.println("      - Verifica que el SSID esté correcto");
      Serial.println("      - Asegúrate de que el router esté encendido");
      Serial.println("      - Verifica que estés en el rango del WiFi");
      break;
      
    case WL_CONNECT_FAILED:
      Serial.println("   ❌ Fallo de conexión");
      Serial.println("   💡 Soluciones:");
      Serial.println("      - Verifica la contraseña WiFi");
      Serial.println("      - Intenta acercarte al router");
      Serial.println("      - Reinicia el router");
      break;
      
    case WL_CONNECTION_LOST:
      Serial.println("   ❌ Conexión perdida");
      Serial.println("   💡 Soluciones:");
      Serial.println("      - Verifica la estabilidad del router");
      Serial.println("      - Reduce interferencias electromagnéticas");
      Serial.println("      - Cambia el canal del router");
      break;
      
    case WL_DISCONNECTED:
      Serial.println("   ❌ Desconectado");
      Serial.println("   💡 Soluciones:");
      Serial.println("      - Verifica la configuración del router");
      Serial.println("      - Intenta conectar desde otro dispositivo");
      Serial.println("      - Reinicia el ESP32");
      break;
      
    default:
      Serial.printf("   ❌ Error desconocido (código %d)\n", status);
      Serial.println("   💡 Soluciones:");
      Serial.println("      - Reinicia el ESP32");
      Serial.println("      - Verifica la alimentación");
      Serial.println("      - Contacta soporte técnico");
      break;
  }
}

// Obtener tipo de encriptación del WiFi conectado
String getConnectedWiFiEncryption() {
  String connectedSSID = WiFi.SSID();
  int n = WiFi.scanNetworks();
  
  for (int i = 0; i < n; ++i) {
    if (WiFi.SSID(i) == connectedSSID) {
      return getEncryptionType(WiFi.encryptionType(i));
    }
  }
  
  return "Desconocida";
}

void restartServerIfNeeded() {
  // Implementa la lógica para reiniciar el servidor si es necesario
  // Esto puede incluir reiniciar el ESP32 o reiniciar el servidor
  Serial.println("Reiniciando el servidor...");
  ESP.restart();
}

// ============================================================================
// FUNCIONES DEL LED DE ALERTA
// ============================================================================

// Configurar el LED de alerta
void setupAlertLED() {
  pinMode(ALERT_LED_PIN, OUTPUT);
  digitalWrite(ALERT_LED_PIN, LOW); // Inicialmente apagado
  Serial.println("LED de alerta configurado en pin " + String(ALERT_LED_PIN));
}

// Encender el LED de alerta
void turnOnAlertLED() {
  digitalWrite(ALERT_LED_PIN, HIGH);
  Serial.println("🔴 LED de alerta ENCENDIDO");
}

// Apagar el LED de alerta
void turnOffAlertLED() {
  digitalWrite(ALERT_LED_PIN, LOW);
  Serial.println("⚫ LED de alerta APAGADO");
}

// ============================================================================
// FUNCIÓN DE CONFIGURACIÓN
// ============================================================================

// Función para imprimir la configuración del sistema
void printConfig() {
  if (IS_DEBUG_ENABLED()) {
    Serial.println("=== CONFIGURACIÓN DEL DETECTOR DE SUEÑO ===");
    Serial.printf("WiFi SSID: %s\n", WIFI_SSID);
    Serial.printf("Buzzer Pin: %d (Digital)\n", BUZZER_PIN);
    Serial.printf("LED de Alerta Pin: %d (Digital)\n", ALERT_LED_PIN);
    Serial.printf("Umbral de ojos cerrados: %lu ms\n", EYES_CLOSED_THRESHOLD);
    Serial.printf("Duración de alarma: %lu ms\n", ALARM_DURATION);
    Serial.printf("Detección de rostros: %s\n", IS_FACE_DETECTION_ENABLED() ? "Habilitada" : "Deshabilitada");
    Serial.printf("Modo debug: %s\n", IS_DEBUG_ENABLED() ? "Habilitado" : "Deshabilitado");
    Serial.println("=============================================");
  }
}
