#ifndef GRBLSTREAMER_H
#define GRBLSTREAMER_H

#include <Arduino.h>
#include <vector>

// =====================================================================================
// ============================ CLASE GrblStreamer ====================================
// =====================================================================================
// ==== Descripción:                                                               ====
// ====   Encapsula la comunicación serie con Arduino/GRBL a través de Serial2.    ====
// ====   Proporciona métodos para inicializar la interfaz, limpiar mensajes de    ====
// ====   arranque, esperar respuestas "ok" de GRBL y enviar bloques de G-code     ====
// ====   línea a línea de forma segura y controlada.                              ====
// ====                                                                             ====
// ==== Características principales:                                                ====
// ====   - Comunicación serie bidireccional con GRBL                              ====
// ====   - Sistema de espera de confirmación "ok"                                 ====
// ====   - Limpieza automática de buffer inicial                                  ====
// ====   - Envío seguro línea por línea                                           ====
// ====   - Desbloqueo automático en caso de alarma                                ====
// ====                                                                             ====
// ==== Notas de uso:                                                               ====
// ====   - Llamar inicializar() después del constructor                           ====
// ====   - GRBL debe estar configurado con los mismos baudios                     ====
// ====   - Cada línea enviada espera confirmación "ok"                            ====
// =====================================================================================

class GrblStreamer {
public:
    // =================================================================================
    // ================== GrblStreamer::GrblStreamer() [Constructor] ===================
    // =================================================================================
    // ==== Propósito: crear instancia configurada para comunicación Serial2.       ====
    // ==== Entradas:                                                               ====
    // ====   - rxPin: pin RX para Serial2                                          ====
    // ====   - txPin: pin TX para Serial2                                          ====
    // ====   - baudRate: velocidad de comunicación (por defecto 115200)            ====
    // ==== Salidas: objeto configurado pero no inicializado.                       ====
    // =================================================================================
    GrblStreamer(int rxPin, int txPin, long baudRate = 115200);
    
    // =================================================================================
    // ==================== void GrblStreamer::inicializar() ===========================
    // =================================================================================
    // ==== Propósito: preparar interfaz Serial2 y limpiar buffer inicial de GRBL.  ====
    // ==== Entradas: ninguna                                                       ====
    // ==== Salidas: interfaz lista para enviar comandos.                           ====
    // =================================================================================
    void inicializar();
    
    // =================================================================================
    // ========= void GrblStreamer::flushStartup(unsigned long) ========================
    // =================================================================================
    // ==== Propósito: consumir e imprimir mensajes iniciales de GRBL.              ====
    // ==== Entradas:                                                               ====
    // ====   - window_ms: tiempo en ms para leer buffer (por defecto 1000)         ====
    // ==== Salidas: buffer Serial2 limpiado y mensajes mostrados en consola.       ====
    // =================================================================================
    void flushStartup(unsigned long window_ms = 1000);
    
    // =================================================================================
    // ============= bool GrblStreamer::waitForOk(unsigned long) =======================
    // =================================================================================
    // ==== Propósito: esperar respuesta "ok" de GRBL con timeout controlado.       ====
    // ==== Entradas:                                                               ====
    // ====   - timeout_ms: tiempo máximo de espera en milisegundos                 ====
    // ==== Salidas: true si se recibe "ok", false en timeout o error/ALARM.        ====
    // =================================================================================
    bool waitForOk(unsigned long timeout_ms);
    
    // =================================================================================
    // == bool GrblStreamer::streamGCodeLines(const std::vector<String>&) ==============
    // =================================================================================
    // ==== Propósito: enviar múltiples líneas de G-code una por una con confirmación.==
    // ==== Entradas:                                                               ====
    // ====   - lines: vector de String con líneas de G-code                        ====
    // ==== Salidas: true si todas las líneas reciben "ok", false si alguna falla.  ====
    // =================================================================================
    bool streamGCodeLines(const std::vector<String>& lines);
    
    // =================================================================================
    // ============ bool GrblStreamer::enviarGCode(const String&) ======================
    // =================================================================================
    // ==== Propósito: procesar y enviar un bloque completo de G-code a GRBL.       ====
    // ==== Entradas:                                                               ====
    // ====   - gcode: String con G-code (puede contener múltiples líneas)          ====
    // ==== Salidas: true si todo el envío fue exitoso, false si hubo error.        ====
    // =================================================================================
    bool enviarGCode(const String& gcode);
    
    // =================================================================================
    // ================ String GrblStreamer::getGrblStatus() ===========================
    // =================================================================================
    // ==== Propósito: solicitar y obtener el estado actual de GRBL.                ====
    // ==== Entradas: ninguna                                                       ====
    // ==== Salidas: String con respuesta de GRBL (puede contener saltos de línea). ====
    // =================================================================================
    String getGrblStatus();
    
private:
    // Nota: Esta clase utiliza Serial2 directamente y no necesita
    // almacenar variables de instancia específicas.
    // La configuración de pines y baudrate se maneja directamente
    // en la inicialización de Serial2.
};

#endif // GRBLSTREAMER_H