// ===== VARIABLES GLOBALES =====
let secuenciaActiva = false;
let tiempoInicio = 0;
let timerInterval = null;
let pasosCompletados = 0;
let gcodeActual = "";

// ===== INICIALIZACIÓN =====
document.addEventListener("DOMContentLoaded", function () {
  inicializarSistema();
  actualizarContadorEditor();
  actualizarEstadoPeriodico();
});

// ===== FUNCIONES DEL EDITOR =====
function actualizarContadorEditor() {
  const editor = document.getElementById("gcodeEditor");
  const text = editor.value;

  // Contar líneas y caracteres
  const lineas = text.split("\n").length;
  const caracteres = text.length;

  document.getElementById("lineCount").textContent = `${lineas} líneas`;
  document.getElementById("charCount").textContent = `${caracteres} caracteres`;

  // Actualizar cada vez que cambia
  editor.addEventListener("input", actualizarContadorEditor);
}

function cargarArchivo() {
  document.getElementById("fileInput").click();
}

document.getElementById("fileInput").addEventListener("change", function (e) {
  const file = e.target.files[0];
  if (!file) return;

  const reader = new FileReader();
  reader.onload = function (e) {
    document.getElementById("gcodeEditor").value = e.target.result;
    actualizarContadorEditor();
    agregarLog(`Archivo cargado: ${file.name}`, "success");
  };
  reader.readAsText(file);
});

function guardarGCode() {
  const gcode = document.getElementById("gcodeEditor").value;
  if (!gcode.trim()) {
    alert("No hay código G para guardar");
    return;
  }

  const blob = new Blob([gcode], { type: "text/plain" });
  const url = URL.createObjectURL(blob);
  const a = document.createElement("a");
  a.href = url;
  a.download = `cnc-program-${new Date().toISOString().slice(0, 10)}.gcode`;
  a.click();
  URL.revokeObjectURL(url);

  agregarLog("Código G guardado localmente", "success");
}

function limpiarEditor() {
  if (confirm("¿Seguro que quieres limpiar el editor?")) {
    document.getElementById("gcodeEditor").value = "";
    actualizarContadorEditor();
    agregarLog("Editor limpiado", "info");
  }
}

// ===== SECUENCIA AUTOMÁTICA =====
async function enviarYejecutar() {
  if (secuenciaActiva) {
    agregarLog("Ya hay una secuencia en progreso", "warning");
    return;
  }

  // Obtener código G
  gcodeActual = document.getElementById("gcodeEditor").value.trim();
  if (!gcodeActual) {
    alert("Error: No hay código G para ejecutar");
    return;
  }

  try {
    // Enviar petición para iniciar secuencia en el servidor (el servidor activará motor y luego enviará G-code)
    const response = await fetch("/start-sequence", {
      method: "POST",
      headers: { "Content-Type": "text/plain" },
      body: gcodeActual,
    });

    if (!response.ok) throw new Error("No se pudo iniciar la secuencia");

    // Marcar UI como secuencia activa
    secuenciaActiva = true;
    tiempoInicio = Date.now();
    pasosCompletados = 1; // Paso 1 (motor activado) marcado en UI ya que servidor activa el motor
    // Marcar paso 1 como completado en UI
    const paso1 = document.getElementById("step1");
    paso1.classList.add("completed");
    paso1.querySelector(".step-status").innerHTML =
      '<i class="fas fa-check"></i>';
    document.getElementById("startBtn").disabled = true;
    document.getElementById("sequenceStatus").textContent = "EN PROGRESO";
    document.getElementById("sequenceStatus").style.color = "#f39c12";
    iniciarTimer();
    agregarLog("Secuencia iniciada en el servidor", "success");
  } catch (err) {
    agregarLog("Fallo iniciando secuencia: " + err.message, "error");
  }
}

async function enviarDirecto() {
  const gcode = document.getElementById("gcodeEditor").value.trim();
  if (!gcode) {
    alert("No hay código G para enviar");
    return;
  }

  try {
    const res = await fetch("/send", {
      method: "POST",
      headers: { "Content-Type": "text/plain" },
      body: gcode,
    });
    const txt = await res.text();
    if (!res.ok) throw new Error(txt || "Error enviando G-code");
    agregarLog("Envío directo exitoso: " + txt, "success");
  } catch (err) {
    agregarLog("Error envío directo: " + err.message, "error");
  }
}

