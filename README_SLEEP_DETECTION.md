# 🚗 Sistema de Detección de Sueño Inteligente - ESP32-CAM

## 📋 Descripción
Sistema avanzado de detección de fatiga para conductores basado en ESP32-CAM con detección de ojos cerrados y alarma sonora.

## ✨ Características Principales

### 🔧 Mejoras Implementadas
- **Stream de cámara restringido**: Solo el dispositivo que inicia el stream puede ver la cámara
- **Detección mejorada de ojos**: Análisis basado en landmarks faciales
- **Alarma sonora optimizada**: Uso de funciones LEDC para compatibilidad con ESP32
- **Interfaz simplificada**: Eliminado el botón de prueba de cámara que causaba problemas
- **Gestión de errores**: Mejor manejo de errores en el stream y la interfaz web

### 🎯 Funcionalidades
- **Detección automática de rostros** con ESP-WHO
- **Análisis de ojos cerrados** en tiempo real
- **Alarma sonora** cuando se detectan ojos cerrados
- **Interfaz web moderna** y responsiva
- **Stream de video** en tiempo real
- **Configuración flexible** via archivo config.h

## 🛠️ Configuración del Hardware

### Conexiones del Buzzer
```
ESP32-CAM Pin 2 → Buzzer (+)
ESP32-CAM GND  → Buzzer (-)
```

### Cámara
- **Modelo**: AI-Thinker ESP32-CAM
- **Pines**: Configurados automáticamente en `camera_pins.h`

## ⚙️ Configuración del Software

### Archivo `config.h`
```cpp
// WiFi
#define WIFI_SSID "TU_RED_WIFI"
#define WIFI_PASSWORD "TU_PASSWORD"

// Buzzer
#define BUZZER_PIN 2

// Detección de sueño
#define EYES_CLOSED_THRESHOLD 2000    // 2 segundos
#define ALARM_DURATION 3000           // 3 segundos
```

### Parámetros de Alarma
- **Frecuencia alta**: 800 Hz
- **Frecuencia baja**: 600 Hz
- **Duración de tono**: 200 ms
- **Repeticiones**: 3 veces

## 🌐 Uso del Sistema

### 1. Acceso a la Interfaz
1. Conecta el ESP32-CAM a la alimentación
2. Espera a que se conecte al WiFi
3. Abre un navegador y ve a la IP mostrada en el Serial Monitor
4. La página principal es la interfaz de detección de sueño

### 2. Funciones Disponibles
- **📹 Iniciar Stream**: Comienza la transmisión de video
- **⏹️ Detener Stream**: Detiene la transmisión
- **🔊 Probar Alarma**: Prueba el sistema de alarma
- **Toggle Detección**: Activa/desactiva la detección automática

### 3. Indicadores Visuales
- **Cuadrados verdes**: Ojos abiertos detectados
- **Cuadrados rojos**: Ojos cerrados detectados
- **Alerta visual**: Overlay rojo cuando se activa la alarma

## 🔍 Solución de Problemas

### Stream no funciona
1. Verifica que el ESP32 esté conectado al WiFi
2. Asegúrate de usar el puerto 81 para el stream (`:81/stream`)
3. Revisa el Serial Monitor para errores

### Buzzer no suena
1. Verifica las conexiones del buzzer al pin 2
2. Asegúrate de que el buzzer sea compatible con 3.3V
3. Revisa que no haya conflictos de pines

### Detección no funciona
1. Verifica que la cámara esté bien conectada
2. Asegúrate de tener buena iluminación
3. El rostro debe estar a una distancia adecuada (30-100cm)

## 📊 Monitoreo y Debug

### Serial Monitor
El sistema envía información detallada al Serial Monitor:
- Estado de conexión WiFi
- Configuración de la cámara
- Detección de rostros y ojos
- Activación de alarmas

### Logs Importantes
```
Camera init successful!
WiFi conectado exitosamente!
Stream handler iniciado
¡ALERTA DE SUEÑO DETECTADA!
Ojos abiertos - Alarma detenida
```

## 🔒 Seguridad

### Restricciones de Acceso
- **Stream restringido**: Solo el dispositivo que inicia el stream puede ver la cámara
- **Headers de seguridad**: Configurados para prevenir acceso no autorizado
- **Control de sesiones**: Manejo de múltiples conexiones simultáneas

## 📈 Rendimiento

### Optimizaciones Implementadas
- **Frame size**: QVGA (320x240) para mejor rendimiento
- **JPEG quality**: 12 para balance entre calidad y velocidad
- **Detección eficiente**: Solo procesa frames cuando es necesario
- **Gestión de memoria**: Liberación automática de buffers

## 🚀 Próximas Mejoras

### Funcionalidades Planificadas
- [ ] Detección real de parpadeo (no simulada)
- [ ] Análisis de fatiga más avanzado
- [ ] Grabación de eventos
- [ ] Notificaciones por email/SMS
- [ ] Modo de ahorro de energía
- [ ] Calibración automática

### Mejoras Técnicas
- [ ] Machine Learning para mejor detección
- [ ] Compresión de video optimizada
- [ ] Interfaz móvil nativa
- [ ] Base de datos de eventos
- [ ] API REST para integración

## 📝 Notas de Desarrollo

### Cambios Recientes
- ✅ Eliminado botón de prueba de cámara
- ✅ Mejorada detección de ojos cerrados
- ✅ Optimizada configuración del buzzer
- ✅ Restringido acceso al stream
- ✅ Mejorada gestión de errores

### Archivos Modificados
- `app_httpd.cpp`: Stream y detección mejorados
- `sleep_detection_index.cpp`: Interfaz simplificada
- `CameraWebRo.ino`: Configuración del buzzer
- `config.h`: Configuración optimizada

## 🤝 Contribuciones

Para contribuir al proyecto:
1. Fork el repositorio
2. Crea una rama para tu feature
3. Realiza los cambios
4. Envía un pull request

## 📄 Licencia

Este proyecto está bajo la Licencia MIT. Ver el archivo LICENSE para más detalles.

---

**Desarrollado con ❤️ para mejorar la seguridad vial** 