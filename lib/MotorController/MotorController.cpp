// ==============================================
// ============= Ecabezados =====================
// ==============================================
#include "MotorController.h"
#include <SPIFFS.h>
#include <WebServer.h>

// =====================================================================================
// ==================== MotorController::MotorController() =============================
// =====================================================================================
// ==== Propósito: Constructor de la clase.                                         ====
// ==== Entradas:                                                                   ====
// ====   - r_en, l_en: pines EN del driver (digital)                               ====
// ====   - r_pwm, l_pwm: pines PWM para control de velocidad/dirección             ====
// ====   - fin_carrera: pin del sensor fin de carrera                              ====
// ==== Salidas: instancia creada (no configura hardware hasta `inicializar()`).    ====
// =====================================================================================
MotorController::MotorController(int r_en, int l_en, int r_pwm, int l_pwm, int fin_carrera)
    : pinR_EN(r_en), pinL_EN(l_en), pinR_PWM(r_pwm), pinL_PWM(l_pwm), pinFinCarrera(fin_carrera) {
}

// =====================================================================================
// ==================== void MotorController::inicializar() ============================
// =====================================================================================
// ==== Propósito: configurar pines y dejar el motor en estado seguro (apagado).    ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: pines configurados y estado interno inicializado                   ====
// ==== Notas: debe llamarse desde `setup()` una vez.                               ====
// =====================================================================================
void MotorController::inicializar() {
    // Configurar pines
    pinMode(pinR_EN, OUTPUT);
    pinMode(pinL_EN, OUTPUT);
    pinMode(pinR_PWM, OUTPUT);
    pinMode(pinL_PWM, OUTPUT);
    pinMode(pinFinCarrera, INPUT_PULLUP);
    
    // Estado inicial
    apagarMotor();
    
    Serial.println("✓ MotorController inicializado");
    Serial.printf("  Pines: EN[%d,%d] PWM[%d,%d] FinCarrera:%d\n", 
                  pinR_EN, pinL_EN, pinR_PWM, pinL_PWM, pinFinCarrera);

    // Inicializar estado del fin de carrera
    lastFinRaw = digitalRead(pinFinCarrera);
    lastFinChangeTime = millis();
}

// =====================================================================================
// ==================== void MotorController::actualizar() =============================  
// =====================================================================================
// ==== Propósito: lógica periódica de seguridad (debe llamarse desde loop()).      ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: puede detener el motor si el fin de carrera permanece estable      ====
// =====================================================================================
void MotorController::actualizar() {
    // Comprobación de seguridad: detención solo si el fin de carrera permanece
    // estable (LOW) durante un período de debounce para evitar paradas por ruido.
    int raw = digitalRead(pinFinCarrera);

    if (raw != lastFinRaw) {
        // Cambio en el pin -> actualizar tiempo
        lastFinChangeTime = millis();
        lastFinRaw = raw;
    }

    if (motorActivo && raw == LOW) {
        if (millis() - lastFinChangeTime >= FIN_DEBOUNCE_MS) {
            apagarMotor();
            motorActivo = false;
            Serial.println("Motor detenido por fin de carrera (protección estable)");
        }
        return;
    }
}

// =====================================================================================
// ==================== void MotorController::iniciarSecuencia() =======================
// =====================================================================================
// ==== Propósito: arrancar el motor para la secuencia automática.                  ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: activa EN/PWM para avanzar y marca `motorActivo`.                  ====
// =====================================================================================
void MotorController::iniciarSecuencia() {
    if (motorActivo) {
        Serial.println("Motor ya activo");
        return;
    }
    
    controlarMotor(true, velocidad);
    motorActivo = true;
    direccionAdelante = true;
    
    Serial.println("Motor iniciado para secuencia");
}

// =====================================================================================
// ==================== void MotorController::detener() ================================
// =====================================================================================
// ==== Propósito: asegurar que el motor quede totalmente apagado.                  ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: corta EN/PWM (hardware) y limpia la bandera interna `motorActivo`. ====
// ==== Notas: idempotente — puede llamarse varias veces.                           ====
// =====================================================================================
void MotorController::detener() {
    // Siempre apagar el motor en hardware aunque la bandera interna diga lo contrario.
    apagarMotor();
    motorActivo = false;
    Serial.println("Motor detenido (comando)");
}

