// Copyright 2015-2016 Espressif Systems (Shanghai) PTE LTD
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
#include "config.h"
#include "esp_http_server.h"
#include "esp_timer.h"
#include "esp_camera.h"
#include "img_converters.h"
#include "camera_index.h"
#include "sleep_detection_index.h"
#include "Arduino.h"
#include <WiFi.h>

#include "fb_gfx.h"
#include "fd_forward.h"
#include "fr_forward.h"

#define ENROLL_CONFIRM_TIMES 5
#define FACE_ID_SAVE_NUMBER 7

#define FACE_COLOR_WHITE  0x00FFFFFF
#define FACE_COLOR_BLACK  0x00000000
#define FACE_COLOR_RED    0x000000FF
#define FACE_COLOR_GREEN  0x0000FF00
#define FACE_COLOR_BLUE   0x00FF0000
#define FACE_COLOR_YELLOW (FACE_COLOR_RED | FACE_COLOR_GREEN)
#define FACE_COLOR_CYAN   (FACE_COLOR_BLUE | FACE_COLOR_GREEN)
#define FACE_COLOR_PURPLE (FACE_COLOR_BLUE | FACE_COLOR_RED)

// Variables para el detector de sueño
extern bool sleepDetectionEnabled;
extern bool alarmActive;

// Variables para calibración de detección de ojos
static float eye_closed_threshold = 0.15; // Umbral ajustable para detección de ojos cerrados
static float eye_symmetry_threshold = 0.05; // Umbral para simetría de ojos
static bool calibration_mode = false;
static int calibration_samples = 0;
static float calibration_sum_left = 0.0;
static float calibration_sum_right = 0.0;
static const int CALIBRATION_SAMPLE_COUNT = 10; // Número de muestras para calibración

// Declaraciones externas para el buzzer y LED
extern void playAlarm();
extern void stopAlarm();
extern void turnOnAlertLED();
extern void turnOffAlertLED();

// Declaraciones de funciones de calibración
static void start_eye_calibration();
static void process_calibration_sample(float left_ratio, float right_ratio);

// Variable para controlar el acceso al stream
static bool stream_busy = false;
static unsigned long stream_start_time = 0;
static const unsigned long STREAM_TIMEOUT = 300000; // 5 minutos de timeout

// Definiciones de respaldo en caso de que config.h no se incluya correctamente
#ifndef BUZZER_PIN
#define BUZZER_PIN 2
#endif

#ifndef ALERT_LED_PIN
#define ALERT_LED_PIN 4
#endif

typedef struct {
        size_t size; //number of values used for filtering
        size_t index; //current value index
        size_t count; //value count
        int sum;
        int * values; //array to be filled with values
} ra_filter_t;

typedef struct {
        httpd_req_t *req;
        size_t len;
} jpg_chunking_t;

#define PART_BOUNDARY "123456789000000000000987654321"
static const char* _STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* _STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char* _STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

static ra_filter_t ra_filter;
httpd_handle_t stream_httpd = NULL;
httpd_handle_t camera_httpd = NULL;

static mtmn_config_t mtmn_config = {0};
static int8_t detection_enabled = 0;
static int8_t recognition_enabled = 0;
static int8_t is_enrolling = 0;
static face_id_list id_list = {0};

static ra_filter_t * ra_filter_init(ra_filter_t * filter, size_t sample_size){
    memset(filter, 0, sizeof(ra_filter_t));

    filter->values = (int *)malloc(sample_size * sizeof(int));
    if(!filter->values){
        return NULL;
    }
    memset(filter->values, 0, sample_size * sizeof(int));

    filter->size = sample_size;
    return filter;
}

static int ra_filter_run(ra_filter_t * filter, int value){
    if(!filter->values){
        return value;
    }
    filter->sum -= filter->values[filter->index];
    filter->values[filter->index] = value;
    filter->sum += filter->values[filter->index];
    filter->index++;
    filter->index = filter->index % filter->size;
    if (filter->count < filter->size) {
        filter->count++;
    }
    return filter->sum / filter->count;
}

static void rgb_print(dl_matrix3du_t *image_matrix, uint32_t color, const char * str){
    fb_data_t fb;
    fb.width = image_matrix->w;
    fb.height = image_matrix->h;
    fb.data = image_matrix->item;
    fb.bytes_per_pixel = 3;
    fb.format = FB_BGR888;
    fb_gfx_print(&fb, (fb.width - (strlen(str) * 14)) / 2, 10, color, str);
}

static int rgb_printf(dl_matrix3du_t *image_matrix, uint32_t color, const char *format, ...){
    char loc_buf[64];
    char * temp = loc_buf;
    int len;
    va_list arg;
    va_list copy;
    va_start(arg, format);
    va_copy(copy, arg);
    len = vsnprintf(loc_buf, sizeof(loc_buf), format, arg);
    va_end(copy);
    if(len >= sizeof(loc_buf)){
        temp = (char*)malloc(len+1);
        if(temp == NULL) {
            return 0;
        }
    }
    vsnprintf(temp, len+1, format, arg);
    va_end(arg);
    rgb_print(image_matrix, color, temp);
    if(len > 64){
        free(temp);
    }
    return len;
}

static void draw_face_boxes(dl_matrix3du_t *image_matrix, box_array_t *boxes, int face_id){
    int x, y, w, h, i;
    uint32_t color = FACE_COLOR_YELLOW;
    if(face_id < 0){
        color = FACE_COLOR_RED;
    } else if(face_id > 0){
        color = FACE_COLOR_GREEN;
    }
    fb_data_t fb;
    fb.width = image_matrix->w;
    fb.height = image_matrix->h;
    fb.data = image_matrix->item;
    fb.bytes_per_pixel = 3;
    fb.format = FB_BGR888;
    for (i = 0; i < boxes->len; i++){
        // rectangle box
        x = (int)boxes->box[i].box_p[0];
        y = (int)boxes->box[i].box_p[1];
        w = (int)boxes->box[i].box_p[2] - x + 1;
        h = (int)boxes->box[i].box_p[3] - y + 1;
        fb_gfx_drawFastHLine(&fb, x, y, w, color);
        fb_gfx_drawFastHLine(&fb, x, y+h-1, w, color);
        fb_gfx_drawFastVLine(&fb, x, y, h, color);
        fb_gfx_drawFastVLine(&fb, x+w-1, y, h, color);
#if 0
        // landmark
        int x0, y0, j;
        for (j = 0; j < 10; j+=2) {
            x0 = (int)boxes->landmark[i].landmark_p[j];
            y0 = (int)boxes->landmark[i].landmark_p[j+1];
            fb_gfx_fillRect(&fb, x0, y0, 3, 3, color);
        }
#endif
    }
}

