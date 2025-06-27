# DIAGNÓSTICO DE PROBLEMAS DEL SERVIDOR

## Problema: No se puede acceder al servidor web

### Síntomas:
- No se puede cargar la IP del ESP32
- Error de conexión al intentar acceder al servidor
- El ESP32 no responde a peticiones HTTP

### Soluciones Implementadas:

#### 1. Servidor Unificado con Fallback
- **Primer intento**: Servidor unificado en puerto 80
- **Fallback**: Si falla, usa servidores separados (puerto 80 + 81)

#### 2. Configuración Mejorada
- Aumentado `max_open_sockets` a 10 para el stream
- Configuración de `lru_purge_enable = true`
- Mejor manejo de errores y logging

### Pasos de Diagnóstico:

#### Paso 1: Verificar Serial Monitor
```
1. Abrir Arduino IDE
2. Ir a Herramientas > Monitor Serie
3. Configurar velocidad a 115200 baudios
4. Reiniciar el ESP32
5. Buscar estos mensajes:
```

**Mensajes esperados:**
```
=== INICIANDO SERVIDOR UNIFICADO ===
Configurando servidor unificado en puerto: 80
Max open sockets: 10
Servidor HTTP iniciado correctamente
Handler index: OK
Handler control: OK
Handler status: OK
Handler capture: OK
Handler stream: OK
Handler sleep_detection: OK
=== SERVIDOR UNIFICADO INICIADO EXITOSAMENTE ===
IP del ESP32: 192.168.x.x
Página principal: http://192.168.x.x
Stream: http://192.168.x.x/stream
Status: http://192.168.x.x/status
================================================
```

**Si hay errores:**
```
ERROR al iniciar servidor unificado: [código de error]
Intentando con servidores separados...
=== INICIANDO SERVIDORES SEPARADOS ===
```

#### Paso 2: Verificar Conexión WiFi
```
1. En el Serial Monitor, buscar:
   - "WiFi conectado"
   - "IP del ESP32: [IP]"
2. Verificar que la IP sea válida (no 0.0.0.0)
3. Confirmar que estás en la misma red WiFi
```

#### Paso 3: Probar Acceso
```
1. Abrir navegador
2. Intentar acceder a: http://[IP_DEL_ESP32]
3. Si no funciona, probar: http://[IP_DEL_ESP32]/status
4. Si hay servidores separados, probar: http://[IP_DEL_ESP32]:81/stream
```

#### Paso 4: Diagnóstico de Red
```
1. Abrir CMD/PowerShell
2. Ejecutar: ping [IP_DEL_ESP32]
3. Si no responde, problema de red
4. Si responde, problema del servidor
```

### Soluciones por Tipo de Error:

#### Error: "ERR_CONNECTION_REFUSED"
**Causa:** Servidor no iniciado o puerto bloqueado
**Solución:**
1. Verificar mensajes del Serial Monitor
2. Reiniciar el ESP32
3. Verificar que no haya otro dispositivo usando el puerto 80

#### Error: "ERR_NAME_NOT_RESOLVED"
**Causa:** Problema de DNS o IP incorrecta
**Solución:**
1. Usar IP directa en lugar de nombre
2. Verificar IP en Serial Monitor
3. Confirmar conexión WiFi

#### Error: "ERR_TIMED_OUT"
**Causa:** Servidor lento o sobrecargado
**Solución:**
1. Esperar más tiempo
2. Reiniciar el ESP32
3. Verificar memoria disponible

### Configuración de Red:

#### Firewall
```
1. Verificar que el firewall no bloquee el puerto 80
2. Agregar excepción para el ESP32 si es necesario
3. Desactivar temporalmente el firewall para pruebas
```

#### Router
```
1. Verificar que el ESP32 tenga IP fija o DHCP estable
2. Confirmar que no haya restricciones de puertos
3. Verificar que ambos dispositivos estén en la misma red
```

### Comandos de Prueba:

#### Desde CMD/PowerShell:
```bash
# Ping al ESP32
ping [IP_DEL_ESP32]

# Verificar puerto 80
telnet [IP_DEL_ESP32] 80

# Verificar puerto 81 (si hay servidores separados)
telnet [IP_DEL_ESP32] 81

# Usar curl para probar endpoints
curl http://[IP_DEL_ESP32]/status
curl http://[IP_DEL_ESP32]/stream
```

#### Desde Navegador:
```
- http://[IP_DEL_ESP32] (página principal)
- http://[IP_DEL_ESP32]/status (estado del sistema)
- http://[IP_DEL_ESP32]/stream (stream de cámara)
- http://[IP_DEL_ESP32]:81/stream (stream en puerto separado)
```

### Logs de Debug:

#### Habilitar Debug Detallado:
```cpp
// En config.h, asegurar que esté habilitado:
#define DEBUG_SERIAL true
#define DEBUG_WEB true
```

#### Verificar Logs:
```
1. Serial Monitor: Logs del servidor
2. Navegador F12: Logs de red
3. Consola del navegador: Errores JavaScript
```

### Reinicio Completo:
```
1. Desconectar alimentación del ESP32
2. Esperar 10 segundos
3. Reconectar alimentación
4. Verificar Serial Monitor
5. Probar acceso web
```

### Contacto para Soporte:
Si el problema persiste después de seguir estos pasos:
1. Guardar logs completos del Serial Monitor
2. Anotar mensajes de error exactos
3. Proporcionar información de red (IP, router, etc.) 