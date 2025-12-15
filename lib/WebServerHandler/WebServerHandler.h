#ifndef WEBSERVERHANDLER_H
#define WEBSERVERHANDLER_H

// =====================================================================================
// ============================== LIBRERÍAS REQUERIDAS =================================
// =====================================================================================
#include <Arduino.h>
#include <WebServer.h>
#include "MotorController.h"
#include "GrblStreamer.h"

// =====================================================================================
// ============================ CLASE WebServerHandler =================================
// =====================================================================================
// ==== Descripción:                                                                ====
// ====   Encapsula un servidor HTTP que expone la API y sirve archivos estáticos   ====
// ====   desde SPIFFS. Maneja rutas para control del motor, inicio/cancelación     ====
// ====   de secuencias automáticas, envío de G-code y consulta de estado.          ====
// ====                                                                             ====
// ==== Funcionalidades principales:                                                ====
// ====   - Servidor web en puerto 80                                               ====
// ====   - API REST para control del sistema                                       ====
// ====   - Servicio de archivos estáticos (SPIFFS)                                 ====
// ====   - Integración con MotorController y GrblStreamer                          ====
// ====                                                                             ====
// ==== Notas de uso:                                                               ====
// ====   - Instanciar después de inicializar WiFi                                  ====
// ====   - Llamar begin() en setup()                                               ====
// ====   - Llamar handleClient() en loop()                                         ====
// =====================================================================================

class WebServerHandler {
public:
    // =================================================================================
    // =============== WebServerHandler::WebServerHandler() [Constructor] ==============
    // =================================================================================
    // ==== Propósito: inicializar servidor HTTP con controladores de motor y GRBL. ====
    // ==== Entradas:                                                               ====
    // ====   - motor: puntero a controlador de motor (no puede ser nulo)           ====
    // ====   - grbl: puntero a streamer GRBL (no puede ser nulo)                   ====
    // ==== Salidas: instancia configurada lista para usar.                         ====
    // =================================================================================
    WebServerHandler(MotorController* motor, GrblStreamer* grbl);
    
    // =================================================================================
    // ======================= void WebServerHandler::begin() ==========================
    // =================================================================================
    // ==== Propósito: configurar rutas HTTP y arrancar el servidor.                ====
    // ==== Entradas: ninguna                                                       ====
    // ==== Salidas: servidor HTTP escuchando en puerto 80.                         ====
    // ==== Notas: llamar desde setup() después de inicializar WiFi.                ====
    // =================================================================================
    void begin();
    
    // =================================================================================
    // =================== void WebServerHandler::inicializar() ========================
    // =================================================================================
    // ==== Propósito: alias en español para begin().                               ====
    // ==== Entradas: ninguna                                                       ====
    // ==== Salidas: servidor HTTP iniciado en puerto 80.                           ====
    // =================================================================================
    void inicializar();
    
    // =================================================================================
    // =================== void WebServerHandler::handleClient() =======================
    // =================================================================================
    // ==== Propósito: procesar peticiones HTTP pendientes.                         ====
    // ==== Entradas: ninguna                                                       ====
    // ==== Salidas: atiende rutas registradas y devuelve respuestas HTTP.          ====
    // ==== Notas: llamar periódicamente desde loop().                              ====
    // =================================================================================
    void handleClient();
    
    // =================================================================================
    // =================== void WebServerHandler::manejarCliente() =====================
    // =================================================================================
    // ==== Propósito: alias en español para handleClient().                        ====
    // ==== Entradas: ninguna                                                       ====
    // ==== Salidas: procesa clientes HTTP pendientes.                              ====
    // ==== Notas: llamar periódicamente desde loop().                              ====
    // =================================================================================
    void manejarCliente();
    
    // =================================================================================
    // ====================== WebServer* WebServerHandler::getServer() =================
    // =================================================================================
    // ==== Propósito: obtener referencia al objeto WebServer interno.              ====
    // ==== Entradas: ninguna                                                       ====
    // ==== Salidas: puntero al objeto servidor HTTP.                               ====
    // ==== Notas: útil para acceder directamente a la API de WebServer si es necesario.
    // =================================================================================
    WebServer* getServer() { return &server; }

private:
    WebServer server;                // Servidor HTTP (puerto 80)
    MotorController* motorController; // Controlador de motor
    GrblStreamer* grblStreamer;       // Streamer para comunicación GRBL
    
