// ==============================================
// ================= Librerias ==================
// ==============================================
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <SPIFFS.h>
#include "config.h"

// ==============================================
// ========== Declaraciones adelantadas =========
// ==============================================
class MotorController;
class GrblStreamer;
class WebServerHandler;

// ==============================================
// =============== Incluir headers ==============
// ==============================================
#include "MotorController.h"
#include "GrblStreamer.h"
#include "WebServerHandler.h"

// ==============================================
// ============= Instancias globales ============
// ==============================================
MotorController motor(PIN_R_EN, PIN_L_EN, PIN_R_PWM, PIN_L_PWM, PIN_FIN_CARRERA);
GrblStreamer grbl(ESP32_RX_PIN, ESP32_TX_PIN);
WebServerHandler webHandler(&motor, &grbl);

// ==============================================
// ==== Variables para secuencia automática =====
// ==============================================
enum EstadoSecuencia {
    INACTIVO,
    ESPERANDO_FIN_CARRERA,
    VERIFICANDO_FIN_CARRERA,
    ENVIANDO_GCODE,
    COMPLETADO,
    ERROR
};

// ==============================================
// ============ Prototipos públicos =============
// ==============================================
void procesarSecuencia();

EstadoSecuencia estadoSecuencia = INACTIVO;
String gcodePendiente = "";
unsigned long tiempoInicioSecuencia = 0;
const unsigned long TIMEOUT_SECUENCIA = 30000;  // 30 segundos máximo
unsigned long tiempoVerificacionFin = 0;
const unsigned long HOLD_FIN_MS = 80;           // tiempo que debe mantenerse el fin de carrera activo (ms)

// ==============================================
// ======== Variables y funciones ISR ===========
// ==============================================
volatile bool finCarreraISRflag = false;
volatile unsigned long finCarreraLastISR = 0;       // tiempo en que se produjo el último ISR
unsigned long finCarreraLastAccepted = 0;           // último ISR aceptado
volatile unsigned long finCarreraLastRawISR = 0;    // para debounce en ISR
unsigned long finCarreraLastIgnoredLog = 0;
// ======== Medición de pulso ===========
volatile unsigned long finPulseStart = 0;
volatile unsigned long finPulseDuration = 0;
volatile bool finPulseValid = false;

// ==============================================
// ========== Configuración anti-ruido ==========
// ==============================================
const unsigned long MIN_ARM_TIME_MS = 200;          // tiempo mínimo después de iniciar motor para aceptar ISR
const unsigned long MIN_INTER_ISR_MS = 200;         // tiempo mínimo entre ISR aceptadas
const unsigned long ISR_DEBOUNCE_MS = 8;            // ignorar rebotes muy rápidos dentro de ISR
const unsigned long MIN_PULSE_ACCEPT_MS = 20;       // aceptar pulsos con esta duración mínima

// =====================================================================================
// ==================== void IRAM_ATTR finCarreraISR() =================================
// =====================================================================================
// ==== Propósito: rutina de servicio de interrupción para detección de fin de carrera.===
// ==== Entradas: ninguna (disparada por cambio en pin de fin de carrera)           ====
// ==== Salidas: establece flags y tiempos para detección de pulsos válidos.        ====
// =====================================================================================
void IRAM_ATTR finCarreraISR() {
    unsigned long now = millis();
    // Debounce rápido dentro de la ISR
    if (now - finCarreraLastRawISR < ISR_DEBOUNCE_MS) return;
    finCarreraLastRawISR = now;

    int state = digitalRead(PIN_FIN_CARRERA);
    if (state == LOW) {
        // inicio de pulso
        finPulseStart = now;
    } else {
        // fin de pulso
        if (finPulseStart != 0) {
            finPulseDuration = now - finPulseStart;
            if (finPulseDuration >= MIN_PULSE_ACCEPT_MS) {
                finPulseValid = true;
            }
            finPulseStart = 0;
        }
    }

    // marcar que hubo evento para procesarlo en loop
    finCarreraLastISR = now;
    finCarreraISRflag = true;
}

