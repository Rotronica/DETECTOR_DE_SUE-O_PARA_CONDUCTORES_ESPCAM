# 🔍 Diagnóstico de Problemas de Stream - ESP32-CAM

## 🚨 Problema: "Error: No se pudo conectar al stream"

### 📋 Pasos de Diagnóstico

#### 1. **Verificar Conexión WiFi**
```bash
# En el Serial Monitor deberías ver:
WiFi conectado exitosamente!
Direccion IP: 192.168.x.x
```

#### 2. **Verificar Servidor Web**
- Abre un navegador y ve a: `http://[IP_ESP32]`
- Deberías ver la interfaz de detección de sueño
- Si no carga, el problema es de conectividad básica

#### 3. **Verificar Endpoint de Status**
- Ve a: `http://[IP_ESP32]/status`
- Deberías recibir un JSON con la configuración de la cámara
- Si no funciona, el servidor web no está respondiendo

#### 4. **Verificar Puerto del Stream**
- El stream está en el puerto 81: `http://[IP_ESP32]:81/stream`
- Verifica que no haya firewall bloqueando el puerto 81

#### 5. **Verificar en el Serial Monitor**
```
=== STREAM HANDLER INICIADO ===
Cliente conectado desde: Sesión activa
Headers configurados, iniciando loop de stream
Frame capturado: 320x240, formato: 0, len: 12345
```

## 🔧 Soluciones Comunes

### **Problema 1: Puerto 81 Bloqueado**
**Síntomas**: Error de conexión al stream, pero la página principal funciona
**Solución**:
1. Verificar firewall del router
2. Cambiar puerto en `config.h`:
```cpp
#define STREAM_SERVER_PORT 82  // Cambiar de 81 a 82
```

### **Problema 2: Memoria Insuficiente**
**Síntomas**: Stream se inicia pero se cuelga después de unos segundos
**Solución**:
1. Reducir calidad JPEG en `config.h`:
```cpp
#define CAMERA_JPEG_QUALITY 20  // Aumentar de 12 a 20
```

2. Reducir tamaño de frame:
```cpp
#define CAMERA_FRAME_SIZE FRAMESIZE_VGA  // Cambiar de QVGA a VGA
```

### **Problema 3: Cámara No Inicializada**
**Síntomas**: Error en la captura de frames
**Solución**:
1. Verificar conexiones de la cámara
2. Reiniciar el ESP32-CAM
3. Verificar alimentación estable

### **Problema 4: Múltiples Conexiones**
**Síntomas**: Stream funciona intermitentemente
**Solución**:
1. Cerrar todas las pestañas del navegador
2. Limpiar caché del navegador
3. Usar modo incógnito

## 🛠️ Herramientas de Diagnóstico

### **Botón "Probar Conexión"**
- Verifica que el servidor web esté funcionando
- Muestra el estado de la cámara
- Confirma que los endpoints responden

### **Console del Navegador**
Abre las herramientas de desarrollador (F12) y revisa:
```javascript
// Mensajes esperados:
"Verificando estado del servidor antes de conectar al stream..."
"Servidor OK, iniciando stream..."
"Intentando conectar al stream en: http://192.168.x.x:81/stream"
"Stream cargado correctamente"
```

### **Serial Monitor**
Busca estos mensajes:
```
=== STREAM HANDLER INICIADO ===
Cliente conectado desde: Sesión activa
Headers configurados, iniciando loop de stream
Frame capturado: 320x240, formato: 0, len: 12345
MJPG: 12345B 100ms (10.0fps), AVG: 95ms (10.5fps)
```

## 🔄 Reinicio del Sistema

### **Reinicio Completo**
1. Desconectar alimentación del ESP32-CAM
2. Esperar 10 segundos
3. Reconectar alimentación
4. Esperar a que se conecte al WiFi
5. Probar el stream nuevamente

### **Reinicio del Navegador**
1. Cerrar todas las pestañas del navegador
2. Limpiar caché y cookies
3. Reiniciar el navegador
4. Abrir la página en modo incógnito

## 📊 Verificación de Configuración

### **Archivo config.h**
```cpp
// Verificar estas configuraciones:
#define WIFI_SSID "TU_RED_WIFI"
#define WIFI_PASSWORD "TU_PASSWORD"
#define STREAM_SERVER_PORT 81
#define CAMERA_FRAME_SIZE FRAMESIZE_QVGA
#define CAMERA_JPEG_QUALITY 12
```

### **Verificación de Pines**
```cpp
// En camera_pins.h, verificar que esté seleccionado:
#define CAMERA_MODEL_AI_THINKER
```

## 🚀 Optimizaciones para Mejor Rendimiento

### **Reducir Latencia**
```cpp
// En config.h
#define CAMERA_JPEG_QUALITY 15  // Balance entre calidad y velocidad
#define CAMERA_FRAME_SIZE FRAMESIZE_QVGA  // 320x240 es óptimo
```

### **Aumentar Estabilidad**
```cpp
// En app_httpd.cpp, aumentar buffers
config.max_open_sockets = 10;  // Más conexiones simultáneas
config.lru_purge_enable = true;  // Limpieza automática de memoria
```

## 📞 Contacto para Soporte

Si los problemas persisten:
1. Revisar logs completos del Serial Monitor
2. Verificar configuración de red
3. Probar con diferentes navegadores
4. Verificar que el ESP32-CAM tenga suficiente memoria

---

**Documentación de diagnóstico para el sistema de detección de sueño ESP32-CAM** 