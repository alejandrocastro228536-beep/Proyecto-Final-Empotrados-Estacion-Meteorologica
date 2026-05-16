/*
 * ============================================================
 * ESTACIÓN METEOROLÓGICA ESP32 CON SERVIDOR WEB
 * + ACTIVIDAD 15: PREDICCIÓN DE TEMPERATURA CON REGRESIÓN LINEAL
 * ============================================================
 *
 * Se conserva toda la funcionalidad original (WiFi, servidor web,
 * DHT11, LDR, LEDs, buzzer, umbrales). NO se usa ESP-NOW: los datos
 * para la regresión vienen del DHT11 local de esta misma placa.
 *
 * AGREGADO PARA LA ACTIVIDAD 15:
 *   - calcularRegresion(): recta de mínimos cuadrados sobre las
 *     últimas 10 lecturas de temperatura  (Implementaciones 1 y 2).
 *   - Predicciones de temperatura a 2 y 5 minutos (Implementación 3).
 *   - Tabla de historial de lecturas en la página (Implementación 4).
 *
 * Todo se visualiza en tiempo real en la página servida por el ESP32.
 * ============================================================
 */

#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>

// ============================================================
// WIFI
// ============================================================

const char* WIFI_SSID = "INFINITUM6496_2.4";  // <-- CAMBIA ESTO
const char* WIFI_PASS = "9gA7VcA7Nh";         // <-- CAMBIA ESTO

// ============================================================
// PINES
// ============================================================

#define PIN_DHT 4
#define TIPO_DHT DHT11
#define PIN_LDR 34

#define PIN_LED_ROJO 25
#define PIN_LED_AMAR 26
#define PIN_LED_VERDE 33

#define PIN_BUZZER 19

// ============================================================

DHT dht(PIN_DHT, TIPO_DHT);
WebServer servidor(80);

// ============================================================
// VARIABLES
// ============================================================

float temperatura = 0;
float humedad = 0;
int luz = 0;

float tempMax = 30;
float tempMin = 10;
float humMax = 80;
float humMin = 20;

unsigned long ultimaLectura = 0;
const unsigned long INTERVALO = 2000;

enum Estado {
  EST_OK,
  EST_PRECAUCION,
  EST_ALERTA
};

Estado estado = EST_OK;

// ============================================================
// REGRESIÓN LINEAL  (Actividad 15)
// ============================================================

#define N_MUESTRAS 10              // ventana de regresión: últimas 10 lecturas

float bufTemp[N_MUESTRAS];         // buffer de temperaturas (antigua[0] -> reciente[n-1])
int   contadorMuestras = 0;        // nº de muestras válidas en el buffer (0..10)
unsigned long totalLecturas = 0;   // contador total de lecturas (para el historial)

float regM = 0;                    // pendiente de la recta
float regB = 0;                    // intercepto de la recta
float pred2min = 0;                // predicción de temperatura a 2 minutos
float pred5min = 0;                // predicción de temperatura a 5 minutos

// Cuántos "pasos" hacia el futuro equivalen a 2 y 5 minutos,
// según el intervalo de muestreo (INTERVALO).
// Con INTERVALO = 2000 ms  ->  PASOS_2MIN = 60  y  PASOS_5MIN = 150
const int PASOS_2MIN = (2UL * 60UL * 1000UL) / INTERVALO;
const int PASOS_5MIN = (5UL * 60UL * 1000UL) / INTERVALO;

// ============================================================
// HTML
// ============================================================

