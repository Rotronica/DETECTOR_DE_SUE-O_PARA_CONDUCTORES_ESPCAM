/*
 * Sketch de Prueba para ESP32-CAM
 * Para verificar que el ESP32 funciona correctamente
 */

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("=== PRUEBA ESP32-CAM ===");
  Serial.println("ESP32 iniciado correctamente!");
  Serial.printf("Chip ID: %06X\n", (uint32_t)(ESP.getEfuseMac() >> 32));
  Serial.printf("Flash Size: %d bytes\n", ESP.getFlashChipSize());
  Serial.printf("Free Heap: %d bytes\n", ESP.getFreeHeap());
  Serial.println("=========================");
}

void loop() {
  Serial.println("ESP32 funcionando - " + String(millis()) + " ms");
  delay(2000);
} 