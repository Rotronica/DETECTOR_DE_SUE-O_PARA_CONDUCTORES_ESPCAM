# Sistema de Control de Acceso al Video Stream

## Descripción General

El sistema ahora incluye un mecanismo de control de acceso al video stream que permite que múltiples usuarios accedan al servidor web, pero solo uno puede ver el video stream a la vez. Cuando el stream está ocupado, los demás usuarios ven un mensaje informativo.

## Características Principales

### 🔒 Control de Acceso Exclusivo
- **Un solo usuario por stream**: Solo una persona puede ver el video stream simultáneamente
- **Acceso múltiple al servidor**: Todos los usuarios pueden acceder a la página web y otros servicios
- **Timeout automático**: El stream se libera automáticamente después de 5 minutos de inactividad

### 📊 Estado del Stream
- **Endpoint `/stream_status`**: Proporciona información en tiempo real sobre el estado del stream
- **Respuesta JSON**: Incluye estado, mensaje, tiempo transcurrido y timeout
- **Verificación automática**: La interfaz web verifica el estado cada 5 segundos

### 🎯 Interfaz de Usuario Mejorada
- **Overlay informativo**: Muestra cuando el stream está ocupado
- **Tiempo de espera**: Indica cuánto tiempo ha estado ocupado el stream
- **Verificación manual**: Botón para verificar manualmente el estado del stream
- **Reconexión automática**: Se conecta automáticamente cuando el stream está disponible

## Funcionamiento Técnico

### Variables de Control
```cpp
static bool stream_busy = false;           // Estado del stream
static unsigned long stream_start_time = 0; // Tiempo de inicio
static const unsigned long STREAM_TIMEOUT = 300000; // 5 minutos
```

### Endpoints del Servidor

#### `/stream_status` (GET)
**Respuesta cuando está ocupado:**
```json
{
  "status": "busy",
  "message": "El video stream está ocupado por otro usuario",
  "elapsed_time": 120,
  "timeout": 300
}
```

**Respuesta cuando está disponible:**
```json
{
  "status": "available",
  "message": "El video stream está disponible"
}
```

#### `/stream` (GET)
- **Si está disponible**: Inicia el stream de video
- **Si está ocupado**: Retorna JSON con mensaje de error

### Flujo de Control

1. **Usuario intenta acceder al stream**
   - Se verifica `/stream_status`
   - Si está disponible → se inicia el stream
   - Si está ocupado → se muestra mensaje

2. **Durante el stream**
   - Se marca `stream_busy = true`
   - Se registra `stream_start_time`
   - Se procesa el video normalmente

3. **Finalización del stream**
   - Se libera `stream_busy = false`
   - Se calcula la duración total

4. **Timeout automático**
   - Si `millis() - stream_start_time > STREAM_TIMEOUT`
   - Se libera automáticamente el stream

## Interfaz Web

### Elementos Visuales
- **Overlay naranja**: Indica que el stream está ocupado
- **Información de tiempo**: Muestra tiempo transcurrido y restante
- **Botón "Verificar Stream"**: Verificación manual del estado

### JavaScript Functions
- `checkStreamStatus()`: Verifica el estado del stream
- `showStreamBusyOverlay()`: Muestra el overlay de ocupado
- `updateStreamBusyOverlay()`: Actualiza la información del overlay
- `hideStreamBusyOverlay()`: Oculta el overlay

## Ventajas del Sistema

### ✅ Beneficios
- **Evita conflictos**: No hay problemas de recursos compartidos
- **Mejor rendimiento**: Un solo stream activo mejora la estabilidad
- **Experiencia clara**: Los usuarios saben cuándo pueden acceder
- **Timeout automático**: Previene bloqueos indefinidos
- **Verificación automática**: No requiere intervención manual

### 🔧 Configuración
- **Timeout configurable**: Se puede ajustar `STREAM_TIMEOUT`
- **Mensajes personalizables**: Los mensajes se pueden modificar
- **Intervalo de verificación**: Configurable en el JavaScript

## Casos de Uso

### Escenario 1: Usuario Único
1. Usuario accede a la página web
2. Hace clic en "Iniciar Stream"
3. El stream se inicia inmediatamente
4. Puede usar todas las funciones normalmente

### Escenario 2: Múltiples Usuarios
1. Usuario A inicia el stream
2. Usuario B intenta acceder
3. Ve mensaje: "El video stream está ocupado por otro usuario"
4. Sistema verifica automáticamente cada 5 segundos
5. Cuando Usuario A termina, Usuario B puede conectarse automáticamente

### Escenario 3: Timeout Automático
1. Usuario inicia el stream
2. Se desconecta sin cerrar la página
3. Después de 5 minutos, el stream se libera automáticamente
4. Otros usuarios pueden acceder

## Diagnóstico y Debug

### Mensajes del Serial Monitor
```
=== STREAM HANDLER INICIADO ===
Cliente conectado desde: Sesión activa
Stream marcado como ocupado. Tiempo: 1234567

=== STREAM OCUPADO - ACCESO DENEGADO ===
Cliente rechazado desde: Sin sesión

=== TIMEOUT DEL STREAM - LIBERANDO ===
=== STREAM LIBERADO - Duración: 300000 ms ===
```

### Verificación Manual
1. **Acceder a `/stream_status`** directamente en el navegador
2. **Usar el botón "Verificar Stream"** en la interfaz
3. **Revisar la consola del navegador** para mensajes de debug

## Solución de Problemas

### Problema: Stream no se libera
**Solución**: Verificar que no haya conexiones colgadas o reiniciar el ESP32

### Problema: Mensaje de "ocupado" persistente
**Solución**: Usar el botón "Verificar Stream" o esperar el timeout automático

### Problema: Error de conexión
**Solución**: Verificar la conexión WiFi y el estado del servidor

## Configuración Avanzada

### Modificar Timeout
```cpp
// En app_httpd.cpp
static const unsigned long STREAM_TIMEOUT = 600000; // 10 minutos
```

### Modificar Intervalo de Verificación
```javascript
// En sleep_detection_index.cpp
setTimeout(() => {
    checkStreamStatus();
}, 3000); // Verificar cada 3 segundos
```

### Personalizar Mensajes
```cpp
// En stream_status_handler()
snprintf(response, sizeof(response), 
        "{\"status\":\"busy\",\"message\":\"Tu mensaje personalizado\",\"elapsed_time\":%lu,\"timeout\":%lu}",
        elapsed_time, STREAM_TIMEOUT / 1000);
```

---

**Nota**: Este sistema garantiza una experiencia de usuario fluida y evita problemas de recursos compartidos en el ESP32-CAM. 