const char PAGINA[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">

<head>

<meta charset="UTF-8">

<meta name="viewport" content="width=device-width, initial-scale=1">

<title>ESP32 Weather Station</title>

<link href="https://cdn.jsdelivr.net/npm/bootstrap@5.3.0/dist/css/bootstrap.min.css" rel="stylesheet">

<link href="https://cdn.jsdelivr.net/npm/bootstrap-icons@1.11.0/font/bootstrap-icons.css" rel="stylesheet">

<script src="https://cdn.jsdelivr.net/npm/chart.js"></script>

<style>

body{
  background:#f5f6f8;
  padding-bottom:40px;
}

.stat-icon{
  font-size:2rem;
  opacity:.4;
}

.stat-value{
  font-size:3rem;
  font-weight:600;
}

.stat-pred{
  font-size:2.4rem;
  font-weight:600;
}

.stat-mid{
  font-size:1.7rem;
  font-weight:600;
}

.card-stat{
  transition:.15s;
}

.card-stat:hover{
  transform:translateY(-3px);
}

</style>

</head>

<body>

<nav class="navbar navbar-dark bg-dark mb-4">

<div class="container">

<span class="navbar-brand">

<i class="bi bi-cloud-sun"></i>

Estacion meteorologica ESP32

</span>

<span class="badge bg-success">

En linea

</span>

</div>

</nav>

<div class="container">

<div id="estado" class="alert alert-success text-center">

Todo en orden

</div>

<div class="row g-3 mb-4">

<div class="col-md-4">

<div class="card shadow-sm border-0 card-stat">

<div class="card-body text-center">

<i class="bi bi-thermometer-half text-danger stat-icon"></i>

<div id="t" class="stat-value text-danger">--</div>

<div>Temperatura °C</div>

</div>
</div>
</div>

<div class="col-md-4">

<div class="card shadow-sm border-0 card-stat">

<div class="card-body text-center">

<i class="bi bi-droplet-half text-primary stat-icon"></i>

<div id="h" class="stat-value text-primary">--</div>

<div>Humedad %</div>

</div>
</div>
</div>

<div class="col-md-4">

<div class="card shadow-sm border-0 card-stat">

<div class="card-body text-center">

<i class="bi bi-brightness-high text-warning stat-icon"></i>

<div id="l" class="stat-value text-warning">--</div>

<div>Luz</div>

</div>
</div>
</div>

</div>

<!-- PREDICCION - REGRESION LINEAL (Actividad 15) -->

<div class="card shadow-sm border-0 mb-4">

<div class="card-header">

<i class="bi bi-graph-up-arrow"></i>

Prediccion de temperatura - Regresion lineal

</div>

<div class="card-body">

<div class="row g-3 text-center">

<div class="col-md-3">

<div id="p2" class="stat-pred text-danger">--</div>

<div>Prediccion 2 min °C</div>

</div>

<div class="col-md-3">

<div id="p5" class="stat-pred text-danger">--</div>

<div>Prediccion 5 min °C</div>

</div>

<div class="col-md-2">

<div id="rm" class="stat-mid">--</div>

<div>Pendiente m</div>

</div>

<div class="col-md-2">

<div id="rb" class="stat-mid">--</div>

<div>Intercepto b</div>

</div>

<div class="col-md-2">

<div id="rn" class="stat-mid">--</div>

<div>Muestras n</div>

</div>

</div>

<div id="tendencia" class="alert alert-secondary text-center mt-3 mb-0">

Recolectando datos...

</div>

</div>
</div>

<!-- GRAFICA CLIMA -->

<div class="card shadow-sm border-0 mb-4">

<div class="card-header">

Temperatura y Humedad

</div>

<div class="card-body">

<canvas id="chartClima"></canvas>

</div>

</div>

<!-- GRAFICA LUZ -->

<div class="card shadow-sm border-0 mb-4">

<div class="card-header">

Luz

</div>

<div class="card-body">

<canvas id="chartLuz"></canvas>

</div>

</div>

<!-- HISTORIAL DE LECTURAS (Implementacion 4) -->

<div class="card shadow-sm border-0 mb-4">

<div class="card-header">

<i class="bi bi-table"></i>

Historial de lecturas

</div>

<div class="card-body table-responsive">

<table class="table table-sm table-striped align-middle mb-0">

<thead>

<tr>
<th>Hora</th>
<th>Temp °C</th>
<th>Humedad %</th>
<th>Pred 2min</th>
<th>Pred 5min</th>
<th>m</th>
<th>b</th>
<th>n</th>
</tr>

</thead>

<tbody id="cuerpo-historial"></tbody>

</table>

</div>
</div>

<!-- UMBRALES -->

<div class="card shadow-sm border-0">

<div class="card-header">

Umbrales

</div>

<div class="card-body">

<div class="row g-3">

<div class="col-md-6">

<label>Temp Max</label>

<input id="tMax" class="form-control" type="number">

</div>

<div class="col-md-6">

<label>Temp Min</label>

<input id="tMin" class="form-control" type="number">

</div>

<div class="col-md-6">

<label>Hum Max</label>

<input id="hMax" class="form-control" type="number">

</div>

<div class="col-md-6">

<label>Hum Min</label>

<input id="hMin" class="form-control" type="number">

</div>

</div>

<button onclick="guardar()" class="btn btn-primary mt-3">

Guardar

</button>

</div>

</div>

</div>

<script src="/app.js"></script>

</body>
</html>
)rawliteral";

