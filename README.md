# 🌦️ Estación Meteorológica ESP32 con Servidor Web

Proyecto final de Sistemas Empotrados utilizando un ESP32 como estación meteorológica inteligente con monitoreo en tiempo real mediante una interfaz web.

---

# 📌 Características

✅ Lectura de temperatura y humedad con DHT11  
✅ Lectura de intensidad lumínica con LDR  
✅ Dashboard web en tiempo real  
✅ Gráficas dinámicas con Chart.js  
✅ Configuración de umbrales desde navegador  
✅ Sistema de alertas con LEDs y buzzer  
✅ Comunicación WiFi  
✅ Monitor serial para depuración  

---

# 🛠️ Materiales Utilizados

- 1 ESP32 Dev Module
- 1 Sensor DHT11
- 1 Módulo LDR
- 1 LED Rojo
- 1 LED Amarillo
- 1 LED Verde
- 3 Resistencias de 220 Ohms
- 1 Buzzer
- Protoboard
- Cables Jumper
- Cable USB
- Computadora con Arduino IDE

---

# 🔌 Conexiones

| Componente | GPIO ESP32 |
|---|---|
| DHT11 DATA | GPIO 4 |
| LDR AO | GPIO 34 |
| LED Rojo | GPIO 25 |
| LED Amarillo | GPIO 26 |
| LED Verde | GPIO 33 |
| Buzzer | GPIO 19 |

---

# 📶 Configuración WiFi

Antes de subir el código modifica:

const char* WIFI_SSID = "TU_WIFI";
const char* WIFI_PASS = "TU_PASSWORD";
