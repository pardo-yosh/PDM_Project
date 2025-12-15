#ifndef CONFIG_H
#define CONFIG_H

// ======================================
// ====== Configuración del WiFi ========
// ======================================
const char* SSID = "CAJAS";
const char* PASSWORD = "12345678";

// ======================================
// ===== Pines Serial para GRBL =========
// ====================================== 
const int ESP32_RX_PIN = 16;
const int ESP32_TX_PIN = 17;

// ======================================
// ======= Configuración del motor ======
// ======================================
const int PIN_R_EN = 4;
const int PIN_L_EN = 5;
const int PIN_R_PWM = 18;
const int PIN_L_PWM = 19;
const int PIN_FIN_CARRERA = 23;

// ======================================
// ===== Configuraciones del motor ======
// ======================================
const int VELOCIDAD_DEFAULT = 150;
const unsigned long TIEMPO_COMANDO_C = 5000; // 5 segundos

#endif