#ifndef MOTORCONTROLLER_H
#define MOTORCONTROLLER_H

#include <Arduino.h>

// =====================================================================================
// ============================ CLASE MotorController ==================================
// =====================================================================================
// ==== Descripción:                                                               =====
// ====   Controla el motor (IBT) y lee el sensor fin de carrera.                  =====
// ====   Proporciona métodos para iniciar/detener/mover el motor y consultar      =====
// ====   el estado del sensor fin de carrera en formato booleano y lectura cruda. =====
// ====                                                                            =====
// ==== Características principales:                                               =====
// ====   - Configuración INPUT_PULLUP para sensor fin de carrera                  =====
// ====   - LOW = sensor activado                                                  =====
// ====   - Lógica de seguridad con debounce                                       =====
// ====   - Métodos no bloqueantes                                                 =====
// ====                                                                            =====
// ==== Notas de uso:                                                              =====
// ====   - Llamar inicializar() en setup()                                        =====
// ====   - Llamar actualizar() periódicamente en loop()                           =====
// =====================================================================================

class MotorController {
public:
    // =================================================================================
    // ================ MotorController::MotorController() [Constructor] ===============
    // =================================================================================
    // ==== Propósito: crear instancia con configuración de pines.                 =====
    // ==== Entradas:                                                              =====
    // ====   - pinR_EN, pinL_EN: pines EN del driver                              =====
    // ====   - pinR_PWM, pinL_PWM: pines PWM para control de velocidad/dirección  =====
    // ====   - pinFinCarrera: pin del sensor fin de carrera                       =====
    // ==== Salidas: instancia configurada (hardware no inicializado).             =====
    // =================================================================================
    MotorController(int pinR_EN, int pinL_EN, int pinR_PWM, int pinL_PWM, int pinFinCarrera);
    
    // =================================================================================
    // =================== void MotorController::inicializar() =========================
    // =================================================================================
    // ==== Propósito: configurar pines y estado inicial del hardware.             =====
    // ==== Entradas: ninguna                                                      =====
    // ==== Salidas: pines configurados y motor en estado seguro.                  =====
    // ==== Notas: debe llamarse una vez en setup().                               =====
    // =================================================================================
    void inicializar();
    
    // =================================================================================
    // ==================== void MotorController::actualizar() =========================
    // =================================================================================
    // ==== Propósito: ejecutar lógica periódica de seguridad y estado.            =====
    // ==== Entradas: ninguna                                                      =====
    // ==== Salidas: aplica protección fin de carrera y mantiene estado interno.   =====
    // ==== Notas: llamar periódicamente desde loop().                             =====
    // =================================================================================
    void actualizar();
    
    // =================================================================================
    // =============== void MotorController::iniciarSecuencia() ========================
    // =================================================================================
    // ==== Propósito: arrancar motor para secuencia automática.                   =====
    // ==== Entradas: ninguna                                                      =====
    // ==== Salidas: motor activado en dirección adelante.                         =====
    // =================================================================================
    void iniciarSecuencia();
    
    // =================================================================================
    // ==================== void MotorController::detener() ============================
    // =================================================================================
    // ==== Propósito: detener motor inmediatamente (hardware).                    =====
    // ==== Entradas: ninguna                                                      =====
    // ==== Salidas: motor completamente apagado.                                  =====
    // ==== Notas: método idempotente - seguro para llamadas múltiples.            =====
    // =================================================================================
    void detener();
    
    // =================================================================================
    // ==================== void MotorController::avanzar() ============================
    // =================================================================================
    // ==== Propósito: mover motor hacia adelante (control manual).                =====
    // ==== Entradas: ninguna                                                      =====
    // ==== Salidas: motor activado en dirección adelante.                         =====
    // =================================================================================
    void avanzar();
    
    // =================================================================================
    // =================== void MotorController::retroceder() ==========================
    // =================================================================================
    // ==== Propósito: mover motor hacia atrás (control manual).                   =====
    // ==== Entradas: ninguna                                                      =====
    // ==== Salidas: motor activado en dirección atrás.                            =====
    // =================================================================================
    void retroceder();
    
    // =================================================================================
    // =============== bool MotorController::finCarreraActivado() ======================
    // =================================================================================
    // ==== Propósito: consultar estado del sensor fin de carrera.                  ====
    // ==== Entradas: ninguna                                                       ====
    // ==== Salidas: true si sensor activado (LOW con INPUT_PULLUP).                ====
    // =================================================================================
    bool finCarreraActivado();
    
    // =================================================================================
    // =============== bool MotorController::motorEnMovimiento() =======================
    // =================================================================================
    // ==== Propósito: verificar si el motor está activo.                           ====
    // ==== Entradas: ninguna                                                       ====
    // ==== Salidas: true si motorActivo = true.                                    ====
    // =================================================================================
    bool motorEnMovimiento();
    
    // =================================================================================
    // =============== int MotorController::leerFinCarreraRaw() ========================
    // =================================================================================
    // ==== Propósito: obtener lectura digital cruda del sensor.                    ====
    // ==== Entradas: ninguna                                                       ====
    // ==== Salidas: HIGH o LOW (valor directo de digitalRead).                     ====
    // =================================================================================
    int leerFinCarreraRaw();
    
    // =================================================================================
    // =============== String MotorController::obtenerEstado() =========================
    // =================================================================================
    // ==== Propósito: generar descripción textual del estado actual.               ====
    // ==== Entradas: ninguna                                                       ====
    // ==== Salidas: String con información para logging/UI.                        ====
    // =================================================================================
    String obtenerEstado();

private:
    // Variables de configuración de pines
    int pinR_EN;        // Pin EN derecho
    int pinL_EN;        // Pin EN izquierdo
    int pinR_PWM;       // Pin PWM derecho
    int pinL_PWM;       // Pin PWM izquierdo
    int pinFinCarrera;  // Pin sensor fin de carrera
    
    // Estado interno del motor
    bool motorActivo = false;          // Indica si el motor está activo
    bool direccionAdelante = true;     // Dirección actual (true=adelante)
    int velocidad = 150;               // Velocidad PWM (0-255)
    
    // Control de debounce para fin de carrera
    int lastFinRaw = HIGH;                         // Última lectura estable
    unsigned long lastFinChangeTime = 0;           // Tiempo del último cambio
    const unsigned long FIN_DEBOUNCE_MS = 80;      // Tiempo mínimo estable para detección
    
    // =================================================================================
    // ==== void MotorController::controlarMotor(adelante, velocidad) [PRIVADO] ========
    // =================================================================================
    // ==== Propósito: aplicar señales EN/PWM al driver del motor.                 =====
    // ==== Entradas:                                                              =====
    // ====   - adelante: dirección (true=adelante, false=atrás)                   =====
    // ====   - velocidad: valor PWM (0-255)                                       =====
    // ==== Salidas: señales aplicadas al hardware.                                =====
    // =================================================================================
    void controlarMotor(bool adelante, int velocidad);
    
    // =================================================================================
    // ==== void MotorController::apagarMotor() [PRIVADO] ==============================
    // =================================================================================
    // ==== Propósito: desactivar completamente las salidas al motor.               ====
    // ==== Entradas: ninguna                                                       ====
    // ==== Salidas: motor en estado seguro (apagado).                              ====
    // =================================================================================
    void apagarMotor();
};

#endif // MOTORCONTROLLER_H