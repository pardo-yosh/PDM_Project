#include "WebServerHandler.h"
#include <Arduino.h>
#include <WebServer.h>
#include <SPIFFS.h>

// =====================================================================================
// ================ WebServerHandler::WebServerHandler() [Constructor] =================
// =====================================================================================
// ==== Propósito: inicializa controlador de motor y streamer GRBL, crea servidor.  ====
// ==== Entradas:                                                                   ====
// ====   - motor: puntero a controlador de motor                                   ====
// ====   - grbl: puntero a streamer GRBL                                           ====
// ==== Salidas: instancia de WebServerHandler lista para usar.                     ====
// =====================================================================================
WebServerHandler::WebServerHandler(MotorController* motor, GrblStreamer* grbl)
    : motorController(motor), grblStreamer(grbl), server(80) {
}

// =====================================================================================
// ================ Prototipo de la función definida en el archivo principal ===========
// =====================================================================================
extern void iniciarSecuenciaGCode(const String& gcode);

// =====================================================================================
// ================== Prototipo para cancelar secuencia ================================
// =====================================================================================
extern void cancelarSecuencia();

// =====================================================================================
// ==================== void WebServerHandler::begin() =================================
// =====================================================================================
// ==== Propósito: configurar rutas HTTP y arrancar el servidor.                    ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: servidor HTTP escuchando en puerto 80.                             ====
// ==== Notas: llamar desde setup() después de inicializar WiFi.                    ====
// =====================================================================================
void WebServerHandler::begin() {
    Serial.println("Configurando rutas HTTP...");
    setupRoutes();
    server.begin();
    Serial.println("Servidor HTTP iniciado en puerto 80");
}

// =====================================================================================
// ==================== void WebServerHandler::inicializar() ===========================
// =====================================================================================
// ==== Propósito: invoca begin() para arrancar el servidor HTTP.                   ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: servidor iniciado en puerto 80.                                    ====
// =====================================================================================
void WebServerHandler::inicializar() {
    begin();
}

// =====================================================================================
// ==================== void WebServerHandler::manejarCliente() ========================
// =====================================================================================
// ==== Propósito: llamada periódica desde loop() para procesar peticiones entrantes.===
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: procesa clientes HTTP pendientes.                                  ====
// =====================================================================================
void WebServerHandler::manejarCliente() {
    handleClient();
}

// =====================================================================================
// ==================== void WebServerHandler::handleClient() ==========================
// =====================================================================================
// ==== Propósito: delega en la librería WebServer para procesar peticiones.        ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: atiende rutas registradas y devuelve respuestas HTTP.              ====
// =====================================================================================
void WebServerHandler::handleClient() {
    server.handleClient();
}

