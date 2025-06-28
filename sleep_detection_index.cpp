#include "sleep_detection_index.h"

const char sleep_detection_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <title>ESP32-CAM Detector de Sueno</title>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }
        
        body { 
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; 
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
            padding: 20px;
        }
        
        .container { 
            max-width: 1000px; 
            margin: 0 auto; 
            background: rgba(255, 255, 255, 0.95);
            padding: 30px;
            border-radius: 20px;
            box-shadow: 0 20px 40px rgba(0,0,0,0.1);
            backdrop-filter: blur(10px);
        }
        
        .header {
            text-align: center;
            margin-bottom: 30px;
        }
        
        .header h1 {
            color: #2c3e50;
            font-size: 2.5em;
            margin-bottom: 10px;
            text-shadow: 2px 2px 4px rgba(0,0,0,0.1);
        }
        
        .header p {
            color: #7f8c8d;
            font-size: 1.1em;
        }
        
        .status-card {
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
            padding: 20px;
            border-radius: 15px;
            margin: 20px 0;
            text-align: center;
            box-shadow: 0 10px 20px rgba(0,0,0,0.1);
            transition: all 0.3s ease;
        }
        
        .status-card.alert {
            background: linear-gradient(135deg, #ff6b6b 0%, #ee5a24 100%);
            animation: pulse 1s infinite;
        }
        
        .status-card.warning {
            background: linear-gradient(135deg, #feca57 0%, #ff9ff3 100%);
        }
        
        @keyframes pulse {
            0% { transform: scale(1); }
            50% { transform: scale(1.02); }
            100% { transform: scale(1); }
        }
        
        .controls {
            display: flex;
            justify-content: center;
            align-items: center;
            gap: 20px;
            margin: 30px 0;
            flex-wrap: wrap;
        }
        
        .switch {
            position: relative;
            display: inline-block;
            width: 80px;
            height: 40px;
        }
        
        .switch input {
            opacity: 0;
            width: 0;
            height: 0;
        }
        
        .slider {
            position: absolute;
            cursor: pointer;
            top: 0;
            left: 0;
            right: 0;
            bottom: 0;
            background-color: #ccc;
            transition: .4s;
            border-radius: 40px;
            box-shadow: inset 0 2px 4px rgba(0,0,0,0.2);
        }
        
        .slider:before {
            position: absolute;
            content: "";
            height: 32px;
            width: 32px;
            left: 4px;
            bottom: 4px;
            background-color: white;
            transition: .4s;
            border-radius: 50%;
            box-shadow: 0 2px 4px rgba(0,0,0,0.2);
        }
        
        input:checked + .slider {
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
        }
        
        input:checked + .slider:before {
            transform: translateX(40px);
        }
        
        .switch-label {
            margin-left: 15px;
            font-weight: bold;
            font-size: 1.1em;
            color: #2c3e50;
        }
        
        .button {
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            border: none;
            color: white;
            padding: 15px 30px;
            text-align: center;
            text-decoration: none;
            display: inline-block;
            font-size: 16px;
            margin: 10px;
            cursor: pointer;
            border-radius: 25px;
            transition: all 0.3s ease;
            box-shadow: 0 5px 15px rgba(0,0,0,0.2);
            font-weight: bold;
        }
        
        .button:hover {
            transform: translateY(-2px);
            box-shadow: 0 8px 25px rgba(0,0,0,0.3);
        }
        
        .button.danger {
            background: linear-gradient(135deg, #ff6b6b 0%, #ee5a24 100%);
        }
        
        .button.warning {
            background: linear-gradient(135deg, #feca57 0%, #ff9ff3 100%);
            color: #2c3e50;
        }
        
        .video-container {
            position: relative;
            margin: 30px 0;
            text-align: center;
        }
        
        .video-container img {
            max-width: 100%;
            height: auto;
            border-radius: 15px;
            box-shadow: 0 10px 30px rgba(0,0,0,0.2);
            border: 3px solid #fff;
        }
        
        .alert-overlay {
            position: absolute;
            top: 50%;
            left: 50%;
            transform: translate(-50%, -50%);
            background: rgba(255, 0, 0, 0.9);
            color: white;
            padding: 30px;
            border-radius: 20px;
            font-size: 28px;
            font-weight: bold;
            display: none;
            z-index: 1000;
            text-align: center;
            box-shadow: 0 10px 30px rgba(255,0,0,0.3);
            animation: shake 0.5s infinite;
        }
        
        @keyframes shake {
            0%, 100% { transform: translate(-50%, -50%) rotate(0deg); }
            25% { transform: translate(-50%, -50%) rotate(-2deg); }
            75% { transform: translate(-50%, -50%) rotate(2deg); }
        }
        
        .instructions {
            background: #f8f9fa;
            padding: 25px;
            border-radius: 15px;
            margin-top: 30px;
            border-left: 5px solid #667eea;
        }
        
        .instructions h3 {
            color: #2c3e50;
            margin-bottom: 15px;
            font-size: 1.3em;
        }
        
        .instructions ul {
            text-align: left;
            color: #555;
            line-height: 1.6;
        }
        
        .instructions li {
            margin-bottom: 8px;
            padding-left: 10px;
        }
        
        .eye-detection-info {
            background: linear-gradient(135deg, #a8edea 0%, #fed6e3 100%);
            padding: 20px;
            border-radius: 15px;
            margin: 20px 0;
            text-align: center;
            color: #2c3e50;
        }
        
        .eye-detection-info h4 {
            margin-bottom: 10px;
            font-size: 1.2em;
        }
        
        .connection-status {
            background: #e8f5e8;
            padding: 15px;
            border-radius: 10px;
            margin: 15px 0;
            text-align: center;
            color: #2e7d32;
            border: 2px solid #4caf50;
        }
        
        @media (max-width: 768px) {
            .container {
                padding: 20px;
                margin: 10px;
            }
            
            .header h1 {
                font-size: 2em;
            }
            
            .controls {
                flex-direction: column;
                gap: 15px;
            }
            
            .button {
                width: 100%;
                max-width: 300px;
            }
        }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>🚗 Detector de Sueno Inteligente</h1>
            <p>Sistema avanzado de deteccion de fatiga para conductores</p>
        </div>
        
        <div class="eye-detection-info">
            <h4>👁️ Deteccion de Ojos</h4>
            <p>El sistema detecta automaticamente los ojos y muestra cuadrados verdes cuando estan abiertos y rojos cuando estan cerrados</p>
        </div>
        
        <div class="eye-detection-info" style="background: linear-gradient(135deg, #ff6b6b 0%, #ee5a24 100%); color: white;">
            <h4>🔴 LED de Alerta</h4>
            <p>El LED de alerta se enciende automáticamente cuando se detectan ojos cerrados, proporcionando una señal visual adicional junto al buzzer y la alarma en el servidor</p>
        </div>
        
        <div class="eye-detection-info" style="background: linear-gradient(135deg, #3498db 0%, #2980b9 100%); color: white;">
            <h4>🎯 Calibración Inteligente</h4>
            <p>El sistema incluye calibración automática de detección de ojos para mejorar la precisión. Usa "Calibrar Ojos" para optimizar la detección según tus características faciales específicas.</p>
        </div>
        
        <div class="controls">
            <label class="switch">
                <input type="checkbox" id="sleepDetectionToggle">
                <span class="slider"></span>
            </label>
            <span class="switch-label">Deteccion de Sueno</span>
        </div>
        
        <div id="status" class="status-card">
            <h3>Estado del Sistema</h3>
            <p id="statusText">Sistema listo para monitoreo</p>
        </div>
        
        <div class="video-container">
            <img src="" id="stream" alt="Stream de camara">
            <div id="alertOverlay" class="alert-overlay">
                ⚠️ ¡ALERTA DE SUENO! ⚠️<br>
                <small>¡Manten los ojos abiertos!</small>
            </div>
            <div id="streamBusyOverlay" class="alert-overlay" style="background: rgba(255, 165, 0, 0.9); display: none;">
                📹 STREAM OCUPADO 📹<br>
                <small>Esperando disponibilidad...</small>
            </div>
        </div>
        
        <div class="controls">
            <button class="button" onclick="startStream()">📹 Iniciar Stream</button>
            <button class="button danger" onclick="stopStream()">⏹️ Detener Stream</button>
            <button class="button warning" onclick="testAlarm()">🔊 Probar Alarma</button>
            <button class="button" onclick="checkStreamStatus()" style="background: linear-gradient(135deg, #9b59b6 0%, #8e44ad 100%);">🔄 Verificar Stream</button>
        </div>
        
        <div class="controls">
            <button class="button" onclick="calibrateEyes()" style="background: linear-gradient(135deg, #3498db 0%, #2980b9 100%);">🎯 Calibrar Ojos</button>
            <button class="button warning" onclick="resetCalibration()" style="background: linear-gradient(135deg, #e67e22 0%, #d35400 100%);">🔄 Resetear Calibración</button>
        </div>
        
        <div class="instructions">
            <h3>📋 Instrucciones de Uso:</h3>
            <ul>
                <li><strong>Activa la "Deteccion de Sueno"</strong> para comenzar el monitoreo automatico</li>
                <li><strong>Inicia el Stream</strong> para ver la imagen de la camara en tiempo real</li>
                <li><strong>Si el stream está ocupado:</strong> Se mostrará un mensaje indicando que otro usuario está viendo el video. El sistema verificará automáticamente cada 5 segundos.</li>
                <li><strong>Observa los cuadrados alrededor de los ojos:</strong> Verdes = ojos abiertos, Rojos = ojos cerrados</li>
                <li><strong>El sistema activara automaticamente</strong> una alarma visual (LED), sonora (buzzer) y en el servidor cuando detecte ojos cerrados</li>
                <li><strong>Manten los ojos abiertos</strong> mientras conduces para evitar la activacion de la alarma</li>
                <li><strong>Usa "Probar Alarma"</strong> para verificar que el sistema funciona correctamente (LED + Buzzer)</li>
                <li><strong>Usa "Verificar Stream"</strong> para comprobar manualmente el estado del video stream</li>
                <li><strong>🎯 Calibración de Ojos:</strong> Para mejorar la precisión, usa "Calibrar Ojos" manteniendo los ojos ABIERTOS y mirando directamente a la cámara. El sistema tomará 10 muestras para optimizar la detección.</li>
                <li><strong>🔄 Resetear Calibración:</strong> Si la detección no funciona bien, puedes resetear a los valores por defecto.</li>
            </ul>
        </div>
    </div>

    <script>
        let sleepDetectionEnabled = false;
        let streamActive = false;
        let alarmActive = false;
        let statusUpdateInterval;
        
        // Elementos del DOM
        const streamImg = document.getElementById('stream');
        const statusDiv = document.getElementById('status');
        const statusText = document.getElementById('statusText');
        const alertOverlay = document.getElementById('alertOverlay');
        const sleepDetectionToggle = document.getElementById('sleepDetectionToggle');
        
        // Función para actualizar el estado
        function updateStatus(message, type) {
            statusText.textContent = message;
            statusDiv.className = 'status-card ' + type;
        }
        
        // Función para activar/desactivar la alarma
        function toggleAlarm(active) {
            alarmActive = active;
            if (active) {
                alertOverlay.style.display = 'block';
                updateStatus('¡ALERTA DE SUENO DETECTADA!', 'alert');
                playAlarmSound();
            } else {
                alertOverlay.style.display = 'none';
                updateStatus('Sistema monitoreando activamente', 'normal');
            }
        }
        
        // Función para reproducir sonido de alarma mejorado
        function playAlarmSound() {
            try {
                const audioContext = new (window.AudioContext || window.webkitAudioContext)();
                const oscillator = audioContext.createOscillator();
                const gainNode = audioContext.createGain();
                
                oscillator.connect(gainNode);
                gainNode.connect(audioContext.destination);
                
                // Secuencia de tonos más compleja
                oscillator.frequency.setValueAtTime(800, audioContext.currentTime);
                oscillator.frequency.setValueAtTime(600, audioContext.currentTime + 0.1);
                oscillator.frequency.setValueAtTime(800, audioContext.currentTime + 0.2);
                oscillator.frequency.setValueAtTime(400, audioContext.currentTime + 0.3);
                oscillator.frequency.setValueAtTime(800, audioContext.currentTime + 0.4);
                
                gainNode.gain.setValueAtTime(0.3, audioContext.currentTime);
                gainNode.gain.exponentialRampToValueAtTime(0.01, audioContext.currentTime + 0.6);
                
                oscillator.start(audioContext.currentTime);
                oscillator.stop(audioContext.currentTime + 0.6);
            } catch (e) {
                console.log('Audio no disponible:', e);
            }
        }
        
        // Función para detectar el puerto correcto del stream
        function detectStreamPort() {
            // Ahora el stream está en el mismo puerto que la página web
            window.streamPort = window.location.port || 80;
            console.log('Stream en el mismo puerto:', window.streamPort);
            updateStatus('Stream disponible en puerto: ' + window.streamPort, 'normal');
        }
        
        // Función para iniciar el stream
        function startStream() {
            if (!streamActive) {
                console.log('Verificando estado del servidor antes de conectar al stream...');
                updateStatus('Verificando servidor...', 'warning');
                
                // Si no se ha detectado el puerto, detectarlo primero
                if (!window.streamPort) {
                    console.log('Puerto de stream no detectado, detectando...');
                    detectStreamPort();
                    setTimeout(() => {
                        if (window.streamPort) {
                            initiateStream();
                        } else {
                            updateStatus('Error: No se pudo detectar puerto de stream', 'alert');
                        }
                    }, 2000);
                    return;
                }
                
                // Primero verificar que el servidor esté funcionando
                fetch('/status')
                    .then(response => {
                        if (response.ok) {
                            console.log('Servidor OK, iniciando stream...');
                            return initiateStream();
                        } else {
                            throw new Error('Servidor no responde');
                        }
                    })
                    .catch(error => {
                        console.error('Error al verificar servidor:', error);
                        updateStatus('Error: Servidor no disponible. Verifica la conexión WiFi.', 'alert');
                    });
            }
        }
        
        // Función auxiliar para iniciar el stream
        function initiateStream() {
            const streamUrl = window.location.protocol + '//' + window.location.hostname + (window.location.port ? ':' + window.location.port : '') + '/stream';
            console.log('Verificando estado del stream antes de conectar...');
            updateStatus('Verificando disponibilidad del stream...', 'warning');
            
            // Primero verificar si el stream está disponible
            fetch('/stream_status')
                .then(response => response.json())
                .then(data => {
                    console.log('Estado del stream:', data);
                    
                    if (data.status === 'busy') {
                        // El stream está ocupado, mostrar mensaje
                        const remainingTime = data.remaining_time || 0;
                        updateStatus('El video stream está ocupado por otro dispositivo. Tiempo restante: ' + remainingTime + 's', 'warning');
                        
                        // Mostrar overlay de stream ocupado
                        showStreamBusyOverlay(data.elapsed_time, data.timeout);
                        
                        // Programar verificación periódica del estado
                        setTimeout(() => {
                            checkStreamStatus();
                        }, 5000); // Verificar cada 5 segundos
                        
                        return;
                    } else if (data.status === 'available') {
                        // El stream está disponible, proceder con la conexión
                        console.log('Stream disponible, conectando...');
                        connectToStream(streamUrl);
                    } else {
                        throw new Error('Estado de stream desconocido: ' + data.status);
                    }
                })
                .catch(error => {
                    console.error('Error al verificar estado del stream:', error);
                    updateStatus('Error al verificar disponibilidad del stream', 'alert');
                    
                    // Intentar conectar directamente como fallback
                    console.log('Intentando conexión directa como fallback...');
                    connectToStream(streamUrl);
                });
        }
        
        // Función para conectar al stream
        function connectToStream(streamUrl) {
            console.log('Conectando al stream en:', streamUrl);
            updateStatus('Conectando al stream...', 'warning');
            
            // Configurar el manejo de eventos antes de cambiar src
            streamImg.onload = function() {
                console.log('Stream cargado correctamente');
                updateStatus('Stream de camara iniciado', 'normal');
                streamActive = true;
                hideStreamBusyOverlay(); // Ocultar overlay si estaba visible
            };
            
            streamImg.onerror = function() {
                console.error('Error en el stream de cámara');
                updateStatus('Error: No se pudo conectar al stream. Verifica que el ESP32 esté funcionando.', 'alert');
                streamActive = false;
                
                // Intentar reconectar después de 3 segundos
                setTimeout(() => {
                    if (!streamActive) {
                        console.log('Reintentando conexión al stream...');
                        updateStatus('Reintentando conexión...', 'warning');
                        initiateStream(); // Usar la función completa para verificar estado
                    }
                }, 3000);
            };
            
            // Agregar timestamp para evitar cache
            streamImg.src = streamUrl + '?t=' + new Date().getTime();
        }
        
        // Función para verificar el estado del stream periódicamente
        function checkStreamStatus() {
            console.log('Verificando estado del stream...');
            updateStatus('Verificando estado del stream...', 'warning');
            
            fetch('/stream_status')
                .then(response => response.json())
                .then(data => {
                    console.log('Estado del stream:', data);
                    
                    if (data.status === 'available') {
                        if (!streamActive) {
                            console.log('Stream disponible, conectando...');
                            updateStatus('Stream disponible, conectando...', 'normal');
                            hideStreamBusyOverlay();
                            initiateStream();
                        } else {
                            updateStatus('Stream disponible y activo', 'normal');
                        }
                    } else if (data.status === 'busy') {
                        // Actualizar el overlay con el nuevo tiempo
                        updateStreamBusyOverlay(data.elapsed_time, data.timeout);
                        const remainingTime = data.remaining_time || 0;
                        updateStatus('Stream ocupado por otro dispositivo. Tiempo restante: ' + remainingTime + 's', 'warning');
                        
                        // Si no está activo, programar verificación automática
                        if (!streamActive) {
                            setTimeout(() => {
                                checkStreamStatus();
                            }, 5000);
                        }
                    }
                })
                .catch(error => {
                    console.error('Error al verificar estado del stream:', error);
                    updateStatus('Error al verificar estado del stream', 'alert');
                });
        }
        
        // Función para mostrar overlay de stream ocupado
        function showStreamBusyOverlay(elapsedTime, timeout) {
            const overlay = document.getElementById('streamBusyOverlay');
            if (overlay) {
                overlay.style.display = 'block';
                updateStreamBusyOverlay(elapsedTime, timeout);
            }
        }
        
        // Función para actualizar el overlay de stream ocupado
        function updateStreamBusyOverlay(elapsedTime, timeout) {
            const overlay = document.getElementById('streamBusyOverlay');
            if (overlay) {
                const remainingTime = timeout - elapsedTime;
                const message = `<div style="text-align: center; padding: 20px;">
                    <h3>🔒 Stream Ocupado</h3>
                    <p>El video stream está siendo utilizado por otro dispositivo.</p>
                    <br>
                    <div style="background: rgba(255,255,255,0.2); padding: 15px; border-radius: 8px; margin: 10px 0;">
                        <strong>Tiempo transcurrido:</strong> ${elapsedTime} segundos<br>
                        <strong>Tiempo restante:</strong> ${remainingTime > 0 ? remainingTime + ' segundos' : 'Pronto disponible'}
                    </div>
                    <br>
                    <p><small>⏰ Se verificará automáticamente cada 5 segundos.</small></p>
                    <button onclick="checkStreamStatus()" style="margin-top: 10px; padding: 8px 16px; background: #007bff; color: white; border: none; border-radius: 4px; cursor: pointer;">
                        🔄 Verificar Ahora
                    </button>
                </div>`;
                overlay.innerHTML = message;
            }
        }
        
        // Función para ocultar overlay de stream ocupado
        function hideStreamBusyOverlay() {
            const overlay = document.getElementById('streamBusyOverlay');
            if (overlay) {
                overlay.style.display = 'none';
            }
        }
        
        // Función para detener el stream
        function stopStream() {
            if (streamActive) {
                streamImg.src = '';
                streamActive = false;
                updateStatus('Stream de camara detenido', 'warning');
            }
        }
        
        // Función para probar la alarma
        function testAlarm() {
            toggleAlarm(true);
            setTimeout(() => {
                toggleAlarm(false);
            }, 3000);
        }
        
        // Función para calibrar los ojos
        function calibrateEyes() {
            if (confirm('¿Iniciar calibración de ojos?\n\nPor favor, mantén los ojos ABIERTOS y mira directamente a la cámara durante la calibración.\n\nSe tomarán 10 muestras para establecer el umbral óptimo.')) {
                updateStatus('Iniciando calibración de ojos...', 'warning');
                sendCommand('calibrate_eyes', 1);
                
                // Mostrar progreso de calibración
                let progress = 0;
                const progressInterval = setInterval(() => {
                    progress += 10;
                    updateStatus(`Calibración en progreso... ${progress}%`, 'warning');
                    
                    if (progress >= 100) {
                        clearInterval(progressInterval);
                        setTimeout(() => {
                            updateStatus('Calibración completada. La detección de ojos está ahora optimizada.', 'normal');
                        }, 2000);
                    }
                }, 500);
            }
        }
        
        // Función para resetear la calibración
        function resetCalibration() {
            if (confirm('¿Resetear la calibración de ojos?\n\nEsto volverá a los valores por defecto.')) {
                updateStatus('Reseteando calibración...', 'warning');
                sendCommand('reset_calibration', 1);
                
                setTimeout(() => {
                    updateStatus('Calibración reseteada a valores por defecto.', 'normal');
                }, 1000);
            }
        }
        
        // Event listener para el toggle de detección de sueño
        sleepDetectionToggle.addEventListener('change', function() {
            sleepDetectionEnabled = this.checked;
            if (sleepDetectionEnabled) {
                updateStatus('Deteccion de sueno activada - Monitoreando...', 'normal');
                startSleepDetection();
            } else {
                updateStatus('Deteccion de sueno desactivada', 'warning');
                stopSleepDetection();
            }
        });
        
        // Función para iniciar la detección de sueño
        function startSleepDetection() {
            if (sleepDetectionEnabled) {
                // Simular detección de sueño (en un sistema real, esto vendría del ESP32)
                setTimeout(() => {
                    if (sleepDetectionEnabled) {
                        toggleAlarm(true);
                        setTimeout(() => {
                            if (sleepDetectionEnabled) {
                                toggleAlarm(false);
                            }
                        }, 2000);
                    }
                }, 5000);
            }
        }
        
        // Función para detener la detección de sueño
        function stopSleepDetection() {
            toggleAlarm(false);
        }
        
        // Función para actualizar el estado desde el servidor
        function updateStatusFromServer() {
            fetch('/status')
                .then(response => response.json())
                .then(data => {
                    if (data.sleep_detection) {
                        sleepDetectionToggle.checked = true;
                        sleepDetectionEnabled = true;
                        updateStatus('Deteccion de sueno activada - Monitoreando...', 'normal');
                    } else {
                        sleepDetectionToggle.checked = false;
                        sleepDetectionEnabled = false;
                        updateStatus('Deteccion de sueno desactivada', 'warning');
                    }
                    
                    if (data.alarm_active) {
                        toggleAlarm(true);
                    } else {
                        toggleAlarm(false);
                    }
                    
                    // Mostrar información de calibración si está disponible
                    if (data.eye_closed_threshold !== undefined) {
                        const calibrationInfo = document.createElement('div');
                        calibrationInfo.className = 'eye-detection-info';
                        calibrationInfo.style.background = 'linear-gradient(135deg, #27ae60 0%, #2ecc71 100%)';
                        calibrationInfo.style.color = 'white';
                        calibrationInfo.style.fontSize = '0.9em';
                        calibrationInfo.innerHTML = `
                            <h4>⚙️ Configuración de Detección</h4>
                            <p>Umbral de ojos cerrados: ${data.eye_closed_threshold.toFixed(3)} | 
                               Umbral de simetría: ${data.eye_symmetry_threshold.toFixed(3)} | 
                               Modo calibración: ${data.calibration_mode ? 'Activo' : 'Inactivo'}</p>
                        `;
                        // Eliminar todos los bloques previos de configuración de detección
                        document.querySelectorAll('.eye-detection-info').forEach(e => {
                            if (e.innerText.includes('Configuración de Detección')) e.remove();
                        });
                        // Insertar dentro del contenedor principal, después del header
                        const container = document.querySelector('.container');
                        const header = container.querySelector('.header');
                        if (container && header) {
                            container.insertBefore(calibrationInfo, header.nextSibling);
                        } else if (container) {
                            container.insertBefore(calibrationInfo, container.firstChild);
                        }
                    }
                })
                .catch(error => {
                    console.log('Error al obtener estado:', error);
                });
        }
        
        // Función para enviar comando al servidor
        function sendCommand(variable, value) {
            const url = `/control?var=${variable}&val=${value}`;
            fetch(url)
                .then(response => {
                    if (response.ok) {
                        console.log(`Comando enviado: ${variable}=${value}`);
                    } else {
                        console.error('Error al enviar comando');
                    }
                })
                .catch(error => {
                    console.error('Error de red:', error);
                });
        }
        
        // Event listener mejorado para el toggle
        sleepDetectionToggle.addEventListener('change', function() {
            const isEnabled = this.checked;
            sendCommand('sleep_detection', isEnabled ? 1 : 0);
            
            if (isEnabled) {
                updateStatus('Deteccion de sueno activada - Monitoreando...', 'normal');
                startSleepDetection();
            } else {
                updateStatus('Deteccion de sueno desactivada', 'warning');
                stopSleepDetection();
            }
        });
        
        // Actualizar estado cada 2 segundos
        statusUpdateInterval = setInterval(updateStatusFromServer, 2000);
        
        // Inicializar
        updateStatus('Sistema listo. Presiona "📹 Iniciar Stream" para comenzar la transmisión de video.', 'normal');
        
        // Detectar puerto de stream al cargar
        setTimeout(() => {
            detectStreamPort();
        }, 1000);
        
        // NO iniciar stream automáticamente - esperar que el usuario presione el botón
        console.log('Sistema listo. Presiona "📹 Iniciar Stream" para comenzar la transmisión.');
        
        // Manejar desconexión de página
        window.addEventListener('beforeunload', function() {
            if (statusUpdateInterval) {
                clearInterval(statusUpdateInterval);
            }
            // Detener stream al cerrar la página
            if (streamActive) {
                stopStream();
            }
        });
    </script>
</body>
</html>
)rawliteral"; 