// =====================================================================================
// ============================ void setup() ===========================================
// =====================================================================================
// ==== Propósito: inicializar todos los componentes del sistema.                    ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: sistema completamente inicializado y listo para operar.            ====
// =====================================================================================
void setup() {
    Serial.begin(115200);
    delay(2000);
    
    Serial.println("\n" + String(60, '='));
    Serial.println("        CNC ESP32 - SISTEMA AUTOMÁTICO");
    Serial.println(String(60, '='));

    // 1. Inicializar SPIFFS
    Serial.println("\n[1/4] Inicializando sistema de archivos...");
    if (!SPIFFS.begin(true)) {
        Serial.println("ERROR: No se pudo montar SPIFFS");
        while (1) delay(1000);
    }
    Serial.println("✓ SPIFFS listo");

    // 2. Inicializar comunicación CNC
    Serial.println("\n[2/4] Configurando comunicación CNC...");
    grbl.inicializar();
    
    // 3. Inicializar motor
    Serial.println("\n[3/4] Inicializando sistema motor...");
    motor.inicializar();

    // 4. Configurar WiFi y servidor web
    Serial.println("\n[4/4] Iniciando servidor web...");
    WiFi.softAP(SSID, PASSWORD);
    IPAddress ip = WiFi.softAPIP();
    
    webHandler.inicializar();

    // Configurar ISR para fin de carrera (detección de pulso corto)
    pinMode(PIN_FIN_CARRERA, INPUT_PULLUP); // asegurar modo
    // Usar CHANGE para medir anchura de pulso (FALLING/RISING)
    attachInterrupt(digitalPinToInterrupt(PIN_FIN_CARRERA), finCarreraISR, CHANGE);
    
    Serial.println("\n" + String(60, '-'));
    Serial.println("SISTEMA LISTO");
    Serial.println("WiFi: " + String(SSID));
    Serial.println("IP:   " + ip.toString());
    Serial.println(String(60, '='));
}

// =====================================================================================
// ============================ void loop() ============================================
// =====================================================================================
// ==== Propósito: bucle principal del sistema.                                     ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: procesamiento continuo de peticiones web, secuencias y estado.     ====
// =====================================================================================
void loop() {
    // 1. Manejar peticiones web
    webHandler.manejarCliente();
    
    // 2. Procesar secuencia automática si está activa
    procesarSecuencia();
    
    // 3. Actualizar estado del motor
    motor.actualizar();
    
    delay(10);
}

// =====================================================================================
// ==================== void procesarSecuencia() ======================================
// =====================================================================================
// ==== Propósito: manejar la máquina de estados de la secuencia automática.        ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: controla el flujo completo de detección y envío de G-code.         ====
// =====================================================================================
void procesarSecuencia() {
    if (estadoSecuencia == INACTIVO) return;
    
    // Verificar timeout
    if (millis() - tiempoInicioSecuencia > TIMEOUT_SECUENCIA) {
        Serial.println("TIMEOUT: Secuencia cancelada (30s)");
        estadoSecuencia = INACTIVO;
        motor.detener();
        return;
    }
    
    switch (estadoSecuencia) {
        case ESPERANDO_FIN_CARRERA:
            // Si ISR detectó un pulso corto, procesarlo con filtros anti-ruido
            if (finCarreraISRflag) {
                // consumir bandera localmente
                finCarreraISRflag = false;
                unsigned long now = millis();
                // No aceptar ISR inmediatamente después de iniciar motor
                if (now - tiempoInicioSecuencia < MIN_ARM_TIME_MS) {
                    if (millis() - finCarreraLastIgnoredLog > 1000) {
                        Serial.println("ISR ignorado: demasiado pronto después de iniciar motor");
                        finCarreraLastIgnoredLog = millis();
                    }
                } else if (now - finCarreraLastAccepted < MIN_INTER_ISR_MS) {
                    if (millis() - finCarreraLastIgnoredLog > 1000) {
                        Serial.println("ISR ignorado: repetido demasiado rápido");
                        finCarreraLastIgnoredLog = millis();
                    }
                } else {
                    // Si el pulso fue medido como válido por duración, aceptar inmediatamente
                    if (finPulseValid) {
                        finPulseValid = false; // consumir
                        finCarreraLastAccepted = now;
                        Serial.println("Fin de carrera detectado por ISR (pulso válido)");
                        Serial.println("Deteniendo motor (pulso) y preparando envío de G-code...");
                        motor.detener();
                        delay(150);
                        estadoSecuencia = ENVIANDO_GCODE;
                        tiempoInicioSecuencia = millis();
                        // limpiar bandera
                        finCarreraISRflag = false;
                        break;
                    } else {
                        // Aceptar el pulso corto como activación válida pero verificar estabilidad
                        finCarreraLastAccepted = now;
                        Serial.println("Fin de carrera detectado por ISR (pulso corto aceptado)");
                        Serial.println("Iniciando verificación del fin de carrera (no se detiene aún)");
                        // No detener motor inmediatamente: pasar a VERIFICANDO_FIN_CARRERA
                        tiempoVerificacionFin = millis();
                        estadoSecuencia = VERIFICANDO_FIN_CARRERA;
                        break;
                    }
                }
            }

            // Primer contacto por lectura directa: iniciar verificación de estabilidad
            if (motor.finCarreraActivado()) {
                Serial.println("Fin de carrera - posible activación, verificando estabilidad...");
                tiempoVerificacionFin = millis();
                estadoSecuencia = VERIFICANDO_FIN_CARRERA;
            }
            break;

            case VERIFICANDO_FIN_CARRERA:
                // Comprobar que el sensor permanezca activado durante HOLD_FIN_MS
                {
                    int raw = motor.leerFinCarreraRaw();
                    Serial.printf("Verificando fin: lectura cruda=%d elapsed=%lums\n", raw, millis() - tiempoVerificacionFin);
                    // RAW: LOW = activado cuando se usa INPUT_PULLUP
                        if (raw == LOW) {
                            if (millis() - tiempoVerificacionFin >= HOLD_FIN_MS) {
                                Serial.println("Fin de carrera verificado (estable)");
                                // Detener motor ahora que la activación fue verificada
                                Serial.println("Deteniendo motor (confirmado)");
                                motor.detener();
                                delay(150);

                                Serial.println("Motor confirmado detenido, preparando envío de G-code...");
                                estadoSecuencia = ENVIANDO_GCODE;
                                tiempoInicioSecuencia = millis();
                            }
                        } else {
                            // Lectura perdida, volver a esperar
                            Serial.println("Fin de carrera no mantenido, regresando a ESPERANDO_FIN_CARRERA");
                            estadoSecuencia = ESPERANDO_FIN_CARRERA;
                        }
                }
            break;
            
        case ENVIANDO_GCODE:
            // Enviar G-code al CNC
            if (gcodePendiente.length() > 0) {
                Serial.println("Enviando G-code al CNC...");
                
                if (grbl.enviarGCode(gcodePendiente)) {
                    Serial.println("G-code enviado exitosamente");
                    estadoSecuencia = COMPLETADO;
                } else {
                    Serial.println("Error enviando G-code");
                    estadoSecuencia = ERROR;
                }
                
                gcodePendiente = "";
            }
            break;
            
        case COMPLETADO:
            // Secuencia completada, esperar 2 segundos y resetear
            if (millis() - tiempoInicioSecuencia > 2000) {
                Serial.println("Secuencia completada");
                estadoSecuencia = INACTIVO;
            }
            break;
            
        case ERROR:
            // Estado de error, esperar y resetear
            if (millis() - tiempoInicioSecuencia > 3000) {
                Serial.println("Reiniciando después de error");
                estadoSecuencia = INACTIVO;
            }
            break;
    }
}