// =====================================================================================
// ==================== void MotorController::avanzar() ================================
// =====================================================================================
// ==== Propósito: mover motor hacia adelante (manual).                             ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: activa EN/PWM en sentido adelante y marca `motorActivo`.           ====
// =====================================================================================
void MotorController::avanzar() {
    controlarMotor(true, velocidad);
    motorActivo = true;
    direccionAdelante = true;
    Serial.println("Avanzando");
}

// =====================================================================================
// ==================== void MotorController::retroceder() =============================
// =====================================================================================
// ==== Propósito: mover motor hacia atrás (manual).                                ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: activa EN/PWM en sentido inverso y marca `motorActivo`.            ====
// =====================================================================================
void MotorController::retroceder() {
    controlarMotor(false, velocidad);
    motorActivo = true;
    direccionAdelante = false;
    Serial.println("Retrocediendo");
}

// =====================================================================================
// ==================== bool MotorController::finCarreraActivado() =====================
// =====================================================================================
// ==== Propósito: consulta rápida si el sensor está activado.                      ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: true si el pin está en LOW (activado con INPUT_PULLUP).            ====
// =====================================================================================
bool MotorController::finCarreraActivado() {
    // Retornar el estado actual del fin de carrera (LOW = activado con INPUT_PULLUP)
    return digitalRead(pinFinCarrera) == LOW;
}

// =====================================================================================
// ==================== int MotorController::leerFinCarreraRaw() =======================
// =====================================================================================
// ==== Propósito: obtener la lectura digital cruda del pin del fin de carrera.     ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: HIGH o LOW (valor directo de digitalRead).                         ====
// =====================================================================================
int MotorController::leerFinCarreraRaw() {
    // Retorna el valor tal cual del pin (HIGH o LOW). LOW = activado con INPUT_PULLUP
    return digitalRead(pinFinCarrera);
}

// =====================================================================================
// ==================== bool MotorController::motorEnMovimiento() =====================
// =====================================================================================
// ==== Propósito: indicar si el controlador considera que el motor está activo.    ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: true/false basado en la bandera interna `motorActivo`.             ====
// =====================================================================================
bool MotorController::motorEnMovimiento() {
    return motorActivo;
}

// =====================================================================================
// ==================== String MotorController::obtenerEstado() ========================
// =====================================================================================
// ==== Propósito: construir una cadena legible con el estado actual del motor.     ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: String con información para logging/UI.                            ====
// =====================================================================================
String MotorController::obtenerEstado() {
    String estado = motorActivo ? "ACTIVO" : "INACTIVO";
    estado += " | Dirección: " + String(direccionAdelante ? "ADELANTE" : "ATRÁS");
    // Mostrar el estado crudo del sensor para la UI
    int raw = leerFinCarreraRaw();
    estado += " | Fin Carrera: " + String(raw == LOW ? "ACTIVADO" : "NORMAL");
    return estado;
}

// =====================================================================================
// ==================== void MotorController::controlarMotor(...) ======================
// =====================================================================================
// ==== Propósito: aplicar señales EN/PWM para mover el motor en la dirección dada. ====
// ==== Entradas:                                                                   ====
// ====   - adelante: bool (true = adelante, false = atrás)                         ====
// ====   - vel: int (valor PWM a aplicar)                                          ====
// ==== Salidas: EN y PWM aplicados al driver.                                      ====
// =====================================================================================
void MotorController::controlarMotor(bool adelante, int vel) {
    digitalWrite(pinR_EN, HIGH);
    digitalWrite(pinL_EN, HIGH);
    
    if (adelante) {
        analogWrite(pinR_PWM, vel);
        analogWrite(pinL_PWM, 0);
    } else {
        analogWrite(pinR_PWM, 0);
        analogWrite(pinL_PWM, vel);
    }
}

// =====================================================================================
// ==================== void MotorController::apagarMotor() ============================
// =====================================================================================
// ==== Propósito: dejar pines EN/PWM en estado seguro (apagado).                   ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: corta cualquier PWM/EN aplicado al driver.                         ====
// =====================================================================================
void MotorController::apagarMotor() {
    digitalWrite(pinR_EN, LOW);
    digitalWrite(pinL_EN, LOW);
    analogWrite(pinR_PWM, 0);
    analogWrite(pinL_PWM, 0);
}