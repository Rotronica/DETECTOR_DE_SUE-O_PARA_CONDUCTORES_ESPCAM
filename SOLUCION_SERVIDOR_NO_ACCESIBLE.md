# Solución: Servidor No Accesible

## 🔴 **Problema Identificado**
No se puede ingresar al servidor web del ESP32-CAM.

## 📋 **Diagnóstico Rápido**

### **Paso 1: Verificar Serial Monitor**
1. Abre Arduino IDE
2. Ve a Herramientas → Puerto Serial → [Selecciona el puerto del ESP32]
3. Abre el Serial Monitor (115200 baud)
4. Reinicia el ESP32
5. Observa los mensajes

### **Paso 2: Buscar Mensajes Clave**
Busca estos mensajes en el Serial Monitor:

#### ✅ **Mensajes de Éxito:**
```
✅ WiFi conectado exitosamente!
✅ Servidor iniciado correctamente
✅ Todos los handlers registrados correctamente
=== SERVIDOR LISTO ===
🌐 IP: 192.168.1.100
📡 Web: http://192.168.1.100
```

#### ❌ **Mensajes de Error:**
```
❌ ERROR al iniciar servidor
⚠️ ADVERTENCIA: WiFi no conectado
❌ No se pudo conectar al WiFi
```

## 🔧 **Soluciones por Problema**

### **Problema 1: WiFi No Conectado**

#### **Síntomas:**
- Mensaje: "⚠️ ADVERTENCIA: WiFi no conectado"
- No aparece IP en el Serial Monitor

#### **Soluciones:**
1. **Verificar config.h:**
   ```cpp
   #define WIFI_SSID "TU_SSID_REAL"
   #define WIFI_PASSWORD "TU_PASSWORD_REAL"
   ```

2. **Reiniciar router WiFi**

3. **Acercar ESP32 al router** (máximo 5 metros)

4. **Verificar que el router esté funcionando**

### **Problema 2: Puerto 80 Ocupado**

#### **Síntomas:**
- Error: "❌ ERROR al iniciar servidor"
- Mensaje sobre puerto alternativo

#### **Soluciones:**
1. **Usar puerto alternativo:**
   - Busca en Serial Monitor: "Puerto alternativo: 8080"
   - Accede a: `http://[IP]:8080`

2. **Reiniciar ESP32 completamente**

### **Problema 3: IP No Accesible**

#### **Síntomas:**
- Servidor inicia correctamente
- IP se muestra en Serial Monitor
- No se puede acceder desde navegador

#### **Soluciones:**
1. **Verificar red WiFi:**
   - Asegúrate de estar en la misma red WiFi
   - No uses hotspot del teléfono

2. **Probar IP directa:**
   - Copia la IP del Serial Monitor
   - Accede a: `http://192.168.1.100`

3. **Probar desde otro dispositivo:**
   - Teléfono, tablet, computadora

4. **Verificar firewall:**
   - Deshabilitar temporalmente firewall
   - Verificar configuración del router

## 🚀 **Soluciones Rápidas**

### **Solución 1: Reinicio Completo**
1. Desconecta alimentación del ESP32
2. Espera 10 segundos
3. Reconecta alimentación
4. Observa Serial Monitor

### **Solución 2: Verificar Configuración**
```cpp
// En config.h, verificar:
#define WIFI_SSID "TU_SSID_CORRECTO"
#define WIFI_PASSWORD "TU_PASSWORD_CORRECTO"
#define DEBUG_ENABLED true
```

### **Solución 3: Probar Endpoints**
Una vez que tengas la IP, prueba:
- `http://[IP]/` - Página principal
- `http://[IP]/status` - Estado del sistema
- `http://[IP]/sleep_detection` - Interfaz de detección
- `http://[IP]/stream_status` - Estado del stream

### **Solución 4: Usar Puerto Alternativo**
Si el puerto 80 falla:
- Busca en Serial Monitor: "Puerto alternativo: 8080"
- Accede a: `http://[IP]:8080`

## 📊 **Información de Debug**

### **Mensajes del Serial Monitor:**
```
✅ = Éxito
⚠️ = Advertencia (funciona con limitaciones)
❌ = Error (no funciona)
🔄 = Reintentando
📡 = Información de red
📶 = Información de señal
🌐 = Información de servidor
```

### **Estados WiFi:**
```
WL_CONNECTED = Conectado
WL_DISCONNECTED = Desconectado
WL_CONNECT_FAILED = Fallo de conexión
WL_NO_SSID_AVAIL = SSID no encontrado
WL_CONNECTION_LOST = Conexión perdida
```

## 🎯 **Pasos de Verificación**

### **1. Verificar WiFi:**
```
✅ WiFi conectado exitosamente!
📡 Direccion IP: 192.168.1.100
📶 Señal RSSI: -45 dBm (Excelente)
```

### **2. Verificar Servidor:**
```
✅ Servidor iniciado correctamente
✅ Todos los handlers registrados correctamente
=== SERVIDOR LISTO ===
🌐 IP: 192.168.1.100
📡 Web: http://192.168.1.100
```

### **3. Probar Acceso:**
- Abrir navegador
- Ir a: `http://192.168.1.100`
- Debería cargar la página de detección de sueño

## 📞 **Si Nada Funciona**

### **1. Compartir Información:**
- Mensajes completos del Serial Monitor
- Configuración WiFi (sin contraseña)
- Tipo de router

### **2. Probar Configuración Mínima:**
- Deshabilitar detección de sueño
- Usar configuración WiFi básica
- Probar solo servidor web

### **3. Verificar Hardware:**
- Alimentación estable (5V/2A mínimo)
- Conexiones correctas
- ESP32 funcionando correctamente

---

**Nota**: El sistema está diseñado para ser robusto. Si el servidor no inicia, revisa primero el Serial Monitor para identificar la causa específica. 