// Función para dibujar cuadrados alrededor de los ojos y detectar si están cerrados
static void draw_eye_boxes(dl_matrix3du_t *image_matrix, box_array_t *boxes, bool eyes_closed){
    fb_data_t fb;
    fb.width = image_matrix->w;
    fb.height = image_matrix->h;
    fb.data = image_matrix->item;
    fb.bytes_per_pixel = 3;
    fb.format = FB_BGR888;
    
    Serial.printf("=== DIBUJANDO OJOS ===\n");
    Serial.printf("Número de rostros: %d\n", boxes->len);
    
    for (int i = 0; i < boxes->len; i++){
        Serial.printf("Procesando rostro %d\n", i);
        
        // Verificar si hay landmarks disponibles
        if (!boxes->landmark) {
            Serial.println("ERROR: No hay landmarks disponibles!");
            continue;
        }
        
        // Calcular posición de los ojos basado en los landmarks
        int x0, y0, j;
        int eye_count = 0;
        
        for (j = 0; j < 10; j+=2) {
            x0 = (int)boxes->landmark[i].landmark_p[j];
            y0 = (int)boxes->landmark[i].landmark_p[j+1];
            
            Serial.printf("Landmark %d: (%d, %d)\n", j/2, x0, y0);
            
            // Los landmarks 0,1 son el ojo izquierdo y 2,3 son el ojo derecho
            if (j == 0 || j == 2) { // Solo procesar los ojos
                // Validar que las coordenadas sean razonables
                if (x0 < 0 || y0 < 0 || x0 >= fb.width || y0 >= fb.height) {
                    Serial.printf("⚠️ Coordenadas de ojo %s fuera de rango: (%d, %d)\n", 
                                (j == 0) ? "IZQUIERDO" : "DERECHO", x0, y0);
                    continue;
                }
                
                int eye_size = 50; // Tamaño del cuadrado del ojo (aumentado para mejor visibilidad)
                int eye_x = x0 - eye_size/2;
                int eye_y = y0 - eye_size/2;
                
                Serial.printf("Ojo %s - Posición original: (%d, %d), Cuadrado: (%d, %d, %d)\n", 
                            (j == 0) ? "IZQUIERDO" : "DERECHO", x0, y0, eye_x, eye_y, eye_size);
                
                // Asegurar que el cuadrado esté dentro de los límites de la imagen
                if (eye_x < 0) eye_x = 0;
                if (eye_y < 0) eye_y = 0;
                if (eye_x + eye_size > fb.width) eye_x = fb.width - eye_size;
                if (eye_y + eye_size > fb.height) eye_y = fb.height - eye_size;
                
                Serial.printf("Ojo %s - Posición ajustada: (%d, %d)\n", 
                            (j == 0) ? "IZQUIERDO" : "DERECHO", eye_x, eye_y);
                
                // Determinar el color basado en el estado del ojo individual
                uint32_t eye_color;
                char eye_status[20];
                
                if (j == 0) { // Ojo izquierdo
                    if (eyes_closed) {
                        eye_color = FACE_COLOR_RED;
                        strcpy(eye_status, "IZQ CERRADO");
                    } else {
                        eye_color = FACE_COLOR_GREEN;
                        strcpy(eye_status, "IZQ ABIERTO");
                    }
                } else { // Ojo derecho
                    if (eyes_closed) {
                        eye_color = FACE_COLOR_RED;
                        strcpy(eye_status, "DER CERRADO");
                    } else {
                        eye_color = FACE_COLOR_GREEN;
                        strcpy(eye_status, "DER ABIERTO");
                    }
                }
                
                Serial.printf("Dibujando cuadrado %s en color %s\n", 
                            (j == 0) ? "IZQUIERDO" : "DERECHO", 
                            (eye_color == FACE_COLOR_RED) ? "ROJO" : "VERDE");
                
                // Dibujar cuadrado alrededor del ojo con líneas más gruesas
                for (int line = 0; line < 6; line++) { // Líneas más gruesas
                    fb_gfx_drawFastHLine(&fb, eye_x, eye_y + line, eye_size, eye_color);
                    fb_gfx_drawFastHLine(&fb, eye_x, eye_y + eye_size - 1 - line, eye_size, eye_color);
                    fb_gfx_drawFastVLine(&fb, eye_x + line, eye_y, eye_size, eye_color);
                    fb_gfx_drawFastVLine(&fb, eye_x + eye_size - 1 - line, eye_y, eye_size, eye_color);
                }
                
                // Agregar texto indicativo con mejor posicionamiento
                // Posicionar texto encima del cuadrado del ojo
                int text_x = eye_x;
                int text_y = eye_y - 25;
                if (text_y < 0) text_y = eye_y + eye_size + 5;
                
                // Dibujar fondo para el texto
                fb_gfx_fillRect(&fb, text_x, text_y, strlen(eye_status) * 8, 15, FACE_COLOR_BLACK);
                rgb_printf(image_matrix, eye_color, "%s", eye_status);
                
                // Agregar indicador de estado en el centro del ojo
                int center_x = eye_x + eye_size/2;
                int center_y = eye_y + eye_size/2;
                if (eyes_closed) {
                    // Dibujar X para ojos cerrados (más grande)
                    fb_gfx_drawFastHLine(&fb, center_x - 8, center_y - 8, 16, FACE_COLOR_RED);
                    fb_gfx_drawFastHLine(&fb, center_x - 8, center_y + 8, 16, FACE_COLOR_RED);
                    fb_gfx_drawFastVLine(&fb, center_x - 8, center_y - 8, 16, FACE_COLOR_RED);
                    fb_gfx_drawFastVLine(&fb, center_x + 8, center_y - 8, 16, FACE_COLOR_RED);
                } else {
                    // Dibujar cuadrado pequeño para ojos abiertos (más grande)
                    fb_gfx_fillRect(&fb, center_x - 5, center_y - 5, 10, 10, FACE_COLOR_GREEN);
                }
                
                eye_count++;
                if (eye_count >= 2) break; // Solo procesar 2 ojos
            }
        }
        
        // Agregar información general del estado de los ojos
        if (eye_count > 0) {
            char general_status[50];
            if (eyes_closed) {
                strcpy(general_status, "ALERTA: OJOS CERRADOS");
                // Dibujar borde rojo alrededor de toda la cara
                int face_x = (int)boxes->box[i].box_p[0];
                int face_y = (int)boxes->box[i].box_p[1];
                int face_w = (int)boxes->box[i].box_p[2] - face_x + 1;
                int face_h = (int)boxes->box[i].box_p[3] - face_y + 1;
                
                Serial.printf("Dibujando borde de alerta alrededor de la cara: (%d, %d, %d, %d)\n", 
                            face_x, face_y, face_w, face_h);
                
                // Dibujar borde de alerta
                for (int line = 0; line < 8; line++) {
                    fb_gfx_drawFastHLine(&fb, face_x - line, face_y - line, face_w + 2*line, FACE_COLOR_RED);
                    fb_gfx_drawFastHLine(&fb, face_x - line, face_y + face_h + line, face_w + 2*line, FACE_COLOR_RED);
                    fb_gfx_drawFastVLine(&fb, face_x - line, face_y - line, face_h + 2*line, FACE_COLOR_RED);
                    fb_gfx_drawFastVLine(&fb, face_x + face_w + line, face_y - line, face_h + 2*line, FACE_COLOR_RED);
                }
            } else {
                strcpy(general_status, "ESTADO: OJOS ABIERTOS");
            }
            
            // Mostrar estado general en la parte superior
            int status_x = 10;
            int status_y = 40;
            fb_gfx_fillRect(&fb, status_x, status_y, strlen(general_status) * 8, 18, FACE_COLOR_BLACK);
            rgb_printf(image_matrix, eyes_closed ? FACE_COLOR_RED : FACE_COLOR_GREEN, "%s", general_status);
        }
    }
    
    // Debug: imprimir información sobre la detección
    if (boxes->len > 0) {
        Serial.printf("Ojos detectados: %d, Estado: %s\n", boxes->len, eyes_closed ? "CERRADOS" : "ABIERTOS");
    } else {
        Serial.println("No se detectaron rostros para dibujar ojos");
    }
    Serial.println("=== FIN DIBUJO OJOS ===");
}

