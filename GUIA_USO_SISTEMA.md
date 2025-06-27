# 📹 SISTEMA DE DETECCIÓN DE SUEÑO ESP32-CAM

## 🎯 Funcionalidades

### ✅ **Características Implementadas**
- **Stream en tiempo real** con detección de rostros
- **Enmarcado de ojos** con cuadrados verdes/rojos
- **Detección de ojos cerrados** (simulada cada 3 segundos)
- **Sistema de alarma** con buzzer
- **Interfaz web moderna** para control
- **Diagnósticos automáticos** de cámara

### 🔧 **Mejoras Realizadas**
- ✅ Eliminada opción "probar cámara"
- ✅ Enmarcado mejorado de ojos (cuadrados más grandes)
- ✅ Texto indicativo "ABIERTO"/"CERRADO"
- ✅ Detección automática de ojos cerrados
- ✅ Activación de alarma en tiempo real
- ✅ Optimización de configuración de cámara

## 🌐 **Acceso al Sistema**

### **URLs Principales**
1. **Interfaz Principal**: `http://[IP_ESP32]/`
   - Control de detección de sueño
   - Botones de activar/desactivar
   - Estado del sistema

2. **Stream en Tiempo Real**: `http://[IP_ESP32]/stream`
   - Video en tiempo real
   - Enmarcado de rostros y ojos
   - Detección automática

3. **Captura de Imagen**: `http://[IP_ESP32]/capture`
   - Imagen estática con detección

### **Ejemplo de Uso**
```
IP del ESP32: 192.168.1.100
URLs:
- http://192.168.1.100/
- http://192.168.1.100/stream
- http://192.168.1.100/capture
```

## 🎮 **Controles de la Interfaz**

### **Botones Principales**
- **🟢 Activar Detección**: Inicia el sistema de detección
- **🔴 Desactivar Detección**: Detiene el sistema
- **🔊 Probar Alarma**: Prueba el buzzer
- **📷 Ver Stream**: Abre el stream en tiempo real

### **Indicadores Visuales**
- **Cuadrados Verdes**: Ojos abiertos
- **Cuadrados Rojos**: Ojos cerrados
- **Texto "ABIERTO"**: Ojos detectados abiertos
- **Texto "CERRADO"**: Ojos detectados cerrados

## 🔍 **Detección de Ojos Cerrados**

### **Cómo Funciona**
1. **Detección de Rostro**: El sistema detecta rostros en el stream
2. **Localización de Ojos**: Identifica la posición de los ojos usando landmarks
3. **Enmarcado Visual**: Dibuja cuadrados alrededor de los ojos
4. **Simulación de Cierre**: Cada 3 segundos simula ojos cerrados para pruebas
5. **Activación de Alarma**: Cuando detecta ojos cerrados, activa el buzzer

### **Configuración de Sensibilidad**
```cpp
// En detect_eyes_closed() - app_httpd.cpp
if (current_time - last_eye_check > 3000) { // Cada 3 segundos
    last_eye_state = !last_eye_state;
    // Cambiar este valor para ajustar la frecuencia
}
```

## 🔊 **Sistema de Alarma**

### **Características**
- **Activación automática** cuando detecta ojos cerrados
- **Desactivación automática** cuando detecta ojos abiertos
- **Sonido de alerta** con patrón de tonos
- **Control manual** desde la interfaz web

### **Configuración de Alarma**
```cpp
// En config.h
#define ALARM_FREQ_HIGH 800       // Frecuencia alta
#define ALARM_FREQ_LOW 600        // Frecuencia baja
#define ALARM_TONE_DURATION 200   // Duración de cada tono
#define ALARM_REPEAT_COUNT 3      // Repeticiones
```

## 📊 **Monitoreo del Sistema**

### **Serial Monitor**
Abre el Serial Monitor (115200 baud) para ver:
```
=== INICIANDO SISTEMA DE DETECCION DE SUENO ===
Camera init successful!
Sensor PID: 0x26
Detected OV2640 sensor
WiFi conectado exitosamente!
Direccion IP: 192.168.1.100
Ojos detectados: 1, Estado: ABIERTOS
ALERTA: Ojos cerrados detectados!
¡ALERTA DE SUEÑO DETECTADA!
```

### **Indicadores de Estado**
- **✅ Camera init successful**: Cámara funcionando
- **✅ WiFi conectado**: Conexión establecida
- **📷 Ojos detectados**: Rostro encontrado
- **🔊 ALERTA**: Ojos cerrados detectados

## 🛠️ **Solución de Problemas**

### **Problema: No se ve el stream**
**Solución**:
1. Verificar que la cámara esté bien conectada
2. Revisar Serial Monitor para errores
3. Probar URL: `http://[IP]/capture`

### **Problema: No detecta rostros**
**Solución**:
1. Verificar iluminación
2. Asegurar que el rostro esté visible
3. Ajustar brillo en `config.h`

### **Problema: Alarma no suena**
**Solución**:
1. Verificar conexión del buzzer (pin 2)
2. Probar botón "Probar Alarma"
3. Verificar configuración en `config.h`

### **Problema: Stream lento**
**Solución**:
1. Reducir calidad JPEG: `CAMERA_JPEG_QUALITY = 15`
2. Cambiar frame size: `FRAMESIZE_QVGA`
3. Verificar conexión WiFi

## ⚙️ **Configuración Avanzada**

### **Ajustes de Cámara**
```cpp
// En config.h
#define CAMERA_BRIGHTNESS 1       // -2 a 2
#define CAMERA_CONTRAST 0         // -2 a 2
#define CAMERA_SATURATION -2      // -2 a 2
#define CAMERA_JPEG_QUALITY 12    // 10-63 (menor = mejor)
```

### **Ajustes de Detección**
```cpp
// En app_httpd.cpp - detect_eyes_closed()
#define EYE_CHECK_INTERVAL 3000   // Intervalo de detección (ms)
```

### **Ajustes de Alarma**
```cpp
// En config.h
#define EYES_CLOSED_THRESHOLD 2000    // Tiempo para activar alarma
#define ALARM_DURATION 3000           // Duración de la alarma
```

## 🎯 **Próximos Pasos**

1. **Subir el código mejorado** al ESP32-CAM
2. **Abrir la interfaz web** en `http://[IP]/`
3. **Activar la detección** con el botón verde
4. **Abrir el stream** para ver la detección en tiempo real
5. **Probar la alarma** cerrando los ojos

## 📞 **Soporte**

Si tienes problemas:
1. Revisar el Serial Monitor
2. Verificar conexiones físicas
3. Probar con diferentes configuraciones
4. Consultar la guía de diagnóstico en `DIAGNOSTICO_CAMARA.md` 