#include "GrblStreamer.h"
#include <HardwareSerial.h>

// =====================================================================================
// ==================== GrblStreamer::GrblStreamer() ===================================
// =====================================================================================
// ==== Propósito: inicializar Serial2 para comunicación con Arduino/GRBL.          ====
// ==== Entradas:                                                                   ====
// ====   - rxPin, txPin: pines RX/TX                                               ====
// ====   - baudRate: velocidad de comunicación                                     ====
// ==== Salidas: Serial2 configurado en los pines indicados.                        ====
// =====================================================================================
GrblStreamer::GrblStreamer(int rxPin, int txPin, long baudRate) {
    // Inicializar Serial2 para comunicación con Arduino Mega
    Serial2.begin(baudRate, SERIAL_8N1, rxPin, txPin);
    
    Serial.print("Serial2 inicializado en pines RX:");
    Serial.print(rxPin);
    Serial.print(" TX:");
    Serial.print(txPin);
    Serial.print(" Baud:");
    Serial.println(baudRate);
}

// =====================================================================================
// ============= void GrblStreamer::flushStartup(unsigned long) ========================
// =====================================================================================
// ==== Propósito: consumir e imprimir mensajes iniciales de GRBL durante window_ms.====
// ==== Entradas:                                                                   ====
// ====   - window_ms: tiempo en milisegundos para leer buffer inicial              ====
// ==== Salidas: imprime en Serial los mensajes leídos.                             ====
// =====================================================================================
void GrblStreamer::flushStartup(unsigned long window_ms) {
    unsigned long start = millis();
    String line = "";
    
    Serial.println("Limpiando buffer de inicio de GRBL...");
    
    while (millis() - start < window_ms) {
        while (Serial2.available()) {
            char c = (char)Serial2.read();
            if (c == '\n' || c == '\r') {
                line.trim();
                if (line.length()) {
                    Serial.printf("[GRBL-boot] %s\n", line.c_str());
                }
                line = "";
            } else {
                line += c;
            }
        }
        delay(2);
    }
    Serial.println("Buffer de GRBL limpiado");
}

// =====================================================================================
// ================ bool GrblStreamer::waitForOk(unsigned long) ========================
// =====================================================================================
// ==== Propósito: esperar respuesta "ok" de GRBL dentro de un timeout.             ====
// ==== Entradas:                                                                   ====
// ====   - timeout_ms: tiempo máximo de espera en milisegundos                     ====
// ==== Salidas: true si se recibe "ok", false en timeout o error/ALARM.            ====
// =====================================================================================
bool GrblStreamer::waitForOk(unsigned long timeout_ms) {
    String resp = "";
    unsigned long start = millis();

    while (millis() - start < timeout_ms) {
        while (Serial2.available()) {
            char c = (char)Serial2.read();
            resp += c;

            if (c == '\n' || c == '\r') {
                if (resp.length() == 0) continue;

                String line = resp;
                line.trim();
                resp = "";

                if (line.length() == 0) continue;

                Serial.printf("[GRBL] %s\n", line.c_str());

                // ÉXITO - GRBL responde "ok"
                if (line.indexOf("ok") >= 0) {
                    return true;
                }

                // ERROR o ALARMA
                if (line.startsWith("ALARM:") || line.startsWith("error")) {
                    Serial.println("GRBL respondió con una alarma / error");
                    return false;
                }
            }
        }
        delay(2);
    }

    Serial.println("Timeout esperando respuesta de GRBL");
    return false;
}

// =====================================================================================
// ========= bool GrblStreamer::streamGCodeLines(const std::vector<String>&) ===========
// =====================================================================================
// ==== Propósito: enviar vector de líneas de G-code a GRBL, esperando "ok" por línea.==
// ==== Entradas:                                                                   ====
// ====   - lines: vector de String con cada línea de G-code                        ====
// ==== Salidas: true si todas las líneas reciben "ok", false si hay fallo.         ====
// =====================================================================================
bool GrblStreamer::streamGCodeLines(const std::vector<String>& lines) {
    for (size_t i = 0; i < lines.size(); ++i) {
        String ln = lines[i];
        ln.trim();
        
        // Saltar líneas vacías o comentarios
        if (ln.length() == 0) continue;
        if (ln.startsWith(";") || ln.startsWith("(")) continue;

        Serial.printf(">> Enviando a GRBL: %s\n", ln.c_str());
        Serial2.println(ln);

        // Esperar confirmación "ok" de GRBL
        if (!waitForOk(10000)) { // Timeout de 10 segundos
            Serial.println("Error: No se recibió 'ok' del GRBL");
            return false;
        }
        delay(50); // Pequeña pausa entre comandos
    }
    return true;
}

// =====================================================================================
// ============== bool GrblStreamer::enviarGCode(const String&) ========================
// =====================================================================================
// ==== Propósito: desbloquear (si procede) y enviar un bloque multilínea de G-code.====
// ==== Entradas:                                                                   ====
// ====   - gcode: String con líneas separadas por '\n'                             ====
// ==== Salidas: true si el envío completo fue exitoso, false si algún bloque falló.====
// =====================================================================================
bool GrblStreamer::enviarGCode(const String& gcode) {
    Serial.println("Procesando G-code para enviar a Arduino...");
    
    // 1. Desbloquear GRBL si está en estado de alarma
    Serial2.println("$X");  // Desbloquear GRBL
    if (!waitForOk(3000)) {
        Serial.println("Advertencia: No se pudo desbloquear GRBL");
    }
    
    // 2. Dividir el G-code en líneas
    std::vector<String> lines;
    int start = 0;
    
    while (start < (int)gcode.length()) {
        int nl = gcode.indexOf('\n', start);
        if (nl == -1) nl = gcode.length();
        String line = gcode.substring(start, nl);
        if (line.endsWith("\r")) line = line.substring(0, line.length() - 1);
        lines.push_back(line);
        start = nl + 1;
    }
    
    // 3. Enviar líneas una por una
    bool success = streamGCodeLines(lines);
    
    if (success) {
        Serial.println("✓ G-code enviado exitosamente a Arduino");
        return true;
    } else {
        Serial.println("✗ Error enviando G-code a Arduino");
        return false;
    }
}

// =====================================================================================
// ================== String GrblStreamer::getGrblStatus() =============================
// =====================================================================================
// ==== Propósito: solicitar estado de GRBL con '?' y leer la respuesta.            ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: String con la respuesta (puede contener saltos de línea).          ====
// =====================================================================================
String GrblStreamer::getGrblStatus() {
    Serial2.println("?");  // Comando de estado de GRBL
    
    String status = "";
    unsigned long start = millis();
    
    while (millis() - start < 1000) {
        while (Serial2.available()) {
            char c = (char)Serial2.read();
            status += c;
            if (c == '\n') break;
        }
        if (status.length() > 0) break;
        delay(10);
    }
    
    return status;
}

// =====================================================================================
// ==================== void GrblStreamer::inicializar() ===============================
// =====================================================================================
// ==== Propósito: preparar la interfaz Serial2 y limpiar mensajes iniciales del GRBL.==
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: stream listo para enviar comandos.                                 ====
// =====================================================================================
void GrblStreamer::inicializar() {
    Serial.println("Inicializando interfaz GRBL (Serial2)...");
    // Limpiar mensajes iniciales del GRBL
    flushStartup(800);
    Serial.println("GRBL inicializado");
}