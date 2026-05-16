# Estación Meteorológica ESP32 con Predicción de Temperatura

Estación meteorológica basada en **ESP32** que mide temperatura, humedad y luz,
y **predice la temperatura a 2 y 5 minutos** aplicando regresión lineal por
mínimos cuadrados. Todos los datos —incluidas las predicciones— se visualizan
en tiempo real desde un **dashboard web** servido por el propio ESP32.

> Proyecto desarrollado para la asignatura de **Sistemas Empotrados**
> (Proyecto Final — Predicción de Temperatura con Regresión Lineal).

---

## Características

- Lectura de **temperatura y humedad** (DHT11) y **luz ambiental** (LDR).
- **Predicción de temperatura** a 2 y 5 minutos mediante regresión lineal
  sobre las últimas 10 lecturas.
- **Dashboard web** servido por el ESP32, accesible desde cualquier navegador
  en la misma red WiFi (PC o móvil).
- Gráficas en tiempo real de clima y luz.
- **Tabla de historial** de lecturas con sus predicciones.
- Indicador de **tendencia** (subiendo / bajando / estable) según la pendiente.
- Sistema de **alertas** con LEDs y buzzer, y **umbrales configurables**
  desde la propia página.

---

## Hardware necesario

| Componente | Pin ESP32 |
|------------|-----------|
| DHT11 — DATA | GPIO 4 |
| LDR (fotorresistencia) | GPIO 34 |
| LED verde | GPIO 33 |
| LED amarillo | GPIO 26 |
| LED rojo | GPIO 25 |
| Buzzer | GPIO 19 |

El DHT11 se alimenta con 3.3 V y GND.

---

## Arquitectura

```
        DHT11 + LDR
            │
      ┌─────▼──────┐
      │   ESP32    │  ──── WiFi ────►  Navegador (PC / móvil)
      │ servidor   │                  http://<IP-del-ESP32>
      │   web      │
      └────────────┘
```

Un único ESP32 lee sus sensores, calcula la regresión y sirve el dashboard.
No requiere router externo más allá de la red WiFi para conectar el navegador,
ni un segundo dispositivo.

---

## Requisitos de software

- [Arduino IDE](https://www.arduino.cc/en/software)
- Soporte para placas ESP32 instalado en el IDE
- Librerías (Gestor de librerías de Arduino):
  - **DHT sensor library** (Adafruit)
  - **Adafruit Unified Sensor**

---

## Instalación y uso

1. Clonar el repositorio:
   ```bash
   git clone https://github.com/<tu-usuario>/<tu-repo>.git
   ```
2. Abrir `Estacion_Meteorologica_Predictiva.ino` en Arduino IDE.
3. Editar las credenciales de la red WiFi en el código:
   ```cpp
   const char* WIFI_SSID = "TU_RED";
   const char* WIFI_PASS = "TU_CONTRASEÑA";
   ```
4. Seleccionar la placa **ESP32 Dev Module** y el puerto COM correcto.
5. Subir el sketch.
6. Abrir el **Monitor Serie a 115200 baudios** y anotar la dirección IP
   que muestra el ESP32 al conectarse a la red.
7. Abrir esa IP en el navegador: `http://<IP-del-ESP32>`.

---

## ¿Cómo funciona la predicción?

El ESP32 guarda las **últimas 10 lecturas** de temperatura y ajusta la recta
que mejor se adapta a ellas mediante **mínimos cuadrados**:

```
ŷ = m · x + b
```

- `m` (pendiente): indica la tendencia de la temperatura.
- `b` (intercepto): valor de la recta en el instante inicial.

La predicción consiste en evaluar esa recta en un instante futuro
(`x` correspondiente a 2 o 5 minutos):

```
ŷ_futuro = m · x_futuro + b
```

Como la ventana de datos es corta, la predicción a varios minutos es una
**extrapolación** y resulta sensible a cambios bruscos de temperatura.

---

## Estructura del repositorio

```
.
├── Estacion_ESP32_Actividad_15.ino   # Sketch principal (incluye el dashboard web embebido)
└── README.md
```

---

## Datos que expone el ESP32

El endpoint `/datos` devuelve un JSON con las lecturas y la regresión:

```json
{
  "temp": 25.3, "hum": 60.1, "luz": 1800, "estado": 0,
  "m": 0.0123, "b": 24.10,
  "pred_2min": 25.5, "pred_5min": 25.9,
  "n": 10, "seq": 142
}
```

---

## Tecnologías

- **C++ / Arduino framework** para el firmware del ESP32
- **WebServer** (ESP32) para servir el dashboard
- **HTML + Bootstrap 5 + Chart.js** para la interfaz web
- **Regresión lineal por mínimos cuadrados** para la predicción

---

## Autor

Proyecto de la asignatura de Sistemas Empotrados.
Alejandro Castro Valenzuela 00000228536

## Licencia

Uso académico.