// =====================================================================================
// ==================== void WebServerHandler::setupRoutes() ===========================
// =====================================================================================
// ==== Propósito: registrar todas las rutas HTTP utilizadas por la aplicación.     ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: handlers registrados para /, /send, /start-sequence, /motor, etc.  ====
// ==== Notas: solo registra handlers; no realiza I/O al registrar.                 ====
// =====================================================================================
void WebServerHandler::setupRoutes() {
    // Servir archivos estáticos desde SPIFFS
    server.on("/", HTTP_GET, [this]() { 
        Serial.println("GET / - Sirviendo index.html");
        handleRoot(); 
    });
    
    server.on("/index.html", HTTP_GET, [this]() { 
        Serial.println("GET /index.html");
        handleRoot(); 
    });
    
    // API endpoints
    server.on("/send", HTTP_POST, [this]() { 
        Serial.println("POST /send - G-code");
        handleSendGCode(); 
    });
    
    // Nuevo endpoint: iniciar secuencia automática (activa motor, espera fin de carrera y envía gcode)
    server.on("/start-sequence", HTTP_POST, [this]() {
        Serial.println("POST /start-sequence - Iniciar secuencia automática");
        if (!server.hasArg("plain")) {
            sendPlainResponse(400, "No se recibió código G");
            return;
        }
        String body = server.arg("plain");
        iniciarSecuenciaGCode(body);
        sendPlainResponse(200, "Secuencia iniciada");
    });

    // Endpoint para cancelar secuencia activa
    server.on("/cancel-sequence", HTTP_POST, [this]() {
        Serial.println("POST /cancel-sequence - Cancelar secuencia");
        cancelarSecuencia();
        sendPlainResponse(200, "Secuencia cancelada");
    });
    
    server.on("/motor", HTTP_POST, [this]() { 
        Serial.println("POST /motor - Control motor");
        handleMotorControl(); 
    });
    
    server.on("/motor-status", HTTP_GET, [this]() { 
        Serial.println("GET /motor-status");
        handleMotorStatus(); 
    });

    // Endpoint para reiniciar y sincronizar estado (detiene motor, limpia GRBL y devuelve estado)
    server.on("/resync", HTTP_POST, [this]() {
        Serial.println("POST /resync - Reiniciar y sincronizar");

        // Detener motor por seguridad
        motorController->detener();

        // Intentar limpiar/consultar estado de GRBL
        String grbl = grblStreamer->getGrblStatus();

        // Saneamiento simple para evitar JSON mal formado (eliminar saltos de línea y comillas)
        grbl.replace("\n", " ");
        grbl.replace("\r", " ");
        grbl.replace('"', '\'');

        int raw = motorController->leerFinCarreraRaw();
        bool finRaw = (raw == LOW);

        String json = "{";
        json += "\"motorEnMovimiento\":" + String(motorController->motorEnMovimiento() ? "true" : "false");
        json += ",\"finCarreraRaw\":" + String(finRaw ? "true" : "false");
        json += ",\"finCarreraRawValue\":" + String(raw);
        json += ",\"estado\":\"" + motorController->obtenerEstado() + "\"";
        json += ",\"grblStatus\":\"" + grbl + "\"";
        json += "}";

        server.send(200, "application/json", json);
    });
    
    // Servir archivos estáticos dinámicamente
    server.onNotFound([this]() {
        String path = server.uri();
        Serial.println("onNotFound: " + path);
        
        if (path.endsWith("/")) {
            path += "index.html";
        }
        
        // Crear copia local estable
        String localPath = path;
        
        // Mapear extensiones a content types
        if (path.endsWith(".css")) {
            if (serveStaticFile(localPath.c_str(), "text/css")) return;
        } 
        else if (path.endsWith(".js")) {
            if (serveStaticFile(localPath.c_str(), "application/javascript")) return;
        }
        else if (path.endsWith(".html") || path.endsWith(".htm")) {
            if (serveStaticFile(localPath.c_str(), "text/html")) return;
        }
        else {
            // Intentar servir como archivo genérico
            if (serveStaticFile(localPath.c_str(), "text/plain")) return;
        }
        
        // Si no se encontró el archivo - CORRECCIÓN CRÍTICA
        Serial.println("Archivo no encontrado: " + path);
        String errorMsg = "Archivo no encontrado: " + path;
        sendPlainResponse(404, errorMsg.c_str());  // Usar .c_str()
    });
}

// =====================================================================================
// ============== bool WebServerHandler::serveStaticFile() =============================
// =====================================================================================
// ==== Propósito: servir archivos estáticos desde SPIFFS.                          ====
// ==== Entradas:                                                                   ====
// ====   - path: ruta del archivo dentro de SPIFFS (ej: "/index.html")             ====
// ====   - contentType: tipo MIME a usar en la respuesta                           ====
// ==== Salidas: stream del archivo al cliente si existe, devuelve true/false.      ====
// =====================================================================================
bool WebServerHandler::serveStaticFile(const char* path, const char* contentType) {
    String filePath = path;
    
    // Asegurar que la ruta empiece con "/"
    if (!filePath.startsWith("/")) {
        filePath = "/" + filePath;
    }
    
    Serial.println("Buscando archivo: " + filePath);
    
    if (SPIFFS.exists(filePath)) {
        File file = SPIFFS.open(filePath, "r");
        if (file) {
            Serial.println("✓ Sirviendo: " + filePath + " (" + String(file.size()) + " bytes)");
            server.streamFile(file, contentType);
            file.close();
            return true;
        } else {
            Serial.println("✗ Error abriendo: " + filePath);
        }
    } else {
        Serial.println("✗ No existe: " + filePath);
        
        // Debug: listar todos los archivos disponibles
        Serial.println("Archivos disponibles en SPIFFS:");
        File root = SPIFFS.open("/");
        File file = root.openNextFile();
        while(file) {
            Serial.println("  - " + String(file.name()) + " (" + String(file.size()) + " bytes)");
            file = root.openNextFile();
        }
        root.close();
    }
    
    return false;
}

// =====================================================================================
// ==================== void WebServerHandler::handleRoot() ============================
// =====================================================================================
// ==== Propósito: servir / o /index.html, con fallback a HTML de emergencia.       ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: respuesta HTTP con contenido solicitado o página de error.         ====
// =====================================================================================
void WebServerHandler::handleRoot() {
    Serial.println("handleRoot() - Intentando servir /index.html");
    
    if (!serveStaticFile("/index.html", "text/html")) {
        Serial.println("ERROR: No se pudo cargar /index.html");
        
        // Enviar HTML de emergencia
        String html = "<h1>Error 500</h1><p>No se pudo cargar index.html</p>";
        html += "<p>Archivos en SPIFFS:</p><ul>";
        File root = SPIFFS.open("/");
        File file = root.openNextFile();
        while(file) {
            html += "<li>" + String(file.name()) + " (" + String(file.size()) + " bytes)</li>";
            file = root.openNextFile();
        }
        root.close();
        html += "</ul>";
        server.send(500, "text/html", html);
    }
}

