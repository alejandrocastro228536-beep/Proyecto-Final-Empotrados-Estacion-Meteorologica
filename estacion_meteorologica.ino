/*
 * ============================================================
 * ESTACIÓN METEOROLÓGICA ESP32 CON SERVIDOR WEB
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

async function actualizar(){

  try{

    const r = await fetch('/datos');

    const d = await r.json();

    document.getElementById('t').innerHTML = d.temp.toFixed(1);

    document.getElementById('h').innerHTML = d.hum.toFixed(0);

    document.getElementById('l').innerHTML = d.luz;

    actualizarEstado(d.estado);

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

    Serial.printf(
      "Temp: %.1f C | Hum: %.1f %% | Luz: %d | Estado: %d\n",
      temperatura,
      humedad,
      luz,
      estado);
  }
}