function ejecutarPaso(numeroPaso, mensaje, accion) {
  agregarLog(`Paso ${numeroPaso}: ${mensaje}`, "info");

  // Actualizar UI del paso
  const pasoElement = document.getElementById(`step${numeroPaso}`);
  pasoElement.classList.add("active");

  // Ejecutar acción
  accion()
    .then(() => {
      // Marcar paso como completado
      pasoElement.classList.remove("active");
      pasoElement.classList.add("completed");
      pasoElement.querySelector(".step-status").innerHTML =
        '<i class="fas fa-check"></i>';

      pasosCompletados++;

      // Si es el paso 2 (esperar fin de carrera), no avanzar automáticamente
      // El paso 3 se activará cuando se detecte el fin de carrera
      if (numeroPaso === 1) {
        // Paso 1 completado, ahora esperar fin de carrera
        agregarLog("Motor activado. Esperando fin de carrera...", "info");
        document.getElementById("motorStatus").textContent = "MOVIÉNDOSE";
        document.getElementById("motorStatus").style.color = "#f39c12";
      }
    })
    .catch((error) => {
      agregarLog(`Error en paso ${numeroPaso}: ${error}`, "error");
      detenerSecuencia();
    });
}

async function activarMotor() {
  try {
    const response = await fetch("/motor", {
      method: "POST",
      headers: { "Content-Type": "text/plain" },
      body: "f", // Comando para mover adelante
    });

    if (!response.ok) throw new Error("Error activando motor");

    const texto = await response.text();
    agregarLog(`Motor: ${texto}`, "success");
    return true;
  } catch (error) {
    throw new Error(`No se pudo activar el motor: ${error.message}`);
  }
}

// Controles manuales para IBT (configuración)
function motorAvanzar() {
  fetch("/motor", {
    method: "POST",
    headers: { "Content-Type": "text/plain" },
    body: "f",
  })
    .then((r) => r.text())
    .then((t) => agregarLog("Motor: " + t, "info"))
    .catch((e) => agregarLog("Error motor avanzar: " + e, "error"));
}

function motorRetroceder() {
  fetch("/motor", {
    method: "POST",
    headers: { "Content-Type": "text/plain" },
    body: "b",
  })
    .then((r) => r.text())
    .then((t) => agregarLog("Motor: " + t, "info"))
    .catch((e) => agregarLog("Error motor retroceder: " + e, "error"));
}

function motorDetener() {
  fetch("/motor", {
    method: "POST",
    headers: { "Content-Type": "text/plain" },
    body: "s",
  })
    .then((r) => r.text())
    .then((t) => agregarLog("Motor: " + t, "info"))
    .catch((e) => agregarLog("Error motor detener: " + e, "error"));
}

async function verificarFinCarrera() {
  try {
    const response = await fetch("/motor-status");
    const data = await response.json();

    // Actualizar estado del fin de carrera
    const finCarreraElement = document.getElementById("finCarreraStatus");
    if (data.finCarreraRaw) {
      finCarreraElement.textContent = "ACTIVADO";
      finCarreraElement.style.color = "#e74c3c";

      // Si está activado y el motor se detuvo, proceder al paso 3
      if (
        !data.motorEnMovimiento &&
        secuenciaActiva &&
        pasosCompletados === 1
      ) {
        agregarLog("¡Fin de carrera detectado!", "success");
        ejecutarPaso(2, "Fin de carrera detectado", () => Promise.resolve());
        ejecutarPaso(3, "Enviando G-code al CNC...", () => enviarGCodeAlCNC());
      }
    } else {
      finCarreraElement.textContent = "INACTIVO";
      finCarreraElement.style.color = "#2ecc71";
    }

    // Actualizar estado del motor
    const motorElement = document.getElementById("motorStatus");
    motorElement.textContent = data.motorEnMovimiento
      ? "MOVIÉNDOSE"
      : "DETENIDO";
    motorElement.style.color = data.motorEnMovimiento ? "#f39c12" : "#2ecc71";
  } catch (error) {
    console.error("Error verificando estado:", error);
  }
}