    // =================================================================================
    // ================== void WebServerHandler::setupRoutes() =========================
    // =================================================================================
    // ==== Propósito: registrar todas las rutas HTTP de la aplicación.             ====
    // ==== Entradas: ninguna                                                       ====
    // ==== Salidas: handlers registrados para:                                     ====
    // ====   - /, /index.html: página principal                                    ====
    // ====   - /send: envío de G-code                                              ====
    // ====   - /start-sequence: inicio de secuencia automática                     ====
    // ====   - /cancel-sequence: cancelación de secuencia                          ====
    // ====   - /motor: control de motor                                            ====
    // ====   - /motor-status: estado del motor                                     ====
    // ====   - /resync: resincronización del sistema                               ====
    // ====   - Archivos estáticos desde SPIFFS                                     ====
    // =================================================================================
    void setupRoutes();
    
    // =================================================================================
    // ==================== void WebServerHandler::handleRoot() =======================
    // =================================================================================
    // ==== Propósito: servir la página principal (index.html).                     ====
    // ==== Entradas: ninguna                                                       ====
    // ==== Salidas: respuesta HTTP con index.html o página de error.               ====
    // =================================================================================
    void handleRoot();
    
    // =================================================================================
    // ================= void WebServerHandler::handleSendGCode() ======================
    // =================================================================================
    // ==== Propósito: manejar envío de código G.                                   ====
    // ==== Entradas: cuerpo de petición POST con G-code en texto plano.            ====
    // ==== Salidas: envía G-code a GRBL o lo encola para secuencia automática.     ====
    // ==== Notas: detecta automáticamente si es parte de secuencia mediante header.====
    // =================================================================================
    void handleSendGCode();
    
    // =================================================================================
    // ================ void WebServerHandler::handleMotorControl() ====================
    // =================================================================================
    // ==== Propósito: procesar comandos de control de motor.                       ====
    // ==== Entradas: cuerpo de petición POST con comando ('f','b','s','i').        ====
    // ==== Salidas: ejecuta acción en motorController y responde con confirmación. ====
    // =================================================================================
    void handleMotorControl();
    
    // =================================================================================
    // ================ void WebServerHandler::handleMotorStatus() =====================
    // =================================================================================
    // ==== Propósito: devolver estado actual del motor.                            ====
    // ==== Entradas: ninguna                                                       ====
    // ==== Salidas: respuesta JSON con estado del motor y fin de carrera.          ====
    // =================================================================================
    void handleMotorStatus();
    
    // =================================================================================
    // ====== bool WebServerHandler::serveStaticFile(path, contentType) [SOBRECARGA 1]==
    // =================================================================================
    // ==== Propósito: servir archivos estáticos desde SPIFFS (versión C string).   ====
    // ==== Entradas:                                                               ====
    // ====   - path: ruta del archivo (ej: "/index.html")                          ====
    // ====   - contentType: tipo MIME (ej: "text/html")                            ====
    // ==== Salidas: true si el archivo existe y se sirvió, false en caso contrario.====
    // =================================================================================
    bool serveStaticFile(const char* path, const char* contentType);
    
    // =================================================================================
    // ====== bool WebServerHandler::serveStaticFile(path, contentType) [SOBRECARGA 2]==
    // =================================================================================
    // ==== Propósito: servir archivos estáticos desde SPIFFS (versión String).     ====
    // ==== Entradas:                                                               ====
    // ====   - path: ruta del archivo (ej: "/style.css")                           ====
    // ====   - contentType: tipo MIME (ej: "text/css")                             ====
    // ==== Salidas: true si el archivo existe y se sirvió, false en caso contrario.====
    // ==== Notas: sobrecarga para mayor flexibilidad en el uso.                    ====
    // =================================================================================
    bool serveStaticFile(const String& path, const char* contentType);
    
    // =================================================================================
    // ===== void WebServerHandler::sendPlainResponse(code, msg) =======================
    // =================================================================================
    // ==== Propósito: enviar respuesta HTTP simple en texto plano.                 ====
    // ==== Entradas:                                                               ====
    // ====   - code: código HTTP (200, 400, 404, 500, etc.)                        ====
    // ====   - msg: mensaje de respuesta (texto plano)                             ====
    // ==== Salidas: respuesta HTTP enviada al cliente.                             ====
    // ==== Notas: incluye logging automático en Serial.                            ====
    // =================================================================================
    void sendPlainResponse(int code, const char* msg);
};

#endif // WEBSERVERHANDLER_H