// =====================================================================================
// ==================== void WebServerHandler::handleSendGCode() =======================
// =====================================================================================
// ==== Propósito: manejar POST a /send; si se marca X-Secuencia-Auto delega a      ====
// ====           iniciarSecuenciaGCode, si no envía G-code directamente a GRBL.    ====
// ==== Entradas: cuerpo de la petición (texto plano con G-code)                    ====
// ==== Salidas: respuesta 200/400/500 y realiza envío a GRBL si corresponde.       ====
// =====================================================================================
void WebServerHandler::handleSendGCode() {
    if (!server.hasArg("plain")) {
        sendPlainResponse(400, "No se recibió código G");
        return;
    }

    String body = server.arg("plain");
    Serial.println("G-code recibido para secuencia automática");
    
    // Verificar si es parte de secuencia automática
    if (server.hasHeader("X-Secuencia-Auto")) {
        // Si se indica que es parte de la secuencia, delegar al manejador de secuencia
        Serial.println("Encolando G-code para secuencia automática");
        iniciarSecuenciaGCode(body);
        sendPlainResponse(200, "G-code encolado para secuencia");
        return;
    }

    // Envío directo al CNC
    bool ok = grblStreamer->enviarGCode(body);

    if (ok) {
        sendPlainResponse(200, "G-code enviado exitosamente al CNC");
    } else {
        sendPlainResponse(500, "Error enviando G-code al CNC");
    }
}

// =====================================================================================
// ==================== void WebServerHandler::handleMotorControl() ====================
// =====================================================================================
// ==== Propósito: recibir comandos simples para controlar el motor.                ====
// ==== Entradas: cuerpo de la petición con un caracter de comando.                 ====
// ==== Salidas: ejecuta acción sobre `motorController` y texto de confirmación.    ====
// =====================================================================================
void WebServerHandler::handleMotorControl() {
    if (!server.hasArg("plain")) {
        sendPlainResponse(400, "No se recibió comando");
        return;
    }
    
    String command = server.arg("plain");
    if (command.length() == 0) {
        sendPlainResponse(400, "Comando vacío");
        return;
    }

    char cmd = command.charAt(0);
    Serial.println("Comando motor recibido: " + String(cmd));

    // Interpretar comandos: 'f' = forward/avanzar, 'b' = backward/retroceder, 's' = stop, 'i' = iniciarSecuencia
    switch (cmd) {
        case 'f':
        case 'a': // alias avanzar
            motorController->avanzar();
            sendPlainResponse(200, "Motor: avanzando");
            break;
        case 'b':
            motorController->retroceder();
            sendPlainResponse(200, "Motor: retrocediendo");
            break;
        case 's':
        case 'x':
            motorController->detener();
            sendPlainResponse(200, "Motor: detenido");
            break;
        case 'i':
            motorController->iniciarSecuencia();
            sendPlainResponse(200, "Motor: secuencia iniciada (motor activo)");
            break;
        default:
            sendPlainResponse(400, "Comando desconocido");
            break;
    }
}

// =====================================================================================
// ==================== void WebServerHandler::handleMotorStatus() =====================
// =====================================================================================
// ==== Propósito: devolver JSON con estado del motor y del fin de carrera.         ====
// ==== Entradas: ninguna                                                           ====
// ==== Salidas: JSON con campos: motorEnMovimiento, finCarreraRaw, etc.            ====
// =====================================================================================
void WebServerHandler::handleMotorStatus() {
    int raw = motorController->leerFinCarreraRaw();
    bool finRaw = (raw == LOW);

    String json = "{";
    json += "\"motorEnMovimiento\":" + String(motorController->motorEnMovimiento() ? "true" : "false");
    json += ",\"finCarreraRaw\":" + String(finRaw ? "true" : "false");
    json += ",\"finCarreraRawValue\":" + String(raw);
    json += ",\"estado\":\"" + motorController->obtenerEstado() + "\"";
    json += "}";

    server.send(200, "application/json", json);
}

// =====================================================================================
// ============ void WebServerHandler::sendPlainResponse(code, msg) ====================
// =====================================================================================
// ==== Propósito: helper para enviar respuestas de texto plano con logging.        ====
// ==== Entradas:                                                                   ====
// ====   - code: código HTTP                                                       ====
// ====   - msg: mensaje (C string)                                                 ====
// ==== Salidas: envía respuesta y registra en Serial.                              ====
// =====================================================================================
void WebServerHandler::sendPlainResponse(int code, const char* msg) {
    Serial.println("sendPlainResponse: " + String(code) + " - " + String(msg));
    server.send(code, "text/plain", msg);
}