async function enviarGCodeAlCNC() {
  try {
    // El servidor ya recibió el G-code en /start-sequence y se encargará de enviarlo
    // cuando detecte el fin de carrera. Aquí solo actualizamos la UI.
    agregarLog(
      "Servidor: el G-code será enviado por el servidor cuando la faja se detenga.",
      "info"
    );
    document.getElementById("cncStatus").textContent = "EN ESPERA";
    document.getElementById("cncStatus").style.color = "#f39c12";

    // Esperar y finalizar UI después de un pequeño retardo (el envío real lo hace el servidor)
    setTimeout(() => {
      finalizarSecuencia();
    }, 2000);

    return true;
  } catch (error) {
    throw new Error(`Error enviando G-code: ${error.message}`);
  }
}

function detenerSecuencia() {
  secuenciaActiva = false;
  clearInterval(timerInterval);

  // Restaurar UI
  document.getElementById("startBtn").disabled = false;
  document.getElementById("sequenceStatus").textContent = "INTERRUMPIDA";
  document.getElementById("sequenceStatus").style.color = "#e74c3c";

  // Resetear pasos
  for (let i = 1; i <= 3; i++) {
    const paso = document.getElementById(`step${i}`);
    paso.classList.remove("active", "completed");
    paso.querySelector(".step-status").innerHTML =
      '<i class="fas fa-clock"></i>';
  }

  // Detener motor (enviar comando 's')
  fetch("/motor", {
    method: "POST",
    headers: { "Content-Type": "text/plain" },
    body: "s",
  });

  agregarLog("Secuencia detenida", "warning");
}

function finalizarSecuencia() {
  secuenciaActiva = false;
  clearInterval(timerInterval);

  // Actualizar UI
  document.getElementById("startBtn").disabled = false;
  document.getElementById("sequenceStatus").textContent = "COMPLETADA";
  document.getElementById("sequenceStatus").style.color = "#2ecc71";

  document.getElementById("cncStatus").textContent = "LISTO";
  document.getElementById("cncStatus").style.color = "#2ecc71";

  // Reset completo: pasos, timer y log
  document.getElementById("timerDisplay").textContent = "00:00";
  for (let i = 1; i <= 3; i++) {
    const paso = document.getElementById(`step${i}`);
    paso.classList.remove("active", "completed");
    paso.querySelector(".step-status").innerHTML =
      '<i class="fas fa-clock"></i>';
  }

  agregarLog("Secuencia completada exitosamente", "success");
}

function pausarSecuencia() {
  if (!secuenciaActiva) return;

  // Implementar lógica de pausa si es necesario
  agregarLog("Pausa no implementada aún", "warning");
}

function detenerEmergencia() {
  if (confirm("¿PARADA DE EMERGENCIA? Esto detendrá todo inmediatamente.")) {
    // Detener secuencia
    secuenciaActiva = false;
    clearInterval(timerInterval);

    // Enviar comandos de emergencia y cancelar secuencia en el servidor
    fetch("/cancel-sequence", { method: "POST" })
      .then(() => agregarLog("Secuencia cancelada en servidor", "warning"))
      .catch(() => {});

    fetch("/motor", {
      method: "POST",
      headers: { "Content-Type": "text/plain" },
      body: "s",
    });

    fetch("/send", {
      method: "POST",
      headers: { "Content-Type": "text/plain" },
      body: "M112\n", // Comando de emergencia GRBL
    });

    // Resetear UI
    document.getElementById("startBtn").disabled = false;
    document.getElementById("sequenceStatus").textContent = "EMERGENCIA";
    document.getElementById("sequenceStatus").style.color = "#e74c3c";

    // Reset steps UI
    for (let i = 1; i <= 3; i++) {
      const paso = document.getElementById(`step${i}`);
      paso.classList.remove("active", "completed");
      paso.querySelector(".step-status").innerHTML =
        '<i class="fas fa-clock"></i>';
    }

    agregarLog("PARADA DE EMERGENCIA ACTIVADA", "error");
  }
}

