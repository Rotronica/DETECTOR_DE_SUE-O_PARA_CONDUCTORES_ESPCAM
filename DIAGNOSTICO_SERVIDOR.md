# Diagnóstico de Problemas del Servidor

## 🔴 **Problema: No se puede ingresar al servidor**

### 📋 **Pasos de Diagnóstico**

#### **1. Verificar Serial Monitor**
Abre el Serial Monitor (115200 baud) y busca estos mensajes:

```
=== INICIANDO SERVIDOR ===
Configuración del servidor:
  Puerto: 80
  Max handlers: 16
  Max sockets: 7
  Timeout recv: 30 segundos
  Timeout send: 30 segundos
  LRU purge: Habilitado
Iniciando servidor en puerto: 80
✅ Servidor iniciado correctamente
✓ Handler index registrado
✓ Handler control registrado
✓ Handler status registrado
✓ Handler capture registrado
✓ Handler stream registrado
✓ Handler sleep_detection registrado
✓ Handler stream_status registrado
✅ Todos los handlers registrados correctamente
=== SERVIDOR LISTO ===
🌐 IP: 192.168.1.100
📡 Web: http://192.168.1.100
🎥 Stream: http://192.168.1.100/stream
📊 Status: http://192.168.1.100/status
🔍 Stream Status: http://192.168.1.100/stream_status
🎵 Señal WiFi: -45 dBm
======================
```

#### **2. Verificar Estado WiFi**
Busca estos mensajes de WiFi:

```
=== CONFIGURACION WIFI MEJORADA ===
Configurando WiFi con SSID: TU_SSID
Auto-reconexión: Habilitada
Sleep WiFi: Deshabilitado
Conectando al WiFi...
✅ WiFi conectado exitosamente!
📡 Direccion IP: 192.168.1.100
📶 Señal RSSI: -45 dBm (Excelente)
🔒 Tipo de encriptación: WPA2-PSK
🌐 DNS: Google DNS (8.8.8.8, 8.8.4.4)
```

### 🔍 **Posibles Causas y Soluciones**

#### **❌ Problema 1: WiFi no conectado**
**Síntomas:**
- Mensaje: "⚠️ ADVERTENCIA: WiFi no conectado, pero iniciando servidor de todos modos"
- No se muestra IP en el Serial Monitor

**Soluciones:**
1. **Verificar credenciales WiFi** en `config.h`
2. **Reiniciar el router**
3. **Acercar el ESP32 al router**
4. **Verificar que el router esté funcionando**

#### **❌ Problema 2: Puerto 80 ocupado**
**Síntomas:**
- Error: "❌ ERROR al iniciar servidor"
- Mensaje sobre puerto alternativo 8080

**Soluciones:**
1. **Usar el puerto alternativo**: `http://IP:8080`
2. **Reiniciar el ESP32**
3. **Verificar que no haya otros servicios en puerto 80**

#### **❌ Problema 3: Memoria insuficiente**
**Síntomas:**
- Error de memoria en compilación
- Servidor no inicia

**Soluciones:**
1. **Reducir calidad JPEG**: Cambiar `CAMERA_JPEG_QUALITY` a 20 en `config.h`
2. **Reducir frame size**: Cambiar a `FRAMESIZE_VGA`
3. **Deshabilitar funciones no esenciales**

#### **❌ Problema 4: IP no accesible**
**Síntomas:**
- Servidor inicia correctamente
- IP se muestra en Serial Monitor
- No se puede acceder desde el navegador

**Soluciones:**
1. **Verificar que estés en la misma red WiFi**
2. **Probar con IP directa**: `http://192.168.1.100`
3. **Verificar firewall del router**
4. **Probar desde otro dispositivo**

### 🛠️ **Comandos de Verificación**

#### **1. Verificar Estado del Servidor**
```cpp
// En el Serial Monitor, busca:
✅ Servidor iniciado correctamente
✅ Todos los handlers registrados correctamente
=== SERVIDOR LISTO ===
```

#### **2. Verificar Estado WiFi**
```cpp
// En el Serial Monitor, busca:
✅ WiFi conectado exitosamente!
📡 Direccion IP: [IP_ADDRESS]
📶 Señal RSSI: [RSSI_VALUE] dBm
```

#### **3. Verificar Endpoints**
Prueba estos URLs en tu navegador:
- `http://[IP]/` - Página principal
- `http://[IP]/status` - Estado del sistema
- `http://[IP]/sleep_detection` - Interfaz de detección
- `http://[IP]/stream_status` - Estado del stream

### 🔧 **Soluciones Rápidas**

#### **Solución 1: Reinicio Completo**
1. **Desconectar alimentación** del ESP32
2. **Esperar 10 segundos**
3. **Reconectar alimentación**
4. **Observar Serial Monitor**

#### **Solución 2: Verificar Configuración WiFi**
```cpp
// En config.h, verificar:
#define WIFI_SSID "TU_SSID_CORRECTO"
#define WIFI_PASSWORD "TU_PASSWORD_CORRECTO"
```

#### **Solución 3: Usar Puerto Alternativo**
Si el puerto 80 falla, el sistema automáticamente usa el puerto 8080:
- `http://[IP]:8080`

#### **Solución 4: Verificar Red**
1. **Conectar tu dispositivo** a la misma red WiFi
2. **Verificar que no estés en modo hotspot**
3. **Probar desde otro dispositivo** (teléfono, tablet)

### 📊 **Información de Debug**

#### **Mensajes Importantes en Serial Monitor**
```
✅ = Éxito
⚠️ = Advertencia (funciona pero con limitaciones)
❌ = Error (no funciona)
🔄 = Reintentando
📡 = Información de red
📶 = Información de señal
🌐 = Información de servidor
```

#### **Estados WiFi**
```
WL_CONNECTED = Conectado
WL_DISCONNECTED = Desconectado
WL_CONNECT_FAILED = Fallo de conexión
WL_NO_SSID_AVAIL = SSID no encontrado
WL_CONNECTION_LOST = Conexión perdida
```

### 🎯 **Próximos Pasos**

1. **Abrir Serial Monitor** y observar los mensajes
2. **Identificar el problema** usando la tabla de síntomas
3. **Aplicar la solución** correspondiente
4. **Probar acceso** al servidor
5. **Si persiste**, usar las soluciones rápidas

### 📞 **Soporte Adicional**

Si los problemas persisten:
1. **Compartir mensajes** del Serial Monitor
2. **Verificar configuración** de red
3. **Probar con configuración mínima**
4. **Consultar documentación** adicional

---

**Nota**: El sistema está diseñado para ser robusto y manejar automáticamente muchos problemas de conectividad. Si el servidor no inicia, revisa primero el Serial Monitor para identificar la causa específica. 