// ============================================================
// JAVASCRIPT
// ============================================================

const char APP_JS[] PROGMEM = R"rawliteral(

let graficaClima = null;

let graficaLuz = null;

let umbralesCargados = false;

// la usamos para agregar una fila al historial solo cuando
// el ESP32 reporta una muestra NUEVA (no en cada sondeo)
let ultimaSeq = -1;

// ============================================================

function initGrafica(){

  // ===============================
  // GRAFICA CLIMA
  // ===============================

  graficaClima = new Chart(

    document.getElementById('chartClima'),

    {

      type:'line',

      data:{

        labels:[],

        datasets:[

       {
      label:'Temperatura °C',
      data:[],
      borderColor:'red',
      backgroundColor:'red',
      borderWidth:2
    },

    {
      label:'Humedad %',
      data:[],
      borderColor:'blue',
      backgroundColor:'blue',
      borderWidth:2
    }

        ]
      },

      options:{
        responsive:true,
        animation:false
      }

    }

  );

  // ===============================
  // GRAFICA LUZ
  // ===============================

  graficaLuz = new Chart(

    document.getElementById('chartLuz'),

    {

      type:'line',

      data:{

        labels:[],

        datasets:[

        {
          label:'Luz',
          data:[],
          borderColor:'orange',
          backgroundColor:'orange',
          borderWidth:2
        }

        ]
      },

      options:{
        responsive:true,
        animation:false
      }

    }

  );

}

// ============================================================

function actualizarEstado(e){

  const el = document.getElementById('estado');

  if(e == 0){

    el.className = 'alert alert-success text-center';

    el.innerHTML = 'Todo en orden';

  }

  if(e == 1){

    el.className = 'alert alert-warning text-center';

    el.innerHTML = 'Precaucion';

  }

  if(e == 2){

    el.className = 'alert alert-danger text-center';

    el.innerHTML = 'ALERTA';

  }

}

// ============================================================
// TENDENCIA: interpreta el signo de la pendiente m
// ============================================================

function actualizarTendencia(d){

  const el = document.getElementById('tendencia');

  if(d.n < 2){

    el.className = 'alert alert-secondary text-center mt-3 mb-0';
    el.innerHTML = 'Recolectando datos (' + d.n + '/10 muestras)';
    return;
  }

  if(d.m > 0.05){

    el.className = 'alert alert-danger text-center mt-3 mb-0';
    el.innerHTML = 'Tendencia: la temperatura esta SUBIENDO  (m = ' + d.m.toFixed(3) + ')';

  } else if(d.m < -0.05){

    el.className = 'alert alert-info text-center mt-3 mb-0';
    el.innerHTML = 'Tendencia: la temperatura esta BAJANDO  (m = ' + d.m.toFixed(3) + ')';

  } else {

    el.className = 'alert alert-secondary text-center mt-3 mb-0';
    el.innerHTML = 'Tendencia: temperatura ESTABLE  (m = ' + d.m.toFixed(3) + ')';
  }
}

// ============================================================
// IMPLEMENTACION 4: tabla de historial de lecturas
// ============================================================

