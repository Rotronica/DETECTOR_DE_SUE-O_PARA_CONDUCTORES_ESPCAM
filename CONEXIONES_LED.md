# CONEXIONES DEL LED DE ALERTA

## Descripción
Este documento explica cómo conectar el LED de alerta al ESP32-CAM para el sistema de detección de sueño.

## Componentes Necesarios
- 1 LED (cualquier color, preferiblemente rojo para alertas)
- 1 Resistencia de 220Ω (para limitar la corriente)
- Cables de conexión

## Conexiones

### ESP32-CAM AI-Thinker
```
LED de Alerta:
- Anodo (+) del LED → Resistencia 220Ω → GPIO4 (Pin 4)
- Catodo (-) del LED → GND (Tierra)
```

### Diagrama de Conexión
```
ESP32-CAM AI-Thinker:
┌─────────────────┐
│                 │
│  GPIO4 ──[220Ω]──[LED+]──[LED-]──GND
│                 │
└─────────────────┘
```

## Configuración en el Código

### Pin Configurado
- **Pin del LED**: GPIO4 (configurable en `config.h`)
- **Tipo de Control**: Digital (HIGH/LOW)
- **Estado inicial**: LOW (apagado)

### Archivos Modificados
1. **config.h**: Configuración del pin
2. **CameraWebRo.ino**: Funciones de control del LED
3. **app_httpd.cpp**: Integración con la detección de sueño

## Funcionamiento

### Estados del LED
- **LOW (0)**: Sistema normal, ojos abiertos
- **HIGH (1)**: Alarma activa, ojos cerrados detectados

### Activación Automática
El LED se enciende automáticamente cuando:
1. Se detectan ojos cerrados por más de 2 segundos
2. Se activa la alarma de prueba desde la interfaz web
3. Se reproduce la secuencia de alarma del buzzer

### Desactivación Automática
El LED se apaga automáticamente cuando:
1. Se detectan ojos abiertos nuevamente
2. Termina la secuencia de alarma
3. Se detiene manualmente la alarma

## Personalización

### Cambiar el Pin del LED
Para usar un pin diferente, modifica en `config.h`:
```cpp
#define ALERT_LED_PIN 4  // Cambiar por el pin deseado
```

### Cambiar la Duración de la Alarma
Para ajustar la duración, modifica en `config.h`:
```cpp
#define ALARM_TONE_DURATION 200   // Duración en milisegundos
#define ALARM_REPEAT_COUNT 3      // Número de repeticiones
```

## Pines Disponibles en ESP32-CAM AI-Thinker

### Pines Libres (Recomendados para LED)
- **GPIO4**: Pin configurado por defecto
- **GPIO12**: Pin libre (puede requerir pull-down en boot)
- **GPIO13**: Pin libre
- **GPIO14**: Pin libre
- **GPIO15**: Pin libre

### Pines Ocupados (NO usar)
- **GPIO0**: Flash LED (ya usado por la cámara)
- **GPIO2**: Buzzer (ya configurado)
- **GPIO16**: UART2 RX
- **GPIO1**: UART0 TX
- **GPIO3**: UART0 RX

## Solución de Problemas

### LED No Se Enciende
1. Verificar conexiones (polaridad correcta)
2. Verificar resistencia de 220Ω
3. Verificar que el pin GPIO4 esté libre
4. Revisar mensajes de debug en el monitor serial

### LED Muy Débil
1. Reducir el valor de la resistencia (150Ω o 100Ω)
2. Verificar la alimentación del ESP32
3. Verificar que el pin esté configurado como OUTPUT

### LED Muy Brillante
1. Aumentar el valor de la resistencia (330Ω o 470Ω)
2. Verificar que no haya cortocircuito

## Notas Importantes

1. **Polaridad**: Asegúrate de conectar el LED con la polaridad correcta
2. **Resistencia**: Siempre usa una resistencia para limitar la corriente
3. **Alimentación**: El ESP32-CAM puede alimentar LEDs de hasta 12mA por pin
4. **Compatibilidad**: Esta configuración es específica para ESP32-CAM AI-Thinker
5. **Control Digital**: El LED usa control digital simple (HIGH/LOW) sin PWM

## Prueba del Sistema

1. Compila y sube el código al ESP32
2. Abre la interfaz web en `http://[IP_DEL_ESP32]`
3. Activa la "Detección de Sueño"
4. Presiona "🔊 Probar Alarma" para verificar el LED
5. El LED debería encenderse durante 3 segundos

## Integración con el Sistema

El LED de alerta está completamente integrado con:
- ✅ Detección automática de ojos cerrados
- ✅ Alarma sonora del buzzer (también digital)
- ✅ Interfaz web de control
- ✅ Prueba manual de alarma
- ✅ Estado del sistema en tiempo real

## Diferencias con Versión Anterior

### Antes (PWM)
- Control PWM con frecuencia y ciclo de trabajo
- Configuración compleja con canales LEDC
- Brillo ajustable

### Ahora (Digital)
- Control digital simple (HIGH/LOW)
- Configuración simple con pinMode y digitalWrite
- Encendido/apagado completo
- Más fácil de entender y depurar 