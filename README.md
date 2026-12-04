# 🌡️ Controlador de Temperatura con Lógica Difusa para Incubadora

Sistema de control de lazo cerrado basado en **Lógica Difusa (Inferencia Mamdani)** implementado en **Arduino Uno** para regular la temperatura interna de una incubadora mediante convección forzada, evitando sobreimpulsos térmicos.

## ⚙️ Características Principales
* **Algoritmo Embebido:** Implementación desde cero en C++ (Arduino) de funciones de pertenencia (trapezoidales y triangulares), evaluación de 5 reglas IF-THEN y desfuzificación por **Método del Centroide** (sumas de Riemann).
* **Validación Cruzada:** Comparación directa entre el modelo matemático en **MATLAB (Fuzzy Logic Designer)** y la respuesta discreta del microcontrolador (PWM de 0 a 255).
* **Electrónica de Potencia y Seguridad:** Etapa de conmutación con MOSFETs IRFZ44N, resistencias *pull-down*, diodo de rueda libre 1N4007 y modo de falla automático ante desconexión del sensor DHT22.

## 🛠️ Hardware Utilizado
* Microcontrolador Arduino Uno
* Sensor de temperatura y humedad DHT22
* Calefactor (resistencia de nicrom) y ventilador DC
* 2x MOSFET IRFZ44N + Diodo 1N4007 + Resistencias de protección (330 Ω / 1 kΩ y 10 kΩ)

## 📂 Contenido del Repositorio
* `*.ino` — Código fuente del controlador difuso para Arduino Uno.
* `*.fis` — Archivo del sistema de inferencia difusa diseñado en MATLAB.
* `*.pdf` — Informe técnico completo con el desarrollo matemático y pruebas experimentales.

## 📊 Resultados
El controlador estabilizó la planta térmica con un error mínimo en estado estacionario y una curva de calentamiento suave sin oscilaciones bruscas, superando el comportamiento tradicional On/Off.

## Prototipo y Circuito

![Planta térmica de la incubadora](imagenes/Diagrama%20del%20Controlador.png)

![Diagrama del circuito](imagenes/Diagrama%20del%20circuito.png)
