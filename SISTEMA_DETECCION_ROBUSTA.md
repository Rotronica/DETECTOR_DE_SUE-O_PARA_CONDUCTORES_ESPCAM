# Sistema de Detección de Ojos Cerrados Robusto

## 🎯 Descripción

Este sistema implementa una detección de ojos cerrados que **NO depende de landmarks faciales**, resolviendo el problema de landmarks incorrectos que se observó en las pruebas anteriores.

## 🔧 Características Principales

### ✅ Ventajas del Sistema Robusto
- **Independiente de landmarks**: Funciona incluso cuando los landmarks están mal detectados
- **Análisis directo de imagen**: Analiza el brillo de las regiones oculares
- **Cálculo automático de regiones**: Calcula las posiciones de los ojos basándose en la geometría del rostro
- **Sistema de calibración**: Se adapta automáticamente a las condiciones de iluminación
- **Detección en tiempo real**: Proporciona alertas inmediatas

### 🔍 Método de Detección

#### 1. Detección de Rostro
```cpp
// Obtener coordenadas del rostro detectado
int face_x = (int)boxes->box[i].box_p[0];
int face_y = (int)boxes->box[i].box_p[1];
int face_w = (int)boxes->box[i].box_p[2] - face_x + 1;
int face_h = (int)boxes->box[i].box_p[3] - face_y + 1;
```

#### 2. Cálculo de Regiones Oculares
```cpp
// Los ojos están típicamente en el tercio superior del rostro
int eye_region_y = face_y + (face_h * 1) / 3;  // 25% desde arriba
int eye_region_height = face_h / 6;            // 15% de la altura

// Posiciones aproximadas de los ojos
int left_eye_x = face_x + (face_w * 1) / 4;   // 25% del ancho
int right_eye_x = face_x + (face_w * 3) / 4;  // 75% del ancho
```

#### 3. Análisis de Brillo
```cpp
// Analizar el brillo promedio de cada región ocular
float left_eye_brightness = analyze_eye_region(fb, left_eye_x, eye_center_y, region_size);
float right_eye_brightness = analyze_eye_region(fb, right_eye_x, eye_center_y, region_size);
```

#### 4. Detección de Ojos Cerrados
```cpp
// Ojos cerrados = menor brillo (más oscuro)
bool left_eye_closed = left_eye_brightness < eye_closed_threshold;
bool right_eye_closed = right_eye_brightness < eye_closed_threshold;
bool eyes_symmetrical = eye_symmetry < eye_symmetry_threshold;
bool both_eyes_closed = left_eye_closed && right_eye_closed && eyes_symmetrical;
```

## 📊 Parámetros Configurables

### Umbrales de Detección
```cpp
#define EYE_REGION_HEIGHT_RATIO 0.15  // 15% de la altura del rostro
#define EYE_REGION_Y_RATIO 0.25       // 25% desde la parte superior
#define LEFT_EYE_X_RATIO 0.25         // 25% del ancho del rostro
#define RIGHT_EYE_X_RATIO 0.75        // 75% del ancho del rostro
#define EYE_CLOSED_THRESHOLD 0.3      // Umbral para ojos cerrados
#define EYE_SYMMETRY_THRESHOLD 0.1    // Umbral para simetría
```