// Reiniciar y sincronizar: llama al backend /resync para detener motor, limpiar GRBL y obtener estado
function reiniciarYSincronizar() {
  if (
    !confirm(
      "¿Reiniciar y sincronizar? Esto detendrá el motor y consultará el estado de GRBL."
    )
  )
    return;

  fetch("/resync", { method: "POST" })
    .then((r) => r.json())
    .then((data) => {
      agregarLog("Resync: estado recibido del servidor", "info");

      // Actualizar UI con la respuesta
      const finCarreraElement = document.getElementById("finCarreraStatus");
      finCarreraElement.textContent = data.finCarreraRaw
        ? "ACTIVADO"
        : "INACTIVO";
      finCarreraElement.style.color = data.finCarreraRaw
        ? "#e74c3c"
        : "#2ecc71";

      const motorElement = document.getElementById("motorStatus");
      motorElement.textContent = data.motorEnMovimiento
        ? "MOVIÉNDOSE"
        : "DETENIDO";
      motorElement.style.color = data.motorEnMovimiento ? "#f39c12" : "#2ecc71";

      // Mostrar estado GRBL en el log
      if (data.grblStatus) {
        agregarLog("GRBL: " + data.grblStatus, "info");
        document.getElementById("cncStatus").textContent = "LISTO";
        document.getElementById("cncStatus").style.color = "#2ecc71";
      }

      // Forzar una verificación inmediata
      verificarFinCarrera();
    })
    .catch((e) => {
      agregarLog("Error al sincronizar: " + e, "error");
    });
}

// Reiniciar reloj (UI). Si la secuencia está activa, reinicia el tiempo base.
function resetTimer() {
  if (secuenciaActiva) {
    tiempoInicio = Date.now();
    agregarLog("Reloj reiniciado durante secuencia", "info");
  } else {
    document.getElementById("timerDisplay").textContent = "00:00";
    agregarLog("Reloj reiniciado (no hay secuencia activa)", "info");
  }
}

// ===== TIMER =====
function iniciarTimer() {
  clearInterval(timerInterval);

  timerInterval = setInterval(() => {
    if (!secuenciaActiva) {
      clearInterval(timerInterval);
      return;
    }

    const segundos = Math.floor((Date.now() - tiempoInicio) / 1000);
    const minutos = Math.floor(segundos / 60);
    const segs = segundos % 60;

    document.getElementById("timerDisplay").textContent = `${minutos
      .toString()
      .padStart(2, "0")}:${segs.toString().padStart(2, "0")}`;

    // Timeout después de 5 minutos
    if (segundos > 300) {
      agregarLog("Timeout: Secuencia muy larga", "error");
      detenerSecuencia();
    }
  }, 1000);
}

// ===== LOG Y ESTADO =====
function agregarLog(mensaje, tipo = "info") {
  const logContainer = document.getElementById("logContainer");
  const tiempo = new Date().toLocaleTimeString();

  const logEntry = document.createElement("div");
  logEntry.className = `log-entry ${tipo}`;
  logEntry.textContent = `[${tiempo}] ${mensaje}`;

  logContainer.appendChild(logEntry);
  logContainer.scrollTop = logContainer.scrollHeight;
}

function limpiarLog() {
  document.getElementById("logContainer").innerHTML =
    '<div class="log-entry">Log limpiado...</div>';
}

function inicializarSistema() {
  agregarLog("Sistema CNC inicializado", "info");
  document.getElementById("systemStatus").classList.add("active");
  document.getElementById("statusText").textContent = "CONECTADO";
  document.getElementById("connectionInfo").textContent = `Conectado a: ${
    window.location.hostname || "192.168.4.1"
  }`;
}

function actualizarEstadoPeriodico() {
  // Verificar estado cada 2 segundos
  setInterval(() => {
    if (secuenciaActiva) {
      verificarFinCarrera();
    }
  }, 250); // reducir intervalo a 250ms para menor latencia en la UI cuando hay secuencia activa

  // Verificar conexión
  setInterval(() => {
    fetch("/motor-status")
      .then(() => {
        document.getElementById("systemStatus").classList.add("active");
        document.getElementById("statusText").textContent = "CONECTADO";
      })
      .catch(() => {
        document.getElementById("systemStatus").classList.remove("active");
        document.getElementById("statusText").textContent = "DESCONECTADO";
      });
  }, 5000);
}
