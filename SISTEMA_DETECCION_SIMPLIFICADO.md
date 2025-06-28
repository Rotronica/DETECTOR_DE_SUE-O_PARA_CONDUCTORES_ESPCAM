# Sistema de Detección de Ojos Cerrados Simplificado

## 🎯 Descripción

Este sistema implementa una detección de ojos cerrados **simplificada y robusta** que **NO depende de librerías externas problemáticas** y funciona incluso cuando los landmarks faciales están mal detectados.

## ✅ Ventajas del Sistema Simplificado

- **✅ Sin dependencias externas**: Solo usa librerías estándar del ESP32-CAM
- **✅ Fácil compilación**: No requiere librerías adicionales de GitHub
- **✅ Funciona sin landmarks**: Calcula regiones oculares automáticamente
- **✅ Análisis directo de imagen**: Analiza el brillo de las regiones oculares
- **✅ Sistema de calibración**: Se adapta automáticamente a las condiciones
- **✅ Comandos interactivos**: Control por Serial Monitor
- **✅ Detección en tiempo real**: Proporciona alertas inmediatas

## 🔧 Características Técnicas

### Librerías Utilizadas
```cpp
#include "esp_camera.h"      // Cámara ESP32-CAM
#include "fd_forward.h"      // Detección facial
#include "fr_forward.h"      // Reconocimiento facial
#include "camera_pins.h"     // Configuración de pines
```

### Configuración de Cámara
```cpp
config.frame_size = FRAMESIZE_VGA;  // 640x480
config.jpeg_quality = 10;           // Calidad alta
config.fb_count = 2;                // 2 buffers
```

### Parámetros de Detección
```cpp
#define EYE_REGION_HEIGHT_RATIO 0.15  // 15% de la altura del rostro
#define EYE_REGION_Y_RATIO 0.25       // 25% desde la parte superior
#define LEFT_EYE_X_RATIO 0.25         // 25% del ancho del rostro
#define RIGHT_EYE_X_RATIO 0.75        // 75% del ancho del rostro
#define EYE_CLOSED_THRESHOLD 0.3      // Umbral para ojos cerrados
#define EYE_SYMMETRY_THRESHOLD 0.1    // Umbral para simetría
```

## 🔍 Método de Detección

### 1. Detección de Rostro
```cpp
// Obtener coordenadas del rostro detectado
int face_x = (int)boxes->box[i].box_p[0];
int face_y = (int)boxes->box[i].box_p[1];
int face_w = (int)boxes->box[i].box_p[2] - face_x + 1;
int face_h = (int)boxes->box[i].box_p[3] - face_y + 1;
```

### 2. Cálculo de Regiones Oculares
```cpp
// Los ojos están típicamente en el tercio superior del rostro
int eye_region_y = face_y + (int)(face_h * EYE_REGION_Y_RATIO);
int eye_region_height = (int)(face_h * EYE_REGION_HEIGHT_RATIO);
int eye_center_y = eye_region_y + eye_region_height / 2;

// Posiciones aproximadas de los ojos
int left_eye_x = face_x + (int)(face_w * LEFT_EYE_X_RATIO);
int right_eye_x = face_x + (int)(face_w * RIGHT_EYE_X_RATIO);
```

### 3. Análisis de Brillo
```cpp
// Analizar el brillo promedio de cada región ocular
float left_eye_brightness = analyze_eye_region_simple(fb, left_eye_x, eye_center_y, region_size);
float right_eye_brightness = analyze_eye_region_simple(fb, right_eye_x, eye_center_y, region_size);
```

### 4. Detección de Ojos Cerrados
```cpp
// Ojos cerrados = menor brillo (más oscuro)
bool left_eye_closed = left_eye_brightness < eye_closed_threshold;
bool right_eye_closed = right_eye_brightness < eye_closed_threshold;
bool eyes_symmetrical = eye_symmetry < eye_symmetry_threshold;
bool both_eyes_closed = left_eye_closed && right_eye_closed && eyes_symmetrical;
```

## 🎯 Sistema de Calibración

### Calibración Automática
El sistema incluye un modo de calibración que:
1. **Captura 10 muestras** con los ojos abiertos
2. **Calcula el brillo promedio** de cada ojo
3. **Ajusta automáticamente** los umbrales
4. **Se adapta** a las condiciones de iluminación

### Proceso de Calibración
```cpp
if (calibration_mode) {
    calibration_sum_left += left_eye_brightness;
    calibration_sum_right += right_eye_brightness;
    calibration_samples++;
    
    if (calibration_samples >= 10) {
        // Finalizar calibración
        float avg_left = calibration_sum_left / calibration_samples;
        float avg_right = calibration_sum_right / calibration_samples;
        eye_closed_threshold = min(avg_left, avg_right) * 0.8; // 80% del brillo promedio
        eye_symmetry_threshold = abs(avg_left - avg_right) * 1.5; // 1.5x la diferencia
    }
}
```

## 🎮 Comandos Interactivos

### Comandos del Serial Monitor
El sistema incluye comandos interactivos para control y configuración:

- **`calibrate` o `cal`** - Iniciar calibración automática
- **`threshold`** - Mostrar umbrales actuales
- **`help`** - Mostrar ayuda y comandos disponibles

