# 🔍 Diagnóstico de Problemas de Puertos - ESP32-CAM

## 🚨 Problema: `ERR_CONNECTION_REFUSED` en puerto 81

### 📋 Análisis del Error

El error `ERR_CONNECTION_REFUSED` indica que:
1. **El servidor de stream no se inició correctamente**
2. **El puerto 81 está bloqueado por firewall**
3. **Hay un conflicto de puertos**
4. **El ESP32 no tiene suficiente memoria para iniciar ambos servidores**

### 🔧 Soluciones Implementadas

#### **1. Detección Automática de Puertos** ✅
- El sistema ahora prueba automáticamente los puertos 81 y 82
- Si el puerto 81 falla, intenta con el puerto 82
- Guarda el puerto que funciona para uso posterior

#### **2. Mejor Debug del Servidor** ✅
- Mensajes detallados en el Serial Monitor
- Información sobre el estado de cada servidor
- Errores específicos con códigos de error

#### **3. Verificación de Servidores** ✅
- Botón "🔍 Probar Servidores" que verifica ambos servidores
- Detección automática del puerto de stream
- Mensajes informativos sobre el estado

## 🛠️ Pasos de Diagnóstico

### **Paso 1: Verificar Serial Monitor**
Busca estos mensajes al iniciar:
```
Starting web server on port: '80'
Web server started successfully!
Starting stream server on port: '81'
Stream server started successfully!
Stream available at: http://192.168.x.x:81/stream
```

### **Paso 2: Verificar Puertos Alternativos**
Si el puerto 81 falla, deberías ver:
```
Error starting stream server on port 81: [ERROR_CODE]
Trying alternative port 82...
Stream server started successfully on alternative port!
Stream available at: http://192.168.x.x:82/stream
```

### **Paso 3: Usar Herramientas de Diagnóstico**
1. Presiona "🔍 Probar Servidores"
2. Revisa la console del navegador (F12)
3. Verifica los mensajes de detección de puertos

## 🔧 Soluciones Manuales

### **Solución 1: Cambiar Puerto del Stream**
En `config.h`, cambia:
```cpp
#define STREAM_SERVER_PORT 82  // Cambiar de 81 a 82
```

### **Solución 2: Verificar Firewall**
1. Verifica que el router no bloquee el puerto 81
2. Prueba con el puerto 82 como alternativa
3. Verifica configuraciones de red

### **Solución 3: Reducir Uso de Memoria**
En `config.h`, ajusta:
```cpp
#define CAMERA_JPEG_QUALITY 20  // Aumentar (menor calidad)
#define CAMERA_FRAME_SIZE FRAMESIZE_QVGA  // Mantener QVGA
```

### **Solución 4: Reiniciar Completamente**
1. Desconectar alimentación del ESP32-CAM
2. Esperar 10 segundos
3. Reconectar alimentación
4. Verificar mensajes de inicio

## 📊 Verificación de Configuración

### **Archivo config.h**
```cpp
// Verificar estas configuraciones:
#define WEB_SERVER_PORT 80
#define STREAM_SERVER_PORT 81
#define STREAM_SERVER_PORT_ALT 82
#define CAMERA_JPEG_QUALITY 12
#define CAMERA_FRAME_SIZE FRAMESIZE_QVGA
```

### **Verificación de Memoria**
El ESP32-CAM necesita suficiente memoria para:
- Servidor web (puerto 80)
- Servidor de stream (puerto 81/82)
- Procesamiento de cámara
- Detección de rostros

## 🚀 Optimizaciones para Evitar Conflictos

### **Configuración Recomendada**
```cpp
// En config.h
#define CAMERA_JPEG_QUALITY 15  // Balance calidad/velocidad
#define CAMERA_FRAME_SIZE FRAMESIZE_QVGA  // 320x240
#define MAX_CLIENTS 4  // Reducir conexiones simultáneas
```

### **Configuración de Servidores**
```cpp
// En app_httpd.cpp
config.max_open_sockets = 7;  // Reducir para web server
config.max_open_sockets = 10; // Aumentar para stream server
```

## 🔍 Herramientas de Diagnóstico

### **Console del Navegador**
Busca estos mensajes:
```javascript
"Servidor web respondiendo correctamente"
"Probando puerto: 81"
"Puerto 81 funciona correctamente"
"Puerto de stream detectado: 81"
```

### **Serial Monitor**
Busca estos mensajes:
```
Starting web server on port: '80'
Web server started successfully!
Starting stream server on port: '81'
Stream server started successfully!
```

## 🐛 Problemas Comunes y Soluciones

### **Problema: Solo funciona el servidor web**
**Causa**: Memoria insuficiente para ambos servidores
**Solución**: Reducir calidad de imagen y tamaño de frame

### **Problema: Puerto 81 bloqueado**
**Causa**: Firewall o configuración de red
**Solución**: Usar puerto 82 o verificar configuración de red

### **Problema: Servidor de stream se cuelga**
**Causa**: Múltiples conexiones simultáneas
**Solución**: Reducir `max_open_sockets` y limpiar conexiones

### **Problema: Error al iniciar servidor**
**Causa**: Puerto ya en uso o configuración incorrecta
**Solución**: Reiniciar ESP32 y verificar configuración

## 📞 Contacto para Soporte

Si los problemas persisten:
1. Compartir mensajes completos del Serial Monitor
2. Indicar qué puertos se están probando
3. Verificar configuración de red
4. Probar con diferentes navegadores

---

**Documentación de diagnóstico para problemas de puertos en ESP32-CAM** 