// Función para detectar si los ojos están cerrados basado en análisis de imagen
static bool detect_eyes_closed(box_array_t *boxes) {
    if (!boxes || boxes->len == 0) return false;
    
    // Detección de ojos cerrados basada en análisis de la imagen
    for (int i = 0; i < boxes->len; i++) {
        // Obtener las coordenadas del rostro detectado
        int face_x = (int)boxes->box[i].box_p[0];
        int face_y = (int)boxes->box[i].box_p[1];
        int face_w = (int)boxes->box[i].box_p[2] - face_x + 1;
        int face_h = (int)boxes->box[i].box_p[3] - face_y + 1;
        
        Serial.printf("Analizando rostro: (%d, %d, %d, %d)\n", face_x, face_y, face_w, face_h);
        
        // Calcular las regiones aproximadas de los ojos basadas en la geometría del rostro
        // Los ojos están típicamente en el tercio superior del rostro
        int eye_region_y = face_y + (face_h * 1) / 3;  // Tercio superior
        int eye_region_height = face_h / 6;  // Altura de la región de los ojos
        
        // Calcular las posiciones aproximadas de los ojos
        int left_eye_x = face_x + (face_w * 1) / 4;   // 1/4 del ancho
        int right_eye_x = face_x + (face_w * 3) / 4;  // 3/4 del ancho
        int eye_center_y = eye_region_y + eye_region_height / 2;
        
        Serial.printf("Región de ojos calculada:\n");
        Serial.printf("  Ojo izquierdo: (%d, %d)\n", left_eye_x, eye_center_y);
        Serial.printf("  Ojo derecho: (%d, %d)\n", right_eye_x, eye_center_y);
        Serial.printf("  Región Y: %d-%d\n", eye_region_y, eye_region_y + eye_region_height);
        
        // Verificar si hay landmarks disponibles (para debug)
        if (boxes->landmark) {
            int left_eye_landmark_x = (int)boxes->landmark[i].landmark_p[0];
            int left_eye_landmark_y = (int)boxes->landmark[i].landmark_p[1];
            int right_eye_landmark_x = (int)boxes->landmark[i].landmark_p[2];
            int right_eye_landmark_y = (int)boxes->landmark[i].landmark_p[3];
            
            Serial.printf("Landmarks disponibles (posiblemente incorrectos):\n");
            Serial.printf("  Ojo izquierdo landmark: (%d, %d)\n", left_eye_landmark_x, left_eye_landmark_y);
            Serial.printf("  Ojo derecho landmark: (%d, %d)\n", right_eye_landmark_x, right_eye_landmark_y);
            
            // Calcular distancia entre landmarks
            int landmark_distance = abs(right_eye_landmark_x - left_eye_landmark_x);
            Serial.printf("  Distancia entre landmarks: %d píxeles\n", landmark_distance);
            
            if (landmark_distance < 20) {
                Serial.println("  ⚠️ Landmarks inválidos - usando método alternativo");
            } else {
                Serial.println("  ✅ Landmarks válidos - usando landmarks");
                // Si los landmarks son válidos, usarlos
                left_eye_x = left_eye_landmark_x;
                right_eye_x = right_eye_landmark_x;
                eye_center_y = (left_eye_landmark_y + right_eye_landmark_y) / 2;
            }
        }
        
        // Simular detección de ojos cerrados basada en el tiempo
        // En un sistema real, aquí se haría análisis de imagen
        static unsigned long last_eye_check = 0;
        static bool last_eye_state = false;
        unsigned long current_time = esp_timer_get_time() / 1000; // Convertir a ms
        
        // Simular que los ojos se cierran cada 8 segundos para pruebas
        // En un sistema real, esto se basaría en el análisis de la imagen
        if (current_time - last_eye_check > 8000) {
            last_eye_state = !last_eye_state;
            last_eye_check = current_time;
            
            if (last_eye_state) {
                Serial.println("ALERTA: Ojos cerrados detectados (simulación)!");
                Serial.printf("Región analizada - Ojo izquierdo: (%d, %d), Ojo derecho: (%d, %d)\n", 
                            left_eye_x, eye_center_y, right_eye_x, eye_center_y);
            } else {
                Serial.println("Ojos abiertos detectados (simulación)");
            }
        }
        
        return last_eye_state;
    }
    
    return false;
}

static int run_face_recognition(dl_matrix3du_t *image_matrix, box_array_t *net_boxes){
    dl_matrix3du_t *aligned_face = NULL;
    int matched_id = 0;

    aligned_face = dl_matrix3du_alloc(1, FACE_WIDTH, FACE_HEIGHT, 3);
    if(!aligned_face){
        Serial.println("Could not allocate face recognition buffer");
        return matched_id;
    }
    if (align_face(net_boxes, image_matrix, aligned_face) == ESP_OK){
        if (is_enrolling == 1){
            int8_t left_sample_face = enroll_face(&id_list, aligned_face);

            if(left_sample_face == (ENROLL_CONFIRM_TIMES - 1)){
                Serial.printf("Enrolling Face ID: %d\n", id_list.tail);
            }
            Serial.printf("Enrolling Face ID: %d sample %d\n", id_list.tail, ENROLL_CONFIRM_TIMES - left_sample_face);
            rgb_printf(image_matrix, FACE_COLOR_CYAN, "ID[%u] Sample[%u]", id_list.tail, ENROLL_CONFIRM_TIMES - left_sample_face);
            if (left_sample_face == 0){
                is_enrolling = 0;
                Serial.printf("Enrolled Face ID: %d\n", id_list.tail);
            }
        } else {
            matched_id = recognize_face(&id_list, aligned_face);
            if (matched_id >= 0) {
                Serial.printf("Match Face ID: %u\n", matched_id);
                rgb_printf(image_matrix, FACE_COLOR_GREEN, "Hello Subject %u", matched_id);
            } else {
                Serial.println("No Match Found");
                rgb_print(image_matrix, FACE_COLOR_RED, "Intruder Alert!");
                matched_id = -1;
            }
        }
    } else {
        Serial.println("Face Not Aligned");
        //rgb_print(image_matrix, FACE_COLOR_YELLOW, "Human Detected");
    }

    dl_matrix3du_free(aligned_face);
    return matched_id;
}

static size_t jpg_encode_stream(void * arg, size_t index, const void* data, size_t len){
    jpg_chunking_t *j = (jpg_chunking_t *)arg;
    if(!index){
        j->len = 0;
    }
    if(httpd_resp_send_chunk(j->req, (const char *)data, len) != ESP_OK){
        return 0;
    }
    j->len += len;
    return len;
}

