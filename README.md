# 🌦️ Estación Meteorológica Inteligente con ESP32
## Predicción de Temperatura mediante Regresión Lineal

Proyecto final de **Sistemas Empotrados** desarrollado con un **ESP32** como estación meteorológica inteligente capaz de:

- Medir temperatura, humedad e intensidad lumínica
- Servir un dashboard web en tiempo real
- Mostrar gráficas dinámicas
- Generar alertas mediante LEDs y buzzer
- Calcular predicciones de temperatura mediante regresión lineal

El sistema funciona completamente de forma autónoma utilizando un único ESP32 conectado a WiFi.

---

# 📑 Tabla de Contenido

- [📌 Descripción General](#-descripción-general)
- [🎯 Objetivos del Proyecto](#-objetivos-del-proyecto)
- [🧠 Regresión Lineal](#-regresión-lineal)
- [🛠️ Materiales Utilizados](#️-materiales-utilizados)
- [🔌 Diagrama de Conexión](#-diagrama-de-conexión)
- [🌐 Arquitectura del Sistema](#-arquitectura-del-sistema)
- [📚 Librerías Utilizadas](#-librerías-utilizadas)
- [🚀 Instalación y Configuración](#-instalación-y-configuración)
- [📊 Dashboard Web](#-dashboard-web)
- [📈 Sistema de Predicción](#-sistema-de-predicción)
- [🚨 Sistema de Alertas](#-sistema-de-alertas)
- [📡 API JSON](#-api-json)
- [🧪 Pruebas Realizadas](#-pruebas-realizadas)
- [⚠️ Problemas Encontrados](#️-problemas-encontrados)
- [🔮 Mejoras Futuras](#-mejoras-futuras)
- [📷 Evidencias](#-evidencias)
- [👨‍💻 Autor](#-autor)
- [📄 Licencia](#-licencia)

---

# 📌 Descripción General

Este proyecto consiste en una estación meteorológica inteligente basada en ESP32 que permite monitorear variables ambientales desde cualquier navegador conectado a la misma red WiFi.

El sistema captura datos de:

- Temperatura
- Humedad
- Intensidad de luz

y los presenta mediante una interfaz web moderna con gráficas dinámicas y predicciones de temperatura obtenidas mediante regresión lineal.

A diferencia de otros proyectos similares, esta implementación integra:

✅ Procesamiento estadístico embebido  
✅ Dashboard web interactivo  
✅ Sistema de alertas físicas  
✅ Historial de lecturas  
✅ Predicción de temperatura en tiempo real  

---

# 🎯 Objetivos del Proyecto

## Objetivo General

Desarrollar una estación meteorológica inteligente utilizando ESP32 capaz de monitorear y predecir el comportamiento de la temperatura mediante técnicas de regresión lineal.

---

## Objetivos Específicos

- Implementar lectura de sensores ambientales
- Crear un servidor web embebido
- Visualizar datos en tiempo real
- Aplicar regresión lineal por mínimos cuadrados
- Generar predicciones futuras
- Implementar un sistema de alertas
- Desarrollar una interfaz web intuitiva

---

# 🧠 Regresión Lineal

El proyecto implementa regresión lineal por mínimos cuadrados utilizando las últimas 10 muestras de temperatura.

La ecuación utilizada es:

```math
ŷ = mx + b