// =====================================================================================
// ============== void iniciarSecuenciaGCode(const String&) ===========================
// =====================================================================================
// ==== Propósito: iniciar una nueva secuencia automática con G-code especificado.  ====
// ==== Entradas:                                                                   ====
// ====   - gcode: String con el código G a ejecutar                                ====
// ==== Salidas: activa motor y prepara sistema para detección de fin de carrera.   ====
// =====================================================================================
void iniciarSecuenciaGCode(const String& gcode) {
    if (estadoSecuencia != INACTIVO) {
        Serial.println("Ya hay una secuencia en progreso");
        return;
    }
    
    Serial.println("\n" + String(50, '='));
    Serial.println("INICIANDO SECUENCIA G-CODE");
    Serial.println(String(50, '='));
    
    // Guardar G-code y activar motor
    gcodePendiente = gcode;
    estadoSecuencia = ESPERANDO_FIN_CARRERA;
    tiempoInicioSecuencia = millis();
    
    // Activar motor
    motor.iniciarSecuencia();
    
    Serial.println("1. Motor activado");
    Serial.println("2. Esperando fin de carrera...");
}

// =====================================================================================
// ======================= bool secuenciaEnProgreso() ==================================
// =====================================================================================
// ==== Propósito: verificar si hay una secuencia automática en ejecución.          ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: true si hay secuencia activa, false en caso contrario.             ====
// =====================================================================================
bool secuenciaEnProgreso() {
    return estadoSecuencia != INACTIVO;
}

// =====================================================================================
// ========================= void cancelarSecuencia() ==================================
// =====================================================================================
// ==== Propósito: cancelar cualquier secuencia automática en progreso.             ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: detiene motor y reinicia estado de secuencia.                      ====
// =====================================================================================
void cancelarSecuencia() {
    Serial.println("Secuencia cancelada por usuario");
    estadoSecuencia = INACTIVO;
    motor.detener();
    gcodePendiente = "";
}