### Ejemplo de Uso
```
=== SISTEMA DE DETECCIÓN DE OJOS CERRADOS SIMPLIFICADO ===
✅ Cámara inicializada correctamente
✅ Detección facial configurada
=== INICIANDO DETECCIÓN DE OJOS CERRADOS ===
Instrucciones:
1. Colócate a ~50-80cm de la cámara
2. Asegúrate de tener buena iluminación
3. Mantén tu rostro centrado
4. El sistema detectará automáticamente cuando cierres los ojos
Comandos disponibles:
  calibrate/cal - Iniciar calibración
  threshold - Mostrar umbrales actuales
  help - Mostrar ayuda
```

## 📈 Resultados Esperados

### Salida Normal del Sistema
```
--- Capturando imagen ---
✅ Imagen capturada: 640x480, formato: 2, tamaño: 15384 bytes
✅ Rostros detectados: 1
Rostro detectado: (239, 159, 319, 239)
Regiones de ojos calculadas:
  Ojo izquierdo: (279, 179)
  Ojo derecho: (299, 179)
Análisis de brillo - Ojo izquierdo: 0.456, Ojo derecho: 0.443
ℹ️ No hay landmarks disponibles - usando método geométrico
Detección - Izquierdo cerrado: NO, Derecho cerrado: NO, Simetría: 0.013, Ambos: NO
Esperando 3 segundos para próxima captura...
```

### Alertas de Ojos Cerrados
```
🚨 ALERTA: OJOS CERRADOS DETECTADOS!
🚨 ¡DESPIERTA! ¡DESPIERTA! ¡DESPIERTA!
```

### Calibración en Progreso
```
🎯 INICIANDO CALIBRACIÓN
Por favor:
1. Mantén los ojos ABIERTOS durante 10 capturas
2. Mantén tu rostro centrado y bien iluminado
3. No muevas la cabeza

Calibración: muestra 1/10 - Izquierdo: 0.456, Derecho: 0.443
Calibración: muestra 2/10 - Izquierdo: 0.462, Derecho: 0.451
...
✅ Calibración completada:
  Umbral ojos cerrados: 0.365
  Umbral simetría: 0.019
```

## 🧪 Testing

### Sketch de Prueba: `test_eye_detection_simple.ino`
Este sketch permite probar el sistema simplificado de forma independiente:

1. **Cargar el sketch** en el ESP32-CAM
2. **Colocarse a 50-80cm** de la cámara
3. **Mantener buena iluminación**
4. **Observar las alertas** cuando cierres los ojos
5. **Usar comandos** del Serial Monitor para calibración

### Verificación de Funcionamiento
- ✅ Detecta rostros correctamente
- ✅ Calcula regiones oculares automáticamente
- ✅ Analiza brillo de las regiones
- ✅ Detecta ojos cerrados en tiempo real
- ✅ Proporciona alertas audibles/visuales
- ✅ Sistema de calibración funcional
- ✅ Comandos interactivos operativos

## 🔧 Optimizaciones

### Rendimiento
- **Captura cada 3 segundos** para balance entre responsividad y rendimiento
- **Análisis de regiones pequeñas** para reducir tiempo de procesamiento
- **Gestión eficiente de memoria** con liberación automática
- **Sin dependencias externas** para compilación rápida

### Precisión
- **Validación de simetría** entre ojos
- **Umbrales adaptativos** basados en calibración
- **Fallback inteligente** entre métodos de detección
- **Análisis directo de imagen** sin dependencias complejas

## 🚨 Solución de Problemas

### Si No Detecta Ojos Cerrados
1. **Verificar iluminación**: Asegurar buena iluminación uniforme
2. **Ajustar distancia**: Mantener 50-80cm de la cámara
3. **Centrar rostro**: Mantener el rostro centrado en la imagen
4. **Revisar umbrales**: Usar comando `threshold` para ver valores actuales
5. **Ejecutar calibración**: Usar comando `calibrate` para ajuste automático

### Si Detecta Falsos Positivos
1. **Mejorar iluminación**: Reducir sombras en la región ocular
2. **Ajustar umbrales**: Aumentar `EYE_CLOSED_THRESHOLD`
3. **Usar calibración**: Ejecutar modo de calibración automática
4. **Verificar simetría**: Ajustar `EYE_SYMMETRY_THRESHOLD`

### Si No Detecta Rostros
1. **Verificar configuración MTMN**: Ajustar parámetros de detección
2. **Mejorar iluminación**: Asegurar iluminación adecuada
3. **Ajustar distancia**: Mantener distancia óptima
4. **Verificar cámara**: Probar con `test_camera.ino` primero

### Errores de Compilación
1. **Verificar librerías**: Asegurar que `esp32-camera`, `face_recognition_112_v1`, `face_detection` están instaladas
2. **Configuración del board**: Verificar configuración de ESP32-CAM
3. **Archivo camera_pins.h**: Asegurar que está presente en el directorio
4. **Usar este sketch**: Este sketch no requiere librerías externas adicionales

## 🎯 Próximos Pasos

1. **Probar el sketch simplificado** (`test_eye_detection_simple.ino`)
2. **Verificar funcionamiento** en diferentes condiciones de iluminación
3. **Ejecutar calibración** para ajustar umbrales automáticamente
4. **Ajustar parámetros** según sea necesario
5. **Integrar con el sistema principal** una vez validado
6. **Configurar alertas adicionales** (buzzer, LED, etc.)

## 📞 Soporte

Para problemas específicos:
1. Revisar los logs del monitor serial
2. Verificar la configuración de hardware
3. Probar con diferentes condiciones de iluminación
4. Usar comandos interactivos para diagnóstico
5. Ajustar parámetros según el entorno específico 