function agregarFilaHistorial(d){

  const cuerpo = document.getElementById('cuerpo-historial');

  // insertRow(0) -> la lectura mas reciente queda arriba
  const fila = cuerpo.insertRow(0);

  const hora = new Date().toLocaleTimeString();

  fila.innerHTML =
    '<td>' + hora + '</td>' +
    '<td>' + d.temp.toFixed(1) + '</td>' +
    '<td>' + d.hum.toFixed(0) + '</td>' +
    '<td>' + d.pred_2min.toFixed(1) + '</td>' +
    '<td>' + d.pred_5min.toFixed(1) + '</td>' +
    '<td>' + d.m.toFixed(3) + '</td>' +
    '<td>' + d.b.toFixed(2) + '</td>' +
    '<td>' + d.n + '</td>';

  // mantener solo las ultimas 50 filas
  while(cuerpo.rows.length > 50){
    cuerpo.deleteRow(cuerpo.rows.length - 1);
  }
}

// ============================================================

async function actualizar(){

  try{

    const r = await fetch('/datos');

    const d = await r.json();

    document.getElementById('t').innerHTML = d.temp.toFixed(1);

    document.getElementById('h').innerHTML = d.hum.toFixed(0);

    document.getElementById('l').innerHTML = d.luz;

    actualizarEstado(d.estado);

    // ===============================
    // PREDICCION (REGRESION LINEAL)
    // ===============================

    document.getElementById('p2').innerHTML = d.pred_2min.toFixed(1);

    document.getElementById('p5').innerHTML = d.pred_5min.toFixed(1);

    document.getElementById('rm').innerHTML = d.m.toFixed(3);

    document.getElementById('rb').innerHTML = d.b.toFixed(2);

    document.getElementById('rn').innerHTML = d.n;

    actualizarTendencia(d);

    // agregar al historial solo cuando llega una muestra nueva
    if(d.seq > 0 && d.seq !== ultimaSeq){

      ultimaSeq = d.seq;

      agregarFilaHistorial(d);
    }

    if(!graficaClima || !graficaLuz){

      initGrafica();

    }

    const hora = new Date().toLocaleTimeString();

    // ===============================
    // GRAFICA CLIMA
    // ===============================

    graficaClima.data.labels.push(hora);

    graficaClima.data.datasets[0].data.push(d.temp);

    graficaClima.data.datasets[1].data.push(d.hum);

    if(graficaClima.data.labels.length > 30){

      graficaClima.data.labels.shift();

      graficaClima.data.datasets.forEach(ds => ds.data.shift());

    }

    graficaClima.update();

    // ===============================
    // GRAFICA LUZ
    // ===============================

    graficaLuz.data.labels.push(hora);

    graficaLuz.data.datasets[0].data.push(d.luz);

    if(graficaLuz.data.labels.length > 30){

      graficaLuz.data.labels.shift();

      graficaLuz.data.datasets.forEach(ds => ds.data.shift());

    }

    graficaLuz.update();

    // ===============================
    // UMBRALES
    // ===============================

    if(!umbralesCargados){

      document.getElementById('tMax').value = d.tMax;
      document.getElementById('tMin').value = d.tMin;
      document.getElementById('hMax').value = d.hMax;
      document.getElementById('hMin').value = d.hMin;

      umbralesCargados = true;

    }

  }
  catch(err){

    console.log(err);

  }

}

// ============================================================

async function guardar(){

  const q = new URLSearchParams({

    tMax:document.getElementById('tMax').value,
    tMin:document.getElementById('tMin').value,
    hMax:document.getElementById('hMax').value,
    hMin:document.getElementById('hMin').value

  });

  await fetch('/umbrales?' + q);

}

// ============================================================

window.onload = () => {

  actualizar();

  setInterval(actualizar,2000);

};

)rawliteral";

// ============================================================
// SERVIDOR
// ============================================================

void handleRaiz() {

  servidor.send_P(200, "text/html", PAGINA);
}

void handleJS() {

  servidor.send_P(200, "application/javascript", APP_JS);
}

