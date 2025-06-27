# 🔊 Conexiones del Buzzer - ESP32-CAM

## 📋 Esquema de Conexiones

### Conexión Básica
```
ESP32-CAM Pin 2 (GPIO2) → Buzzer Terminal (+)
ESP32-CAM GND          → Buzzer Terminal (-)
```

### Diagrama Visual
```
┌─────────────┐
│   ESP32-CAM │
│             │
│  ┌─────┐    │
│  │ PIN │    │
│  │  2  │────┼───→ Buzzer (+)
│  └─────┘    │
│             │
│  ┌─────┐    │
│  │ GND │────┼───→ Buzzer (-)
│  └─────┘    │
└─────────────┘
```

## 🔧 Especificaciones del Buzzer

### Tipos Compatibles
- **Buzzer Piezoeléctrico**: Recomendado para este proyecto
- **Buzzer Electromagnético**: También compatible
- **Altavoz pequeño**: Funciona pero con menor volumen

### Especificaciones Recomendadas
- **Voltaje**: 3.3V - 5V
- **Corriente**: < 50mA
- **Frecuencia**: 2kHz - 4kHz
- **Tamaño**: 12mm - 16mm de diámetro

## ⚡ Configuración Eléctrica

### Pin GPIO2 del ESP32-CAM
- **Voltaje de salida**: 3.3V
- **Corriente máxima**: 12mA
- **Función**: Salida digital/PWM

### Consideraciones de Alimentación
- El ESP32-CAM puede alimentar directamente un buzzer pequeño
- Para buzzer más potentes, usar amplificador externo
- Verificar que la fuente de alimentación sea estable

## 🛠️ Instalación Paso a Paso

### 1. Preparación
- Desconectar alimentación del ESP32-CAM
- Identificar el pin 2 (GPIO2) en la placa
- Preparar cables de conexión

### 2. Conexión
1. Conectar cable rojo al pin 2 del ESP32-CAM
2. Conectar cable negro al GND del ESP32-CAM
3. Conectar cable rojo al terminal (+) del buzzer
4. Conectar cable negro al terminal (-) del buzzer

### 3. Verificación
- Verificar que las conexiones estén firmes
- No debe haber cortocircuitos
- El buzzer debe estar bien sujeto

## 🎵 Configuración del Software

### Archivo `config.h`
```cpp
// Configuración del Buzzer
#define BUZZER_PIN 2              // Pin GPIO para el buzzer
#define BUZZER_CHANNEL 0          // Canal LEDC para el buzzer
#define BUZZER_FREQ 2000          // Frecuencia base del buzzer
#define BUZZER_RESOLUTION 8       // Resolución PWM
#define ALARM_FREQ_HIGH 800       // Frecuencia alta del tono de alarma
#define ALARM_FREQ_LOW 600        // Frecuencia baja del tono de alarma
#define ALARM_TONE_DURATION 200   // Duración de cada tono en ms
#define ALARM_REPEAT_COUNT 3      // Número de repeticiones del patrón
```

### Funciones de Control
```cpp
// Configurar buzzer
void setupBuzzer() {
    ledcSetup(BUZZER_CHANNEL, BUZZER_FREQ, BUZZER_RESOLUTION);
    ledcAttachPin(BUZZER_PIN, BUZZER_CHANNEL);
    ledcWrite(BUZZER_CHANNEL, 0);
}

// Reproducir alarma
void playAlarm() {
    for (int i = 0; i < ALARM_REPEAT_COUNT; i++) {
        ledcWriteTone(BUZZER_CHANNEL, ALARM_FREQ_HIGH);
        delay(ALARM_TONE_DURATION);
        ledcWriteTone(BUZZER_CHANNEL, ALARM_FREQ_LOW);
        delay(ALARM_TONE_DURATION);
    }
    ledcWrite(BUZZER_CHANNEL, 0);
}

// Detener alarma
void stopAlarm() {
    ledcWrite(BUZZER_CHANNEL, 0);
}
```

## 🔍 Pruebas y Verificación

### Test Básico
1. Cargar el código en el ESP32-CAM
2. Abrir el Serial Monitor
3. Usar el botón "Probar Alarma" en la interfaz web
4. Verificar que se escuche el sonido

### Test de Frecuencias
```cpp
// Test de diferentes frecuencias
void testFrequencies() {
    ledcWriteTone(BUZZER_CHANNEL, 400);  delay(500);  // Frecuencia baja
    ledcWriteTone(BUZZER_CHANNEL, 800);  delay(500);  // Frecuencia media
    ledcWriteTone(BUZZER_CHANNEL, 1200); delay(500);  // Frecuencia alta
    ledcWrite(BUZZER_CHANNEL, 0);
}
```

## 🐛 Solución de Problemas

### Buzzer no suena
1. **Verificar conexiones**
   - Pin 2 conectado al terminal (+)
   - GND conectado al terminal (-)

2. **Verificar alimentación**
   - ESP32-CAM debe estar alimentado correctamente
   - Voltaje estable en 5V

3. **Verificar código**
   - Pin configurado correctamente en `config.h`
   - Funciones `tone()` funcionando

### Sonido muy débil
1. **Usar buzzer más potente**
2. **Verificar conexiones firmes**
3. **Aumentar frecuencia de prueba**

### Interferencias
1. **Separar cables del buzzer de otros cables**
2. **Usar cables blindados si es necesario**
3. **Verificar que no haya interferencias electromagnéticas**

## 📊 Especificaciones Técnicas

### Parámetros de Alarma
- **Secuencia**: Tono alto → Tono bajo → Pausa → Repetir
- **Duración total**: ~1.5 segundos
- **Volumen**: Variable según el buzzer usado

### Compatibilidad
- **ESP32-CAM AI-Thinker**: ✅ Compatible
- **ESP32-CAM WROVER**: ✅ Compatible
- **ESP32-CAM M5Stack**: ✅ Compatible

## 🔧 Modificaciones Avanzadas

### Control de Volumen
```cpp
// Control de volumen usando LEDC
void setVolume(int volume) {
    ledcWrite(BUZZER_CHANNEL, volume);
}
```

### Melodías Personalizadas
```cpp
// Melodía personalizada
void playCustomMelody() {
    int melody[] = {800, 600, 800, 400, 800};
    int durations[] = {200, 200, 200, 200, 400};
    
    for (int i = 0; i < 5; i++) {
        ledcWriteTone(BUZZER_CHANNEL, melody[i]);
        delay(durations[i]);
    }
    ledcWrite(BUZZER_CHANNEL, 0);
}
```

## 📝 Notas Importantes

### Seguridad
- No exceder la corriente máxima del pin (12mA)
- Usar buzzer compatible con 3.3V
- Verificar polaridad correcta

### Mantenimiento
- Limpiar conexiones periódicamente
- Verificar que el buzzer no esté dañado
- Reemplazar si el sonido se deteriora

### Optimización
- Ajustar frecuencias según el buzzer usado
- Modificar duración de tonos según necesidades
- Personalizar secuencia de alarma

---

**Documentación actualizada para el sistema de detección de sueño ESP32-CAM** 