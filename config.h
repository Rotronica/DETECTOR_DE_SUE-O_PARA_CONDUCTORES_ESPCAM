#ifndef CONFIG_H
#define CONFIG_H

// ============================================================================
// CONFIGURACIÓN WIFI
// ============================================================================
#define WIFI_SSID "SUPERSONIC"
#define WIFI_PASSWORD "Long5756HNR"

// ============================================================================
// CONFIGURACIÓN DEL BUZZER
// ============================================================================
#define BUZZER_PIN 2              // Pin GPIO para el buzzer
#define BUZZER_CHANNEL 0          // Canal LEDC para el buzzer
#define BUZZER_FREQ 2000          // Frecuencia base del buzzer
#define BUZZER_RESOLUTION 8       // Resolución PWM
#define ALARM_FREQ_HIGH 800       // Frecuencia alta del tono de alarma
#define ALARM_FREQ_LOW 600        // Frecuencia baja del tono de alarma
#define ALARM_TONE_DURATION 200   // Duración de cada tono en ms
#define ALARM_REPEAT_COUNT 3      // Número de repeticiones del patrón

// ============================================================================
// CONFIGURACIÓN DE DETECCIÓN DE SUEÑO
// ============================================================================
#define EYES_CLOSED_THRESHOLD 2000    // Tiempo en ms para activar alarma (2 segundos)
#define ALARM_DURATION 3000           // Duración de la alarma en ms (3 segundos)
#define BLINK_DETECTION_INTERVAL 5000 // Intervalo para simular detección (5 segundos)

// ============================================================================
// CONFIGURACIÓN DE LA CÁMARA
// ============================================================================
#define CAMERA_FRAME_SIZE FRAMESIZE_QVGA  // Tamaño de frame para detección (320x240)
#define CAMERA_JPEG_QUALITY 12            // Calidad JPEG (10-63, menor = mejor)
#define CAMERA_BRIGHTNESS 1               // Brillo de la cámara
#define CAMERA_CONTRAST 0                 // Contraste de la cámara
#define CAMERA_SATURATION -2              // Saturación de la cámara
#define CAMERA_XCLK_FREQ 20000000         // Frecuencia XCLK (20MHz para estabilidad)

// ============================================================================
// CONFIGURACIÓN DEL SERVIDOR WEB
// ============================================================================
#define WEB_SERVER_PORT 80                // Puerto del servidor web
#define STREAM_SERVER_PORT 82             // Puerto del servidor de stream
#define STREAM_SERVER_PORT_ALT 83         // Puerto alternativo para el stream
#define MAX_CLIENTS 4                     // Máximo número de clientes simultáneos

// ============================================================================
// CONFIGURACIÓN DE DETECCIÓN DE ROSTROS
// ============================================================================
#define FACE_DETECTION_ENABLED true       // Habilitar detección de rostros
#define FACE_DETECTION_MIN_SIZE 80        // Tamaño mínimo de rostro detectado
#define FACE_DETECTION_THRESHOLD 0.6      // Umbral de detección (0.0-1.0)

// ============================================================================
// CONFIGURACIÓN DE DEBUG
// ============================================================================
#define DEBUG_ENABLED true                // Habilitar mensajes de debug
#define DEBUG_SERIAL_BAUD 115200          // Velocidad del puerto serial

// ============================================================================
// CONFIGURACIÓN DE SEGURIDAD
// ============================================================================
#define MAX_ALARM_TRIGGERS_PER_MINUTE 10  // Máximo número de alarmas por minuto
#define ALARM_COOLDOWN_PERIOD 30000       // Período de enfriamiento entre alarmas (30 segundos)

// ============================================================================
// CONFIGURACIÓN DE INTERFAZ WEB
// ============================================================================
#define WEB_UPDATE_INTERVAL 1000          // Intervalo de actualización de la interfaz (ms)
#define ALERT_DISPLAY_DURATION 5000       // Duración de alertas en pantalla (ms)

// ============================================================================
// CONFIGURACIÓN DE SENSIBILIDAD
// ============================================================================
// Niveles de sensibilidad predefinidos
#define SENSITIVITY_LOW 3000              // Baja sensibilidad (3 segundos)
#define SENSITIVITY_MEDIUM 2000           // Sensibilidad media (2 segundos)
#define SENSITIVITY_HIGH 1000             // Alta sensibilidad (1 segundo)

// ============================================================================
// CONFIGURACIÓN DE ALIMENTACIÓN
// ============================================================================
#define POWER_SAVE_MODE false             // Modo de ahorro de energía
#define SLEEP_TIMEOUT 300000              // Tiempo de inactividad para dormir (5 minutos)

// ============================================================================
// CONFIGURACIÓN DE ALMACENAMIENTO
// ============================================================================
#define ENABLE_SD_CARD false              // Habilitar tarjeta SD para grabación
#define SD_CARD_CS_PIN 5                  // Pin CS de la tarjeta SD
#define MAX_RECORDING_TIME 300000         // Tiempo máximo de grabación (5 minutos)

// ============================================================================
// CONFIGURACIÓN DE NOTIFICACIONES
// ============================================================================
#define ENABLE_EMAIL_ALERTS false         // Habilitar alertas por email
#define ENABLE_SMS_ALERTS false           // Habilitar alertas por SMS
#define ENABLE_PUSH_NOTIFICATIONS false   // Habilitar notificaciones push

// ============================================================================
// CONFIGURACIÓN DE CALIBRACIÓN
// ============================================================================
#define CALIBRATION_MODE false            // Modo de calibración
#define CALIBRATION_SAMPLES 10            // Número de muestras para calibración
#define CALIBRATION_TIMEOUT 60000         // Tiempo de calibración (1 minuto)

// ============================================================================
// MACROS ÚTILES
// ============================================================================
#define IS_DEBUG_ENABLED() (DEBUG_ENABLED)
#define IS_FACE_DETECTION_ENABLED() (FACE_DETECTION_ENABLED)
#define IS_POWER_SAVE_ENABLED() (POWER_SAVE_MODE)

// ============================================================================
// FUNCIONES DE CONFIGURACIÓN
// ============================================================================
inline void printConfig() {
    if (IS_DEBUG_ENABLED()) {
        Serial.println("=== CONFIGURACIÓN DEL DETECTOR DE SUEÑO ===");
        Serial.printf("WiFi SSID: %s\n", WIFI_SSID);
        Serial.printf("Buzzer Pin: %d\n", BUZZER_PIN);
        Serial.printf("Umbral de ojos cerrados: %lu ms\n", EYES_CLOSED_THRESHOLD);
        Serial.printf("Duración de alarma: %lu ms\n", ALARM_DURATION);
        Serial.printf("Detección de rostros: %s\n", IS_FACE_DETECTION_ENABLED() ? "Habilitada" : "Deshabilitada");
        Serial.printf("Modo debug: %s\n", IS_DEBUG_ENABLED() ? "Habilitado" : "Deshabilitado");
        Serial.println("=============================================");
    }
}

#endif // CONFIG_H 