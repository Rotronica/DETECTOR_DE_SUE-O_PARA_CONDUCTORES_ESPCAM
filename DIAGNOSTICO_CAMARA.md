# 🔍 DIAGNÓSTICO DE PROBLEMAS DE CÁMARA ESP32-CAM

## 📋 Lista de Verificación

### 1. **Alimentación**
- [ ] **Fuente de alimentación**: 5V/2A mínimo
- [ ] **Cable USB**: Usar cable de datos (no solo carga)
- [ ] **Voltaje estable**: Verificar que no fluctúe

### 2. **Conexiones Físicas**
- [ ] **Cámara bien conectada**: Verificar que esté firmemente insertada
- [ ] **Pines limpios**: Sin óxido o suciedad
- [ ] **Conexión correcta**: Cámara orientada correctamente

### 3. **Configuración de Pines (AI-Thinker)**
```
PWDN: 32
RESET: -1
XCLK: 0
SIOD: 26
SIOC: 27
Y9: 35
Y8: 34
Y7: 39
Y6: 36
Y5: 21
Y4: 19
Y3: 18
Y2: 5
VSYNC: 25
HREF: 23
PCLK: 22
```

### 4. **Configuración Arduino IDE**
- [ ] **Board**: ESP32 Wrover Module
- [ ] **PSRAM**: Enabled
- [ ] **Upload Speed**: 115200
- [ ] **CPU Frequency**: 240MHz

## 🔧 Pasos de Diagnóstico

### Paso 1: Verificar Serial Monitor
1. Abrir Serial Monitor (115200 baud)
2. Subir el código
3. Buscar estos mensajes:
   ```
   === INICIANDO SISTEMA DE DETECCION DE SUENO ===
   Camera init successful!
   Sensor PID: 0x26 (OV2640)
   === PRUEBA DE CÁMARA ===
   ✓ Captura exitosa: 320x240, 12345 bytes
   ```

### Paso 2: Errores Comunes

#### Error: "Camera init failed with error 0x..."
- **Causa**: Problema de inicialización
- **Solución**: 
  1. Verificar alimentación (5V/2A)
  2. Reiniciar ESP32
  3. Verificar conexiones

#### Error: "Camera capture failed"
- **Causa**: No se puede capturar imagen
- **Solución**:
  1. Verificar que la cámara esté bien conectada
  2. Cambiar frame size a QVGA
  3. Reducir calidad JPEG

#### Error: "Sensor PID: 0x00"
- **Causa**: Sensor no detectado
- **Solución**:
  1. Verificar conexiones I2C (SIOD/SIOC)
  2. Cambiar voltaje de alimentación
  3. Reemplazar cámara

### Paso 3: Pruebas Específicas

#### Prueba 1: Captura Básica
```cpp
camera_fb_t * fb = esp_camera_fb_get();
if (fb) {
    Serial.printf("OK: %dx%d, %d bytes\n", fb->width, fb->height, fb->len);
    esp_camera_fb_return(fb);
} else {
    Serial.println("ERROR: Captura falló");
}
```

#### Prueba 2: Configuración Mínima
```cpp
config.frame_size = FRAMESIZE_QVGA;  // 320x240
config.jpeg_quality = 12;            // Calidad baja
config.fb_count = 1;                 // Un frame buffer
```

#### Prueba 3: Frecuencia XCLK
```cpp
config.xclk_freq_hz = 20000000;      // 20MHz (más estable)
// Alternativas: 10000000 (10MHz) o 16000000 (16MHz)
```

## 🌐 Pruebas Web

### 1. Acceso Básico
- URL: `http://[IP_ESP32]/`
- Debería mostrar la interfaz de detección de sueño

### 2. Captura de Imagen
- URL: `http://[IP_ESP32]/capture`
- Debería mostrar una imagen JPEG

### 3. Stream de Video
- URL: `http://[IP_ESP32]/stream`
- Debería mostrar video en tiempo real

## 🛠️ Soluciones por Problema

### Problema: Imagen negra
**Solución**:
1. Verificar que la cámara no esté tapada
2. Ajustar brillo: `s->set_brightness(s, 1);`
3. Verificar iluminación

### Problema: Imagen muy oscura
**Solución**:
1. Aumentar brillo: `s->set_brightness(s, 2);`
2. Ajustar exposición: `s->set_ae_level(s, 1);`
3. Mejorar iluminación

### Problema: Imagen muy brillante
**Solución**:
1. Reducir brillo: `s->set_brightness(s, -1);`
2. Ajustar contraste: `s->set_contrast(s, -1);`

### Problema: Imagen borrosa
**Solución**:
1. Verificar enfoque de la lente
2. Ajustar resolución
3. Verificar estabilidad física

### Problema: No se conecta al WiFi
**Solución**:
1. Verificar credenciales en `config.h`
2. Verificar que la red esté disponible
3. Cambiar canal WiFi si hay interferencias

## 📊 Códigos de Error Comunes

| Código | Descripción | Solución |
|--------|-------------|----------|
| 0x2001 | PWDN pin error | Verificar pin 32 |
| 0x2002 | RESET pin error | Verificar pin -1 |
| 0x2003 | XCLK pin error | Verificar pin 0 |
| 0x2004 | SIOD pin error | Verificar pin 26 |
| 0x2005 | SIOC pin error | Verificar pin 27 |

## 🔄 Reinicio Completo

Si nada funciona:
1. Desconectar alimentación
2. Esperar 10 segundos
3. Reconectar alimentación
4. Subir código nuevamente
5. Verificar Serial Monitor

## 📞 Contacto

Si los problemas persisten:
1. Verificar que el ESP32-CAM no esté dañado
2. Probar con otra cámara OV2640
3. Verificar que el módulo sea AI-Thinker original 