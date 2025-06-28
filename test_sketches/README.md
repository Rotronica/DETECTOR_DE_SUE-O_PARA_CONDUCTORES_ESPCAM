# Test Sketches para ESP32-CAM

Este directorio contiene sketches de prueba para verificar el funcionamiento del ESP32-CAM antes de usar el sistema principal de detección de sueño.

## 📁 Archivos Disponibles

### 1. `test_esp32.ino` - Test Básico del ESP32
**Propósito**: Verificar que el ESP32 funciona correctamente
- ✅ Verifica la comunicación serial
- ✅ Prueba el LED integrado
- ✅ Confirma que el ESP32 responde

**Uso**: Cargar y abrir el monitor serial para ver los mensajes de prueba.

### 2. `test_camera.ino` - Test de la Cámara
**Propósito**: Verificar que la cámara funciona correctamente
- ✅ Inicializa la cámara
- ✅ Captura imágenes
- ✅ Muestra información de la imagen capturada

**Uso**: Cargar y abrir el monitor serial para ver la información de las capturas.

### 3. `test_face_detection/` - Test de Detección Facial Básico
**Propósito**: Verificar la detección facial básica
- ✅ Detecta rostros en la imagen
- ✅ Muestra coordenadas de los rostros detectados
- ✅ Verifica que la librería de detección funciona

**Uso**: Cargar el sketch y verificar que detecta rostros correctamente.

### 4. `test_face_detection_improved/` - Test de Detección Facial Mejorado
**Propósito**: Verificar la detección facial con landmarks
- ✅ Detecta rostros con landmarks
- ✅ Muestra coordenadas de ojos, nariz y boca
- ✅ Valida la calidad de los landmarks detectados
- ✅ Proporciona sugerencias de mejora

**Uso**: Cargar el sketch y verificar que los landmarks son precisos.

### 5. `test_eye_detection_standalone.ino` - Test de Detección de Ojos Standalone ⭐ **NUEVO**
**Propósito**: Sistema completo de detección de ojos cerrados completamente independiente
- ✅ **Sin dependencias externas**: Incluye toda la configuración necesaria
- ✅ **Fácil compilación**: No requiere archivos adicionales
- ✅ Detecta rostros y calcula regiones de ojos automáticamente
- ✅ Analiza el brillo de las regiones oculares
- ✅ Detecta ojos cerrados basado en análisis de imagen
- ✅ Sistema de calibración automática
- ✅ Funciona incluso con landmarks incorrectos
- ✅ Proporciona alertas en tiempo real
- ✅ Comandos interactivos por Serial Monitor

**Uso**: 
1. Cargar el sketch directamente (no requiere archivos adicionales)
2. Colocarse a 50-80cm de la cámara
3. Mantener buena iluminación
4. El sistema detectará automáticamente cuando cierres los ojos
5. Usar comandos del Serial Monitor:
   - `calibrate` o `cal` - Iniciar calibración
   - `threshold` - Mostrar umbrales actuales
   - `help` - Mostrar ayuda

## 🔧 Configuración Requerida

### Hardware
- ESP32-CAM con cámara OV2640
- Cable USB para programación
- Fuente de alimentación estable

### Software
- Arduino IDE 1.8.x o 2.x
- ESP32 Board Package
- Librerías requeridas:
  - `esp32-camera`
  - `face_recognition_112_v1`
  - `face_detection`

### Configuración del Board
```
Board: "AI Thinker ESP32-CAM"
Upload Speed: 115200
CPU Frequency: 240MHz
Flash Frequency: 80MHz
Flash Mode: QIO
Flash Size: 4MB
Partition Scheme: Default 4MB with spiffs
```

## 📋 Orden de Pruebas Recomendado

1. **`test_esp32.ino`** - Verificar que el ESP32 funciona
2. **`test_camera.ino`** - Verificar que la cámara funciona
3. **`test_face_detection/`** - Verificar detección facial básica
4. **`test_face_detection_improved/`** - Verificar landmarks
5. **`test_eye_detection_standalone.ino`** - Probar detección de ojos cerrados

## 🚨 Solución de Problemas

### Error de Compilación
- Verificar que todas las librerías están instaladas
- Verificar la configuración del board
- **Para problemas con archivos externos**: Usar `test_eye_detection_standalone.ino`
- **Para problemas con librerías externas**: Usar `test_eye_detection_standalone.ino`

### Cámara No Funciona
- Verificar las conexiones físicas
- Verificar la configuración de pines (incluida en el sketch standalone)
- Probar con `test_camera.ino` primero

### No Detecta Rostros
- Verificar la iluminación
- Ajustar la distancia a la cámara (50-80cm)
- Verificar que el rostro está centrado

### Landmarks Incorrectos
- Mejorar la iluminación
- Aumentar la distancia a la cámara
- Centrar mejor el rostro
- Usar `test_eye_detection_standalone.ino` que no depende de landmarks

## 📊 Interpretación de Resultados

### Detección Facial Exitosa
```
✅ Rostros detectados: 1
Rostro 0:
  Box: (239.0, 159.0, 319.0, 239.0)
  Score: 0.963
```

### Landmarks Válidos
```
Landmarks disponibles: SÍ
  Ojo izquierdo: (273.2, 196.4)
  Ojo derecho: (272.8, 225.3)
  Distancia entre ojos: 50+ píxeles
```

### Landmarks Inválidos
```
⚠️ Landmarks de ojos muy cercanos (posible error)
  Distancia entre ojos: < 20 píxeles
  💡 Sugerencias:
    - Aumenta la distancia a la cámara
    - Mejora la iluminación
    - Centra mejor tu rostro
```

### Sistema Standalone en Acción
```
Rostro detectado: (239, 159, 319, 239)
Regiones de ojos calculadas:
  Ojo izquierdo: (279, 179)
  Ojo derecho: (299, 179)
Análisis de brillo - Ojo izquierdo: 0.456, Ojo derecho: 0.443
ℹ️ No hay landmarks disponibles - usando método geométrico
Detección - Izquierdo cerrado: NO, Derecho cerrado: NO, Simetría: 0.013, Ambos: NO
```

## 🎯 Próximos Pasos

Una vez que todos los tests pasen correctamente:

1. **Volver al sketch principal** (`CameraWebRo.ino`)
2. **Verificar la configuración** en `config.h`
3. **Probar el sistema completo** de detección de sueño
4. **Configurar el servidor web** para monitoreo remoto

## 📞 Soporte

Si encuentras problemas:
1. Revisar los logs del monitor serial
2. Verificar la configuración del hardware
3. Probar los sketches en orden
4. **Para problemas de compilación**: Usar `test_eye_detection_standalone.ino`
5. Consultar la documentación principal del proyecto 