void handleDatos() {

  String json = "{";

  json += "\"temp\":" + String(temperatura, 1) + ",";
  json += "\"hum\":" + String(humedad, 1) + ",";
  json += "\"luz\":" + String(luz) + ",";
  json += "\"estado\":" + String((int)estado) + ",";

  // --- Regresion lineal (Actividad 15) ---
  json += "\"m\":" + String(regM, 4) + ",";
  json += "\"b\":" + String(regB, 2) + ",";
  json += "\"pred_2min\":" + String(pred2min, 1) + ",";
  json += "\"pred_5min\":" + String(pred5min, 1) + ",";
  json += "\"n\":" + String(contadorMuestras) + ",";
  json += "\"seq\":" + String(totalLecturas) + ",";

  json += "\"tMax\":" + String(tempMax) + ",";
  json += "\"tMin\":" + String(tempMin) + ",";
  json += "\"hMax\":" + String(humMax) + ",";
  json += "\"hMin\":" + String(humMin);

  json += "}";

  servidor.send(200, "application/json", json);
}

void handleUmbrales() {

  if (servidor.hasArg("tMax"))
    tempMax = servidor.arg("tMax").toFloat();

  if (servidor.hasArg("tMin"))
    tempMin = servidor.arg("tMin").toFloat();

  if (servidor.hasArg("hMax"))
    humMax = servidor.arg("hMax").toFloat();

  if (servidor.hasArg("hMin"))
    humMin = servidor.arg("hMin").toFloat();

  servidor.send(200, "text/plain", "OK");
}

// ============================================================
// SENSORES
// ============================================================

void leerSensores() {

  float t = dht.readTemperature();

  float h = dht.readHumidity();

  if (!isnan(t))
    temperatura = t;

  if (!isnan(h))
    humedad = h;

  luz = 4095 - analogRead(PIN_LDR);
}

// ============================================================
// ALERTAS
// ============================================================

void actualizarSalidas() {

  bool fueraDeRango =
    temperatura > tempMax || temperatura < tempMin || humedad > humMax || humedad < humMin;

  // ===============================
  // MARGEN DE PRECAUCION
  // ===============================

  const float margenTemp = 2.0;

  const float margenHum = 5.0;

  bool precaucion =

    (temperatura > tempMax - margenTemp) || (temperatura < tempMin + margenTemp) ||

    (humedad > humMax - margenHum) || (humedad < humMin + margenHum);

  // ===============================
  // ESTADOS
  // ===============================

  if (fueraDeRango) {

    estado = EST_ALERTA;

  } else if (precaucion) {

    estado = EST_PRECAUCION;

  } else {

    estado = EST_OK;
  }

  // ===============================
  // LEDS
  // ===============================

  digitalWrite(PIN_LED_VERDE,
               estado == EST_OK ? HIGH : LOW);

  digitalWrite(PIN_LED_AMAR,
               estado == EST_PRECAUCION ? HIGH : LOW);

  digitalWrite(PIN_LED_ROJO,
               estado == EST_ALERTA ? HIGH : LOW);

  // ===============================
  // BUZZER
  // ===============================

  static unsigned long t0 = 0;

  static bool sonando = false;

  if (estado == EST_ALERTA) {

    if (millis() - t0 > 400) {

      t0 = millis();

      sonando = !sonando;

      if (sonando) {

        tone(PIN_BUZZER, 2000);

      } else {

        noTone(PIN_BUZZER);
      }
    }

  } else {

    noTone(PIN_BUZZER);
  }
}

// ============================================================
// REGRESIÓN LINEAL  (Actividad 15)
// ============================================================

// Inserta una nueva temperatura en el buffer de las últimas 10 lecturas.
// El buffer queda ordenado de la más antigua [0] a la más reciente [n-1].
void agregarMuestra(float t) {

  if (contadorMuestras < N_MUESTRAS) {

    // todavía hay hueco: simplemente la añadimos al final
    bufTemp[contadorMuestras] = t;
    contadorMuestras++;

  } else {

    // buffer lleno: descartamos la más antigua y desplazamos todo
    for (int i = 0; i < N_MUESTRAS - 1; i++) {
      bufTemp[i] = bufTemp[i + 1];
    }
    bufTemp[N_MUESTRAS - 1] = t;
    // contadorMuestras se queda en N_MUESTRAS (10)
  }
}

