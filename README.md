# Descripción de proyecto:
La ESP32 a traves de Wi-Fi se usa como un servidor donde se coloca la página web para poder ingresar el código G de la forma de la caja de carton que se desea cortar. 
La ESP32 está conectada a una CNC shiel Arduino, este le envia el codigo G a traves del puerto seria usando los pines 16 y 17. 

# Arquitectura del Sistema
```
├── 📁 src/                    # Código fuente principal
│   ├── main.cpp              # Punto de entrada y lógica principal
│   └── config.h              # Configuración de pines y parámetros
│
├── 📁 include/               # Headers de componentes
│   ├── MotorController/      # Controlador de motor IBT
│   │   ├── MotorController.h
│   │   └── MotorController.cpp
│   │
│   ├── GrblStreamer/         # Comunicación con GRBL
│   │   ├── GrblStreamer.h
│   │   └── GrblStreamer.cpp
│   │
│   └── WebServerHandler/     # Servidor web y API REST
│       ├── WebServerHandler.h
│       └── WebServerHandler.cpp
│
├── 📁 data/                  # Archivos estáticos para SPIFFS
│   ├── index.html           # Interfaz web principal
│   ├── style.css            # Estilos CSS
│   └── script.js            # JavaScript del cliente
│
└── platformio.ini           # Configuración PlatformIO
```

# Funcionalidades Principales 
## 1. Control de Motor IBT
* Control bidireccional (avance/retroceso)
* Detección de fin de carrera con filtro anti-rebote
* Sistema de seguridad con verificación de estabilidad
* Control manual y automático
## 2. Comunicación GRBL
* Envío de código G línea por línea
* Espera de confirmación "ok" por comando
* Desbloqueo automático en caso de alarmas
* Consulta de estado de GRBL
## 3. Servidor Web
* API REST para control remoto
* Servicio de archivos estáticos desde SPIFFS
* Interfaz web responsiva
* Endpoints para secuencias automáticas

## 4. Secuencia Automática
* Inicio de motor
* Detección de fin de carrera (con verificación)
* Detención segura del motor
* Envío de código G al CNC
* Confirmación y finalización
* 
#  Instalación y Configuración
## Requisitos
* PlatformIO IDE (recomendado) o Arduino IDE
* ESP32 Dev Module
* Driver IBT-2 para motor
* Arduino Mega con GRBL
## Pasos de Instalación
### 1. Clonar el proyecto:
```
git clone https://github.com/pardo-yosh/PDM_Project.git
cd cnc-esp32-controller
```
### 2. Configurar PlatformIO:
* Abrir proyecto en PlatformIO
* Las dependencias se instalarán automáticamente
### 3. Subir archivos a SPIFFS:
```
pio run --target uploadfs
```
### 4. Compilar y subir firmware:
```
pio run
pio run --target upload
```
### 5. Conectar al WiFi:
* Buscar red "CAJAS"
* Conectar con contraseña "12345678"
* Acceder a la IP mostrada en el monitor serial
## Configuración del Hardware
Conexiones ESP32:
```
ESP32 Pin 16 (RX2)  → Arduino Mega TX1
ESP32 Pin 17 (TX2)  → Arduino Mega RX1
ESP32 Pin 4         → IBT-2 R_EN
ESP32 Pin 5         → IBT-2 L_EN
ESP32 Pin 18        → IBT-2 R_PWM
ESP32 Pin 19        → IBT-2 L_PWM
ESP32 Pin 23        → Sensor fin de carrera
```

# Parámetros Ajustables:
En config.h:
* Velocidad del motor (VELOCIDAD_DEFAULT)
* Timeout de secuencia (TIMEOUT_SECUENCIA)
* Credenciales WiFi
En main.cpp:
* Tiempos de debounce (HOLD_FIN_MS, MIN_ARM_TIME_MS)
* Configuración anti-ruido
* Timeouts de comunicación

# Problemas Comunes:
1. ESP32 no se conecta al WiFi:
* Verificar SSID y contraseña
* Reiniciar ESP32
2. No se detecta fin de carrera:
* Verificar conexión del sensor
* Ajustar HOLD_FIN_MS en main.cpp
* Revisar lógica ISR
3. Error de comunicación con GRBL:
* Verificar pines RX/TX
* Confirmar baud rate (115200)
* Verificar que GRBL esté funcionando
4. Interfaz web no carga:
* Verificar que los archivos estén en SPIFFS
* Ejecutar pio run --target uploadfs

# Mejoras Futuras
* Agregar autenticación web
* Sistema de perfiles de velocidad
* Integración con más sensores