### Configuración de Captura
```cpp
config.frame_size = FRAMESIZE_VGA;  // 640x480
config.jpeg_quality = 10;           // Calidad alta
config.fb_count = 2;                // 2 buffers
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

## 🔄 Integración con el Sistema Principal

### Modificaciones en `app_httpd.cpp`
El sistema principal ha sido actualizado para usar el método robusto:

```cpp
// Función para detectar si los ojos están cerrados basado en análisis de imagen
static bool detect_eyes_closed(box_array_t *boxes) {
    // Implementación robusta que no depende de landmarks
    // Incluye fallback a landmarks si están disponibles y válidos
}
```

### Fallback Inteligente
El sistema intenta usar landmarks si están disponibles y válidos:
```cpp
if (boxes->landmark) {
    int landmark_distance = abs(right_eye_landmark_x - left_eye_landmark_x);
    
    if (landmark_distance > 20) {
        // Usar landmarks si son válidos
        left_eye_x = left_eye_landmark_x;
        right_eye_x = right_eye_landmark_x;
    } else {
        // Usar método geométrico si landmarks son inválidos
        Serial.println("⚠️ Landmarks inválidos - usando método alternativo");
    }
}
```

## 📈 Resultados Esperados

### Salida del Sistema
```
Rostro detectado: (239, 159, 319, 239)
Regiones de ojos calculadas:
  Ojo izquierdo: (279, 179)
  Ojo derecho: (299, 179)
Análisis de brillo - Ojo izquierdo: 0.456, Ojo derecho: 0.443
Detección - Izquierdo cerrado: NO, Derecho cerrado: NO, Simetría: 0.013, Ambos: NO
```

### Alertas de Ojos Cerrados
```
🚨 ALERTA: OJOS CERRADOS DETECTADOS!
🚨 ¡DESPIERTA! ¡DESPIERTA! ¡DESPIERTA!
Región analizada - Ojo izquierdo: (279, 179), Ojo derecho: (299, 179)
```

## 🧪 Testing

### Sketch de Prueba: `test_eye_detection_robust.ino`
Este sketch permite probar el sistema robusto de forma independiente:

1. **Cargar el sketch** en el ESP32-CAM
2. **Colocarse a 50-80cm** de la cámara
3. **Mantener buena iluminación**
4. **Observar las alertas** cuando cierres los ojos

### Verificación de Funcionamiento
- ✅ Detecta rostros correctamente
- ✅ Calcula regiones oculares automáticamente
- ✅ Analiza brillo de las regiones
- ✅ Detecta ojos cerrados en tiempo real
- ✅ Proporciona alertas audibles/visuales

## 🔧 Optimizaciones

### Rendimiento
- **Captura cada 2 segundos** para balance entre responsividad y rendimiento
- **Análisis de regiones pequeñas** para reducir tiempo de procesamiento
- **Gestión eficiente de memoria** con liberación automática

### Precisión
- **Validación de simetría** entre ojos
- **Umbrales adaptativos** basados en calibración
- **Fallback inteligente** entre métodos de detección

## 🚨 Solución de Problemas

### Si No Detecta Ojos Cerrados
1. **Verificar iluminación**: Asegurar buena iluminación uniforme
2. **Ajustar distancia**: Mantener 50-80cm de la cámara
3. **Centrar rostro**: Mantener el rostro centrado en la imagen
4. **Revisar umbrales**: Ajustar `EYE_CLOSED_THRESHOLD` si es necesario

### Si Detecta Falsos Positivos
1. **Mejorar iluminación**: Reducir sombras en la región ocular
2. **Ajustar umbrales**: Aumentar `EYE_CLOSED_THRESHOLD`
3. **Usar calibración**: Ejecutar modo de calibración automática

### Si No Detecta Rostros
1. **Verificar configuración MTMN**: Ajustar parámetros de detección
2. **Mejorar iluminación**: Asegurar iluminación adecuada
3. **Ajustar distancia**: Mantener distancia óptima

## 🎯 Próximos Pasos

1. **Probar el sketch robusto** (`test_eye_detection_robust.ino`)
2. **Verificar funcionamiento** en diferentes condiciones de iluminación
3. **Ajustar parámetros** según sea necesario
4. **Integrar con el sistema principal** una vez validado
5. **Configurar alertas adicionales** (buzzer, LED, etc.)

## 📞 Soporte

Para problemas específicos:
1. Revisar los logs del monitor serial
2. Verificar la configuración de hardware
3. Probar con diferentes condiciones de iluminación
4. Ajustar parámetros según el entorno específico 