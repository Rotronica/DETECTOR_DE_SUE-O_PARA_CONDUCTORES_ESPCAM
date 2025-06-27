# 🔍 Diagnóstico de Problemas WiFi - ESP32-CAM

## 🚨 **Problema**: No se conecta al WiFi

## 🔧 **Mejoras Implementadas**

### 1. **Debug WiFi Mejorado**
- ✅ Información detallada del proceso de conexión
- ✅ Escaneo de redes WiFi disponibles
- ✅ Diagnóstico de errores específicos
- ✅ Intento de reconexión automática

### 2. **Información de Estado**
- ✅ Dirección IP asignada
- ✅ Dirección MAC del dispositivo
- ✅ Intensidad de señal (RSSI)
- ✅ Estado de conexión detallado

### 3. **Manejo de Errores**
- ✅ Identificación de causas específicas
- ✅ Tiempo límite de conexión (15 segundos)
- ✅ Reconexión automática
- ✅ Mensajes informativos

## 🧪 **Pasos para Diagnosticar**

### **Paso 1: Verificar Configuración**
1. Abre el archivo `config.h`
2. Verifica las credenciales WiFi:
```cpp
#define WIFI_SSID "TU_WIFI_SSID"
#define WIFI_PASSWORD "TU_WIFI_PASSWORD"
```

### **Paso 2: Cargar Código y Revisar Monitor Serial**
Busca estos mensajes:
```
=== INICIANDO SISTEMA DE DETECCION DE SUENO ===
WiFi SSID: TU_WIFI_SSID
Buzzer Pin: 2
Conectando al WiFi...
SSID: TU_WIFI_SSID
Password: TU_WIFI_PASSWORD
```

### **Paso 3: Verificar Escaneo de Redes**
El sistema mostrará las redes disponibles:
```
Escaneando redes WiFi disponibles...
Se encontraron X redes WiFi:
1: Red1 (-45 dBm) Protegida
2: Red2 (-60 dBm) Abierta
```

## 🐛 **Posibles Causas y Soluciones**

### **Causa 1: Credenciales Incorrectas**
**Síntomas**: 
- Error "Contraseña incorrecta"
- Estado WiFi: WL_WRONG_PASSWORD

**Solución**:
1. Verifica el SSID exacto (mayúsculas/minúsculas)
2. Verifica la contraseña exacta
3. Prueba conectarte desde otro dispositivo

### **Causa 2: Red No Encontrada**
**Síntomas**:
- Error "SSID no encontrado"
- Estado WiFi: WL_NO_SSID_AVAIL

**Solución**:
1. Verifica que la red esté activa
2. Verifica que esté en el rango del ESP32
3. Prueba con una red diferente

### **Causa 3: Problema de Hardware**
**Síntomas**:
- No se encuentran redes WiFi
- Error de inicialización

**Solución**:
1. Verifica la alimentación (5V estable)
2. Verifica las conexiones
3. Reinicia el ESP32

### **Causa 4: Red Muy Débil**
**Síntomas**:
- RSSI muy bajo (-70 dBm o menos)
- Conexión inestable

**Solución**:
1. Acerca el ESP32 al router
2. Reduce obstáculos
3. Usa una red más cercana

## 📋 **Checklist de Verificación**

### **Configuración**:
- [ ] SSID correcto (sin espacios extra)
- [ ] Contraseña correcta
- [ ] Red WiFi activa
- [ ] Red en rango del ESP32

### **Hardware**:
- [ ] ESP32-CAM alimentado correctamente
- [ ] Antena WiFi conectada (si aplica)
- [ ] Sin interferencias cercanas
- [ ] Temperatura normal del dispositivo

### **Red**:
- [ ] Router funcionando
- [ ] Red no saturada
- [ ] Protocolo compatible (2.4GHz)
- [ ] Sin restricciones de MAC

## 🔧 **Configuración Recomendada**

### **Para Mejor Conexión**:
```cpp
// En config.h
#define WIFI_SSID "MiRedWiFi"           // Sin espacios extra
#define WIFI_PASSWORD "MiContraseña123"  // Exacta
```

### **Para Debug**:
```cpp
// En config.h
#define DEBUG_ENABLED true
#define DEBUG_SERIAL_BAUD 115200
```

## 🛠️ **Comandos de Prueba**

### **Desde el Monitor Serial**:
- Revisar estado WiFi: `WiFi.status()`
- Ver IP asignada: `WiFi.localIP()`
- Ver RSSI: `WiFi.RSSI()`
- Reconectar: `WiFi.reconnect()`

### **URLs para Probar**:
- **Página principal**: `http://[IP_ESP32]`
- **Estado del sistema**: `http://[IP_ESP32]/status`

## 🎯 **Próximos Pasos**

1. **Verifica las credenciales** en `config.h`
2. **Carga el código actualizado**
3. **Abre el Monitor Serial** (115200 baud)
4. **Revisa los mensajes de debug**
5. **Verifica el escaneo de redes**

## 📞 **Información a Compartir**

Si el problema persiste, comparte:
- Mensajes del Monitor Serial
- Lista de redes encontradas
- Estado WiFi (código de error)
- Configuración de tu red WiFi
- Distancia al router

---

**Códigos de Estado WiFi**:
- `WL_IDLE_STATUS = 0`: Cambiando entre estados
- `WL_NO_SSID_AVAIL = 1`: SSID no encontrado
- `WL_SCAN_COMPLETED = 2`: Escaneo completado
- `WL_CONNECTED = 3`: Conectado
- `WL_CONNECT_FAILED = 4`: Fallo de conexión
- `WL_CONNECTION_LOST = 5`: Conexión perdida
- `WL_DISCONNECTED = 6`: Desconectado 