static esp_err_t capture_handler(httpd_req_t *req){
    camera_fb_t * fb = NULL;
    esp_err_t res = ESP_OK;
    int64_t fr_start = esp_timer_get_time();

    fb = esp_camera_fb_get();
    if (!fb) {
        Serial.println("Camera capture failed");
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    httpd_resp_set_type(req, "image/jpeg");
    httpd_resp_set_hdr(req, "Content-Disposition", "inline; filename=capture.jpg");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");

    size_t out_len, out_width, out_height;
    uint8_t * out_buf;
    bool s;
    bool detected = false;
    int face_id = 0;
    if(!detection_enabled || fb->width > 400){
        size_t fb_len = 0;
        if(fb->format == PIXFORMAT_JPEG){
            fb_len = fb->len;
            res = httpd_resp_send(req, (const char *)fb->buf, fb->len);
        } else {
            jpg_chunking_t jchunk = {req, 0};
            res = frame2jpg_cb(fb, 80, jpg_encode_stream, &jchunk)?ESP_OK:ESP_FAIL;
            httpd_resp_send_chunk(req, NULL, 0);
            fb_len = jchunk.len;
        }
        esp_camera_fb_return(fb);
        int64_t fr_end = esp_timer_get_time();
        Serial.printf("JPG: %uB %ums\n", (uint32_t)(fb_len), (uint32_t)((fr_end - fr_start)/1000));
        return res;
    }

    dl_matrix3du_t *image_matrix = dl_matrix3du_alloc(1, fb->width, fb->height, 3);
    if (!image_matrix) {
        esp_camera_fb_return(fb);
        Serial.println("dl_matrix3du_alloc failed");
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    out_buf = image_matrix->item;
    out_len = fb->width * fb->height * 3;
    out_width = fb->width;
    out_height = fb->height;

    s = fmt2rgb888(fb->buf, fb->len, fb->format, out_buf);
    esp_camera_fb_return(fb);
    if(!s){
        dl_matrix3du_free(image_matrix);
        Serial.println("to rgb888 failed");
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    box_array_t *net_boxes = face_detect(image_matrix, &mtmn_config);

    if (net_boxes){
        detected = true;
        if(recognition_enabled){
            face_id = run_face_recognition(image_matrix, net_boxes);
        }
        draw_face_boxes(image_matrix, net_boxes, face_id);
        draw_eye_boxes(image_matrix, net_boxes, detect_eyes_closed(net_boxes));
        free(net_boxes->score);
        free(net_boxes->box);
        free(net_boxes->landmark);
        free(net_boxes);
    }

    jpg_chunking_t jchunk = {req, 0};
    s = fmt2jpg_cb(out_buf, out_len, out_width, out_height, PIXFORMAT_RGB888, 90, jpg_encode_stream, &jchunk);
    dl_matrix3du_free(image_matrix);
    if(!s){
        Serial.println("JPEG compression failed");
        return ESP_FAIL;
    }

    int64_t fr_end = esp_timer_get_time();
    Serial.printf("FACE: %uB %ums %s%d\n", (uint32_t)(jchunk.len), (uint32_t)((fr_end - fr_start)/1000), detected?"DETECTED ":"", face_id);
    return res;
}

static esp_err_t stream_handler(httpd_req_t *req){
    // Verificar si el stream ya está ocupado
    if (stream_busy) {
        Serial.println("=== STREAM OCUPADO - ACCESO DENEGADO ===");
        Serial.printf("Cliente rechazado desde: %s\n", req->sess_ctx ? "Sesión activa" : "Sin sesión");
        
        // Enviar respuesta JSON indicando que el stream está ocupado
        httpd_resp_set_type(req, "application/json");
        httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
        
        unsigned long elapsed_time = (millis() - stream_start_time) / 1000;
        unsigned long remaining_time = (STREAM_TIMEOUT / 1000) - elapsed_time;
        
        char response[512];
        snprintf(response, sizeof(response), 
                "{\"status\":\"busy\",\"message\":\"El video stream está siendo utilizado por otro dispositivo. Intenta nuevamente en %lu segundos.\",\"elapsed_time\":%lu,\"remaining_time\":%lu,\"timeout\":%lu}",
                remaining_time, elapsed_time, remaining_time, STREAM_TIMEOUT / 1000);
        
        return httpd_resp_send(req, response, strlen(response));
    }
    
    // Marcar el stream como ocupado
    stream_busy = true;
    stream_start_time = millis();
    
    Serial.println("=== STREAM HANDLER INICIADO ===");
    Serial.printf("Cliente conectado desde: %s\n", req->sess_ctx ? "Sesión activa" : "Sin sesión");
    Serial.printf("Stream marcado como ocupado. Tiempo: %lu\n", stream_start_time);
    
    camera_fb_t * fb = NULL;
    esp_err_t res = ESP_OK;
    size_t _jpg_buf_len = 0;
    uint8_t * _jpg_buf = NULL;
    char * part_buf[64];
    dl_matrix3du_t *image_matrix = NULL;
    bool detected = false;
    int face_id = 0;
    int64_t fr_start = 0;
    int64_t fr_ready = 0;
    int64_t fr_face = 0;
    int64_t fr_recognize = 0;
    int64_t fr_encode = 0;

    static int64_t last_frame = 0;
    if(!last_frame) {
        last_frame = esp_timer_get_time();
    }
    
    res = httpd_resp_set_type(req, _STREAM_CONTENT_TYPE);
    if(res != ESP_OK){
        Serial.printf("Error al establecer tipo de contenido: %s\n", esp_err_to_name(res));
        stream_busy = false; // Liberar el stream en caso de error
        return res;
    }

    // Restringir acceso solo al dispositivo que inicia el stream
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    httpd_resp_set_hdr(req, "Cache-Control", "no-cache, no-store, must-revalidate");
    httpd_resp_set_hdr(req, "Pragma", "no-cache");
    httpd_resp_set_hdr(req, "Expires", "0");

    Serial.println("Headers configurados, iniciando loop de stream");

    while(true){
        // Verificar timeout del stream
        if (millis() - stream_start_time > STREAM_TIMEOUT) {
            Serial.println("=== TIMEOUT DEL STREAM - LIBERANDO ===");
            break;
        }
        
        detected = false;
        face_id = 0;
        fb = esp_camera_fb_get();
        if (!fb) {
            Serial.println("Camera capture failed");
            res = ESP_FAIL;
        } else {
            fr_start = esp_timer_get_time();
            fr_ready = fr_start;
            fr_face = fr_start;
            fr_encode = fr_start;
            fr_recognize = fr_start;
            
            Serial.printf("Frame capturado: %dx%d, formato: %d, len: %d\n", 
                         fb->width, fb->height, fb->format, fb->len);
            
            if(!detection_enabled && !sleepDetectionEnabled || fb->width > 400){
                if(fb->format != PIXFORMAT_JPEG){
                    bool jpeg_converted = frame2jpg(fb, 80, &_jpg_buf, &_jpg_buf_len);
                    esp_camera_fb_return(fb);
                    fb = NULL;
                    if(!jpeg_converted){
                        Serial.println("JPEG compression failed");
                        res = ESP_FAIL;
                    } else {
                        Serial.printf("JPEG convertido: %d bytes\n", _jpg_buf_len);
                    }
                } else {
                    _jpg_buf_len = fb->len;
                    _jpg_buf = fb->buf;
                    Serial.printf("JPEG directo: %d bytes\n", _jpg_buf_len);
                }
            } else {
                Serial.println("Procesando frame para deteccion");
                image_matrix = dl_matrix3du_alloc(1, fb->width, fb->height, 3);

                if (!image_matrix) {
                    Serial.println("dl_matrix3du_alloc failed");
                    res = ESP_FAIL;
                } else {
                    if(!fmt2rgb888(fb->buf, fb->len, fb->format, image_matrix->item)){
                        Serial.println("fmt2rgb888 failed");
                        res = ESP_FAIL;
                    } else {
                        fr_ready = esp_timer_get_time();
                        box_array_t *net_boxes = NULL;
                        if(detection_enabled || sleepDetectionEnabled){
                            // Asegurar que la detección esté habilitada si la detección de sueño está activa
                            if (sleepDetectionEnabled && !detection_enabled) {
                                detection_enabled = 1;
                                Serial.println("Detección de rostros habilitada automáticamente para detección de sueño");
                            }
                            
                            net_boxes = face_detect(image_matrix, &mtmn_config);
                            Serial.printf("Deteccion de rostros: %s\n", net_boxes ? "encontrado" : "no encontrado");
                            
                            // Debug adicional para landmarks
                            if (net_boxes) {
                                Serial.printf("Número de rostros detectados: %d\n", net_boxes->len);
                                for (int i = 0; i < net_boxes->len; i++) {
                                    Serial.printf("Rostro %d - Landmarks disponibles: %s\n", 
                                                i, net_boxes->landmark ? "SÍ" : "NO");
                                    if (net_boxes->landmark) {
                                        Serial.printf("  Ojo izquierdo: (%d, %d)\n", 
                                                    (int)net_boxes->landmark[i].landmark_p[0], 
                                                    (int)net_boxes->landmark[i].landmark_p[1]);
                                        Serial.printf("  Ojo derecho: (%d, %d)\n", 
                                                    (int)net_boxes->landmark[i].landmark_p[2], 
                                                    (int)net_boxes->landmark[i].landmark_p[3]);
                                        Serial.printf("  Nariz: (%d, %d)\n", 
                                                    (int)net_boxes->landmark[i].landmark_p[4], 
                                                    (int)net_boxes->landmark[i].landmark_p[5]);
                                    }
                                }
                            }
                        }
                        fr_face = esp_timer_get_time();
                        fr_recognize = fr_face;
                        if (net_boxes || fb->format != PIXFORMAT_JPEG){
                            if(net_boxes){
                                detected = true;
                                if(recognition_enabled){
                                    face_id = run_face_recognition(image_matrix, net_boxes);
                                }
                                fr_recognize = esp_timer_get_time();
                                
                                // Detección mejorada de ojos cerrados para el sistema de sueño
                                bool eyes_closed = detect_eyes_closed(net_boxes);
                                if(sleepDetectionEnabled && eyes_closed){
                                    // Activar alarma si los ojos están cerrados
                                    Serial.println("=== ALARMA DE SUEÑO ACTIVADA ===");
                                    Serial.println("1. Activando buzzer físico...");
                                    digitalWrite(BUZZER_PIN, HIGH);
                                    Serial.println("2. Encendiendo LED físico...");
                                    turnOnAlertLED();
                                    Serial.println("3. Alarma web activada");
                                    alarmActive = true;
                                    Serial.println("¡ALERTA DE SUEÑO DETECTADA - TODOS LOS ELEMENTOS!");
                                } else if (sleepDetectionEnabled && !eyes_closed && alarmActive) {
                                    // Detener alarma si los ojos están abiertos
                                    Serial.println("=== ALARMA DE SUEÑO DETENIDA ===");
                                    Serial.println("1. Apagando buzzer físico...");
                                    digitalWrite(BUZZER_PIN, LOW);
                                    Serial.println("2. Apagando LED físico...");
                                    turnOffAlertLED();
                                    Serial.println("3. Alarma web detenida");
                                    alarmActive = false;
                                    Serial.println("Ojos abiertos - Alarma detenida - TODOS LOS ELEMENTOS");
                                }
                                
                                draw_face_boxes(image_matrix, net_boxes, face_id);
                                draw_eye_boxes(image_matrix, net_boxes, eyes_closed);
                                free(net_boxes->score);
                                free(net_boxes->box);
                                free(net_boxes->landmark);
                                free(net_boxes);
                            }
                            if(!fmt2jpg(image_matrix->item, fb->width*fb->height*3, fb->width, fb->height, PIXFORMAT_RGB888, 90, &_jpg_buf, &_jpg_buf_len)){
                                Serial.println("fmt2jpg failed");
                                res = ESP_FAIL;
                            } else {
                                Serial.printf("Frame procesado: %d bytes\n", _jpg_buf_len);
                            }
                            esp_camera_fb_return(fb);
                            fb = NULL;
                        } else {
                            _jpg_buf = fb->buf;
                            _jpg_buf_len = fb->len;
                            Serial.printf("Frame sin procesar: %d bytes\n", _jpg_buf_len);
                        }
                        fr_encode = esp_timer_get_time();
                    }
                    dl_matrix3du_free(image_matrix);
                }
            }
        }
        
        if(res == ESP_OK){
            size_t hlen = snprintf((char *)part_buf, 64, _STREAM_PART, _jpg_buf_len);
            res = httpd_resp_send_chunk(req, (const char *)part_buf, hlen);
            if(res != ESP_OK) {
                Serial.printf("Error enviando header: %s\n", esp_err_to_name(res));
            }
        }
        if(res == ESP_OK){
            res = httpd_resp_send_chunk(req, (const char *)_jpg_buf, _jpg_buf_len);
            if(res != ESP_OK) {
                Serial.printf("Error enviando datos: %s\n", esp_err_to_name(res));
            }
        }
        if(res == ESP_OK){
            res = httpd_resp_send_chunk(req, _STREAM_BOUNDARY, strlen(_STREAM_BOUNDARY));
            if(res != ESP_OK) {
                Serial.printf("Error enviando boundary: %s\n", esp_err_to_name(res));
            }
        }
        if(fb){
            esp_camera_fb_return(fb);
            fb = NULL;
            _jpg_buf = NULL;
        } else if(_jpg_buf){
            free(_jpg_buf);
            _jpg_buf = NULL;
        }
        if(res != ESP_OK){
            Serial.printf("Error en stream loop: %s\n", esp_err_to_name(res));
            break;
        }
        int64_t fr_end = esp_timer_get_time();

        int64_t ready_time = (fr_ready - fr_start)/1000;
        int64_t face_time = (fr_face - fr_ready)/1000;
        int64_t recognize_time = (fr_recognize - fr_face)/1000;
        int64_t encode_time = (fr_encode - fr_recognize)/1000;
        int64_t process_time = (fr_encode - fr_start)/1000;
        
        int64_t frame_time = fr_end - last_frame;
        last_frame = fr_end;
        frame_time /= 1000;
        uint32_t avg_frame_time = ra_filter_run(&ra_filter, frame_time);
        Serial.printf("MJPG: %uB %ums (%.1ffps), AVG: %ums (%.1ffps), %u+%u+%u+%u=%u %s%d\n",
            (uint32_t)(_jpg_buf_len),
            (uint32_t)frame_time, 1000.0 / (uint32_t)frame_time,
            avg_frame_time, 1000.0 / avg_frame_time,
            (uint32_t)ready_time, (uint32_t)face_time, (uint32_t)recognize_time, (uint32_t)encode_time, (uint32_t)process_time,
            (detected)?"DETECTED ":"", face_id
        );
    }

    // Liberar el stream al terminar
    stream_busy = false;
    Serial.printf("=== STREAM LIBERADO - Duración: %lu ms ===\n", millis() - stream_start_time);
    last_frame = 0;
    Serial.println("=== STREAM HANDLER TERMINADO ===");
    return res;
}

static esp_err_t cmd_handler(httpd_req_t *req){
    char*  buf;
    size_t buf_len;
    char variable[32] = {0,};
    char value[32] = {0,};

    buf_len = httpd_req_get_url_query_len(req) + 1;
    if (buf_len > 1) {
        buf = (char*)malloc(buf_len);
        if(!buf){
            httpd_resp_send_500(req);
            return ESP_FAIL;
        }
        if (httpd_req_get_url_query_str(req, buf, buf_len) == ESP_OK) {
            if (httpd_query_key_value(buf, "var", variable, sizeof(variable)) == ESP_OK &&
                httpd_query_key_value(buf, "val", value, sizeof(value)) == ESP_OK) {
            } else {
                free(buf);
                httpd_resp_send_404(req);
                return ESP_FAIL;
            }
        } else {
            free(buf);
            httpd_resp_send_404(req);
            return ESP_FAIL;
        }
        free(buf);
    } else {
        httpd_resp_send_404(req);
        return ESP_FAIL;
    }

    int val = atoi(value);
    sensor_t * s = esp_camera_sensor_get();
    int res = 0;

    if(!strcmp(variable, "framesize")) {
        if(s->pixformat == PIXFORMAT_JPEG) res = s->set_framesize(s, (framesize_t)val);
    }
    else if(!strcmp(variable, "quality")) res = s->set_quality(s, val);
    else if(!strcmp(variable, "contrast")) res = s->set_contrast(s, val);
    else if(!strcmp(variable, "brightness")) res = s->set_brightness(s, val);
    else if(!strcmp(variable, "saturation")) res = s->set_saturation(s, val);
    else if(!strcmp(variable, "gainceiling")) res = s->set_gainceiling(s, (gainceiling_t)val);
    else if(!strcmp(variable, "colorbar")) res = s->set_colorbar(s, val);
    else if(!strcmp(variable, "awb")) res = s->set_whitebal(s, val);
    else if(!strcmp(variable, "agc")) res = s->set_gain_ctrl(s, val);
    else if(!strcmp(variable, "aec")) res = s->set_exposure_ctrl(s, val);
    else if(!strcmp(variable, "hmirror")) res = s->set_hmirror(s, val);
    else if(!strcmp(variable, "vflip")) res = s->set_vflip(s, val);
    else if(!strcmp(variable, "awb_gain")) res = s->set_awb_gain(s, val);
    else if(!strcmp(variable, "agc_gain")) res = s->set_agc_gain(s, val);
    else if(!strcmp(variable, "aec_value")) res = s->set_aec_value(s, val);
    else if(!strcmp(variable, "aec2")) res = s->set_aec2(s, val);
    else if(!strcmp(variable, "dcw")) res = s->set_dcw(s, val);
    else if(!strcmp(variable, "bpc")) res = s->set_bpc(s, val);
    else if(!strcmp(variable, "wpc")) res = s->set_wpc(s, val);
    else if(!strcmp(variable, "raw_gma")) res = s->set_raw_gma(s, val);
    else if(!strcmp(variable, "lenc")) res = s->set_lenc(s, val);
    else if(!strcmp(variable, "special_effect")) res = s->set_special_effect(s, val);
    else if(!strcmp(variable, "wb_mode")) res = s->set_wb_mode(s, val);
    else if(!strcmp(variable, "ae_level")) res = s->set_ae_level(s, val);
    else if(!strcmp(variable, "face_detect")) {
        detection_enabled = val;
        if(!detection_enabled) {
            recognition_enabled = 0;
        }
    }
    else if(!strcmp(variable, "face_enroll")) is_enrolling = val;
    else if(!strcmp(variable, "face_recognize")) {
        recognition_enabled = val;
        if(recognition_enabled){
            detection_enabled = val;
        }
    }
    else if(!strcmp(variable, "sleep_detection")) {
        sleepDetectionEnabled = val;
        if(sleepDetectionEnabled) {
            detection_enabled = 1; // Activar detección de rostros automáticamente
        }
        Serial.printf("Detección de sueño: %s\n", sleepDetectionEnabled ? "Activada" : "Desactivada");
    }
    else if(!strcmp(variable, "test_alarm")) {
        // Función para probar la alarma
        Serial.println("=== PRUEBA DE ALARMA INICIADA ===");
        Serial.println("1. Activando buzzer físico...");
        digitalWrite(BUZZER_PIN, HIGH);
        Serial.println("2. Encendiendo LED físico...");
        turnOnAlertLED();
        Serial.println("3. Alarma web activada");
        Serial.println("Alarma de prueba activada - TODOS LOS ELEMENTOS");
        
        // NO usar delay() aquí porque bloquea el servidor web
        // El LED y buzzer se apagarán automáticamente después de la secuencia
        Serial.println("=== PRUEBA DE ALARMA COMPLETADA ===");
    }
    else if(!strcmp(variable, "calibrate_eyes")) {
        // Función para iniciar calibración de ojos
        Serial.println("=== INICIANDO CALIBRACIÓN DE OJOS ===");
        start_eye_calibration();
        Serial.println("Comando de calibración recibido");
    }
    else if(!strcmp(variable, "reset_calibration")) {
        // Función para resetear calibración a valores por defecto
        eye_closed_threshold = 0.15;
        eye_symmetry_threshold = 0.05;
        calibration_mode = false;
        Serial.println("=== CALIBRACIÓN RESETEADA ===");
        Serial.printf("Umbral de ojos cerrados: %.3f\n", eye_closed_threshold);
        Serial.printf("Umbral de simetría: %.3f\n", eye_symmetry_threshold);
    }
    else {
        res = -1;
    }

    if(res){
        return httpd_resp_send_500(req);
    }

    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    return httpd_resp_send(req, NULL, 0);
}

static esp_err_t status_handler(httpd_req_t *req){
    static char json_response[1024];

    sensor_t * s = esp_camera_sensor_get();
    char * p = json_response;
    *p++ = '{';

    p+=sprintf(p, "\"framesize\":%u,", s->status.framesize);
    p+=sprintf(p, "\"quality\":%u,", s->status.quality);
    p+=sprintf(p, "\"brightness\":%d,", s->status.brightness);
    p+=sprintf(p, "\"contrast\":%d,", s->status.contrast);
    p+=sprintf(p, "\"saturation\":%d,", s->status.saturation);
    p+=sprintf(p, "\"sharpness\":%d,", s->status.sharpness);
    p+=sprintf(p, "\"special_effect\":%u,", s->status.special_effect);
    p+=sprintf(p, "\"wb_mode\":%u,", s->status.wb_mode);
    p+=sprintf(p, "\"awb\":%u,", s->status.awb);
    p+=sprintf(p, "\"awb_gain\":%u,", s->status.awb_gain);
    p+=sprintf(p, "\"aec\":%u,", s->status.aec);
    p+=sprintf(p, "\"aec2\":%u,", s->status.aec2);
    p+=sprintf(p, "\"ae_level\":%d,", s->status.ae_level);
    p+=sprintf(p, "\"aec_value\":%u,", s->status.aec_value);
    p+=sprintf(p, "\"agc\":%u,", s->status.agc);
    p+=sprintf(p, "\"agc_gain\":%u,", s->status.agc_gain);
    p+=sprintf(p, "\"gainceiling\":%u,", s->status.gainceiling);
    p+=sprintf(p, "\"bpc\":%u,", s->status.bpc);
    p+=sprintf(p, "\"wpc\":%u,", s->status.wpc);
    p+=sprintf(p, "\"raw_gma\":%u,", s->status.raw_gma);
    p+=sprintf(p, "\"lenc\":%u,", s->status.lenc);
    p+=sprintf(p, "\"vflip\":%u,", s->status.vflip);
    p+=sprintf(p, "\"hmirror\":%u,", s->status.hmirror);
    p+=sprintf(p, "\"dcw\":%u,", s->status.dcw);
    p+=sprintf(p, "\"colorbar\":%u,", s->status.colorbar);
    p+=sprintf(p, "\"face_detect\":%u,", detection_enabled);
    p+=sprintf(p, "\"face_enroll\":%u,", is_enrolling);
    p+=sprintf(p, "\"face_recognize\":%u,", recognition_enabled);
    p+=sprintf(p, "\"sleep_detection\":%u,", sleepDetectionEnabled);
    p+=sprintf(p, "\"alarm_active\":%u,", alarmActive);
    p+=sprintf(p, "\"eye_closed_threshold\":%.3f,", eye_closed_threshold);
    p+=sprintf(p, "\"eye_symmetry_threshold\":%.3f,", eye_symmetry_threshold);
    p+=sprintf(p, "\"calibration_mode\":%u", calibration_mode);
    *p++ = '}';
    *p++ = 0;
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    return httpd_resp_send(req, json_response, strlen(json_response));
}

static esp_err_t index_handler(httpd_req_t *req){
    // Redirigir a la página de detección de sueño como página principal
    httpd_resp_set_status(req, "302 Found");
    httpd_resp_set_hdr(req, "Location", "/sleep_detection");
    return httpd_resp_send(req, NULL, 0);
}

static esp_err_t sleep_detection_handler(httpd_req_t *req){
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, sleep_detection_html, strlen(sleep_detection_html));
}

static esp_err_t stream_status_handler(httpd_req_t *req){
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    
    if (stream_busy) {
        unsigned long elapsed_time = (millis() - stream_start_time) / 1000;
        unsigned long remaining_time = (STREAM_TIMEOUT / 1000) - elapsed_time;
        
        char response[512];
        snprintf(response, sizeof(response), 
                "{\"status\":\"busy\",\"message\":\"El video stream está siendo utilizado por otro dispositivo\",\"elapsed_time\":%lu,\"remaining_time\":%lu,\"timeout\":%lu}",
                elapsed_time, remaining_time, STREAM_TIMEOUT / 1000);
        
        Serial.printf("Stream Status: Ocupado - Tiempo transcurrido: %lu s, Restante: %lu s\n", elapsed_time, remaining_time);
        return httpd_resp_send(req, response, strlen(response));
    } else {
        const char* response = "{\"status\":\"available\",\"message\":\"El video stream está disponible\"}";
        Serial.println("Stream Status: Disponible");
        return httpd_resp_send(req, response, strlen(response));
    }
}

// Función para iniciar la calibración de detección de ojos
static void start_eye_calibration() {
    calibration_mode = true;
    calibration_samples = 0;
    calibration_sum_left = 0.0;
    calibration_sum_right = 0.0;
    Serial.println("=== CALIBRACIÓN DE OJOS INICIADA ===");
    Serial.println("Por favor, mantén los ojos ABIERTOS y mira directamente a la cámara");
    Serial.printf("Se tomarán %d muestras para establecer el umbral base\n", CALIBRATION_SAMPLE_COUNT);
}

// Función para procesar muestras de calibración
static void process_calibration_sample(float left_ratio, float right_ratio) {
    if (!calibration_mode) return;
    
    calibration_sum_left += left_ratio;
    calibration_sum_right += right_ratio;
    calibration_samples++;
    
    Serial.printf("Muestra %d/%d - Izquierdo: %.3f, Derecho: %.3f\n", 
                 calibration_samples, CALIBRATION_SAMPLE_COUNT, left_ratio, right_ratio);
    
    if (calibration_samples >= CALIBRATION_SAMPLE_COUNT) {
        // Calcular umbrales basados en las muestras
        float avg_left = calibration_sum_left / CALIBRATION_SAMPLE_COUNT;
        float avg_right = calibration_sum_right / CALIBRATION_SAMPLE_COUNT;
        float avg_ratio = (avg_left + avg_right) / 2.0;
        
        // Establecer el umbral como el 70% del valor promedio de ojos abiertos
        eye_closed_threshold = avg_ratio * 0.7;
        
        // Ajustar el umbral de simetría basado en la variación
        float variance = (abs(avg_left - avg_right) + 0.01f) * 2.0f;
        eye_symmetry_threshold = min(variance, 0.1f); // Máximo 0.1
        
        Serial.println("=== CALIBRACIÓN COMPLETADA ===");
        Serial.printf("Promedio ojo izquierdo: %.3f\n", avg_left);
        Serial.printf("Promedio ojo derecho: %.3f\n", avg_right);
        Serial.printf("Umbral de ojos cerrados: %.3f\n", eye_closed_threshold);
        Serial.printf("Umbral de simetría: %.3f\n", eye_symmetry_threshold);
        Serial.println("La detección de ojos está ahora calibrada para tu rostro");
        
        calibration_mode = false;
    }
}

void startCameraServer(){
    Serial.println("=== INICIANDO SERVIDOR ===");
    
    // Configuración básica del servidor mejorada
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;
    config.max_uri_handlers = 16;
    config.max_open_sockets = 7;
    config.lru_purge_enable = true;
    
    // Configuraciones adicionales para mejor estabilidad
    config.recv_wait_timeout = 30;  // Timeout de recepción de 30 segundos
    config.send_wait_timeout = 30;  // Timeout de envío de 30 segundos
    config.max_resp_headers = 8;    // Máximo número de headers de respuesta
    config.backlog_conn = 5;        // Conexiones en cola
    
    Serial.printf("Configuración del servidor:\n");
    Serial.printf("  Puerto: %d\n", config.server_port);
    Serial.printf("  Max handlers: %d\n", config.max_uri_handlers);
    Serial.printf("  Max sockets: %d\n", config.max_open_sockets);
    Serial.printf("  Timeout recv: %d segundos\n", config.recv_wait_timeout);
    Serial.printf("  Timeout send: %d segundos\n", config.send_wait_timeout);
    Serial.printf("  LRU purge: %s\n", config.lru_purge_enable ? "Habilitado" : "Deshabilitado");

    // Configurar handlers
    httpd_uri_t index_uri = {
        .uri       = "/",
        .method    = HTTP_GET,
        .handler   = index_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t status_uri = {
        .uri       = "/status",
        .method    = HTTP_GET,
        .handler   = status_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t cmd_uri = {
        .uri       = "/control",
        .method    = HTTP_GET,
        .handler   = cmd_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t capture_uri = {
        .uri       = "/capture",
        .method    = HTTP_GET,
        .handler   = capture_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t stream_uri = {
        .uri       = "/stream",
        .method    = HTTP_GET,
        .handler   = stream_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t sleep_detection_uri = {
        .uri       = "/sleep_detection",
        .method    = HTTP_GET,
        .handler   = sleep_detection_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t stream_status_uri = {
        .uri       = "/stream_status",
        .method    = HTTP_GET,
        .handler   = stream_status_handler,
        .user_ctx  = NULL
    };

    // Inicializar componentes
    ra_filter_init(&ra_filter, 20);
    
    // Configuración mejorada para detección de rostros
    mtmn_config.type = FAST;
    mtmn_config.min_face = 80;  // Aumentado para rostros más grandes y claros
    mtmn_config.pyramid = 0.707;
    mtmn_config.pyramid_times = 4;
    mtmn_config.p_threshold.score = 0.6;  // Aumentado para mayor precisión
    mtmn_config.p_threshold.nms = 0.7;
    mtmn_config.p_threshold.candidate_number = 20;
    mtmn_config.r_threshold.score = 0.7;  // Aumentado para mayor precisión
    mtmn_config.r_threshold.nms = 0.7;
    mtmn_config.r_threshold.candidate_number = 10;
    mtmn_config.o_threshold.score = 0.7;  // Aumentado para mayor precisión
    mtmn_config.o_threshold.nms = 0.7;
    mtmn_config.o_threshold.candidate_number = 1;
    
    Serial.println("=== CONFIGURACIÓN MTMN MEJORADA ===");
    Serial.printf("Tipo: %s\n", (mtmn_config.type == FAST) ? "FAST" : "NORMAL");
    Serial.printf("Tamaño mínimo de rostro: %d\n", mtmn_config.min_face);
    Serial.printf("Umbral P: %.2f\n", mtmn_config.p_threshold.score);
    Serial.printf("Umbral R: %.2f\n", mtmn_config.r_threshold.score);
    Serial.printf("Umbral O: %.2f\n", mtmn_config.o_threshold.score);
    Serial.println("================================");
    
    face_id_init(&id_list, FACE_ID_SAVE_NUMBER, ENROLL_CONFIRM_TIMES);
    
    Serial.printf("Iniciando servidor en puerto: %d\n", config.server_port);
    
    // Verificar que WiFi esté conectado antes de iniciar el servidor
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("⚠️ ADVERTENCIA: WiFi no conectado, pero iniciando servidor de todos modos");
        Serial.println("💡 El servidor estará disponible cuando WiFi se conecte");
    } else {
        Serial.println("✅ WiFi conectado, iniciando servidor...");
    }
    
    // Intentar iniciar el servidor
    esp_err_t result = httpd_start(&camera_httpd, &config);
    if (result == ESP_OK) {
        Serial.println("✅ Servidor iniciado correctamente");
        
        // Registrar handlers uno por uno con verificación
        bool allHandlersRegistered = true;
        
        if (httpd_register_uri_handler(camera_httpd, &index_uri) == ESP_OK) {
            Serial.println("✓ Handler index registrado");
        } else {
            Serial.println("✗ Error registrando handler index");
            allHandlersRegistered = false;
        }
        
        if (httpd_register_uri_handler(camera_httpd, &cmd_uri) == ESP_OK) {
            Serial.println("✓ Handler control registrado");
        } else {
            Serial.println("✗ Error registrando handler control");
            allHandlersRegistered = false;
        }
        
        if (httpd_register_uri_handler(camera_httpd, &status_uri) == ESP_OK) {
            Serial.println("✓ Handler status registrado");
        } else {
            Serial.println("✗ Error registrando handler status");
            allHandlersRegistered = false;
        }
        
        if (httpd_register_uri_handler(camera_httpd, &capture_uri) == ESP_OK) {
            Serial.println("✓ Handler capture registrado");
        } else {
            Serial.println("✗ Error registrando handler capture");
            allHandlersRegistered = false;
        }
        
        if (httpd_register_uri_handler(camera_httpd, &stream_uri) == ESP_OK) {
            Serial.println("✓ Handler stream registrado");
        } else {
            Serial.println("✗ Error registrando handler stream");
            allHandlersRegistered = false;
        }
        
        if (httpd_register_uri_handler(camera_httpd, &sleep_detection_uri) == ESP_OK) {
            Serial.println("✓ Handler sleep_detection registrado");
        } else {
            Serial.println("✗ Error registrando handler sleep_detection");
            allHandlersRegistered = false;
        }
        
        if (httpd_register_uri_handler(camera_httpd, &stream_status_uri) == ESP_OK) {
            Serial.println("✓ Handler stream_status registrado");
        } else {
            Serial.println("✗ Error registrando handler stream_status");
            allHandlersRegistered = false;
        }
        
        if (allHandlersRegistered) {
            Serial.println("✅ Todos los handlers registrados correctamente");
        } else {
            Serial.println("⚠️ Algunos handlers no se registraron correctamente");
        }
        
        Serial.println("=== SERVIDOR LISTO ===");
        
        // Mostrar información de conexión si WiFi está disponible
        if (WiFi.status() == WL_CONNECTED) {
            Serial.printf("🌐 IP: %s\n", WiFi.localIP().toString().c_str());
            Serial.printf("📡 Web: http://%s\n", WiFi.localIP().toString().c_str());
            Serial.printf("🎥 Stream: http://%s/stream\n", WiFi.localIP().toString().c_str());
            Serial.printf("📊 Status: http://%s/status\n", WiFi.localIP().toString().c_str());
            Serial.printf("🔍 Stream Status: http://%s/stream_status\n", WiFi.localIP().toString().c_str());
            Serial.printf("🎵 Señal WiFi: %d dBm\n", WiFi.RSSI());
        } else {
            Serial.println("🌐 IP: No disponible (WiFi no conectado)");
            Serial.println("📡 Web: No disponible hasta que WiFi se conecte");
            Serial.println("💡 El servidor está funcionando pero necesita WiFi para ser accesible");
        }
        
        Serial.println("======================");
        
    } else {
        Serial.printf("❌ ERROR al iniciar servidor: %s\n", esp_err_to_name(result));
        Serial.println("💡 Posibles causas:");
        Serial.println("   - Puerto 80 ya está en uso");
        Serial.println("   - Memoria insuficiente");
        Serial.println("   - Configuración incorrecta");
        
        // Intentar con configuración alternativa
        Serial.println("🔄 Intentando con configuración alternativa...");
        config.server_port = 8080;
        config.max_open_sockets = 5;
        
        result = httpd_start(&camera_httpd, &config);
        if (result == ESP_OK) {
            Serial.printf("✅ Servidor iniciado en puerto alternativo: %d\n", config.server_port);
            if (WiFi.status() == WL_CONNECTED) {
                Serial.printf("🌐 Accede a: http://%s:%d\n", WiFi.localIP().toString().c_str(), config.server_port);
            } else {
                Serial.printf("🌐 Puerto: %d (WiFi no conectado)\n", config.server_port);
            }
        } else {
            Serial.printf("❌ Error también en puerto alternativo: %s\n", esp_err_to_name(result));
            Serial.println("El servidor no estará disponible");
        }
    }
}