// Calcula la recta de mínimos cuadrados sobre el buffer
// y las predicciones a 2 y 5 minutos.
void calcularRegresion() {

  int n = contadorMuestras;

  // Con menos de 2 puntos no se puede ajustar una recta
  if (n < 2) {
    regM = 0;
    regB = (n == 1) ? bufTemp[0] : 0;
    pred2min = regB;
    pred5min = regB;
    return;
  }

  // ----- Sumatorias necesarias para mínimos cuadrados -----
  float suma_x  = 0;   // suma de los índices de tiempo
  float suma_y  = 0;   // suma de las temperaturas
  float suma_xy = 0;   // suma de x * y
  float suma_x2 = 0;   // suma de x al cuadrado

  for (int i = 0; i < n; i++) {

    float x = i;            // índice de tiempo: 0, 1, 2, ..., n-1
    float y = bufTemp[i];   // temperatura medida en ese instante

    suma_x  += x;
    suma_y  += y;
    suma_xy += x * y;
    suma_x2 += x * x;
  }

  // ---------- Implementación 1: pendiente m ----------
  //
  //        n * suma_xy - suma_x * suma_y
  //  m = ---------------------------------
  //        n * suma_x2 - (suma_x)^2
  //
  float denominador = (float)n * suma_x2 - suma_x * suma_x;

  if (denominador == 0) {        // evita la división por cero
    regM = 0;
  } else {
    regM = ((float)n * suma_xy - suma_x * suma_y) / denominador;
  }

  // ---------- Implementación 2: intercepto b ----------
  //
  //        suma_y - m * suma_x
  //  b = -----------------------
  //               n
  //
  regB = (suma_y - regM * suma_x) / (float)n;

  // ---------- Implementación 3: predicciones ----------
  //
  // El último dato ocupa x = n-1. El "x futuro" se mide a partir
  // de ahí sumando los pasos que equivalen a 2 y 5 minutos.
  //
  float xFuturo2 = (contadorMuestras - 1) + PASOS_2MIN;
  float xFuturo5 = (contadorMuestras - 1) + PASOS_5MIN;

  pred2min = regM * xFuturo2 + regB;
  pred5min = regM * xFuturo5 + regB;
}

// ============================================================
// SETUP
// ============================================================

void setup() {

  Serial.begin(115200);

  pinMode(PIN_LED_ROJO, OUTPUT);
  pinMode(PIN_LED_AMAR, OUTPUT);
  pinMode(PIN_LED_VERDE, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  dht.begin();

  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.print("Conectando");

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);

    Serial.print(".");
  }

  Serial.println("");

  Serial.println("WiFi conectado");

  Serial.println(WiFi.localIP());

  servidor.on("/", handleRaiz);

  servidor.on("/app.js", handleJS);

  servidor.on("/datos", handleDatos);

  servidor.on("/umbrales", handleUmbrales);

  servidor.begin();
}

// ============================================================
// LOOP
// ============================================================

void loop() {

  servidor.handleClient();

  if (millis() - ultimaLectura > INTERVALO) {

    ultimaLectura = millis();

    leerSensores();

    actualizarSalidas();

    // --- Regresion lineal (Actividad 15) ---
    agregarMuestra(temperatura);   // guarda la nueva temperatura en el buffer
    calcularRegresion();           // recalcula m, b y las predicciones
    totalLecturas++;               // contador total (identifica cada muestra)

    Serial.printf(
      "Temp: %.1f C | Hum: %.1f %% | Luz: %d | Estado: %d | "
      "m: %.4f | b: %.2f | Pred2min: %.1f | Pred5min: %.1f | n: %d\n",
      temperatura,
      humedad,
      luz,
      estado,
      regM,
      regB,
      pred2min,
      pred5min,
      contadorMuestras);
  }
}
