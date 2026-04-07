# IoT-Based Smart Irrigation System

A closed-loop, context-aware smart agriculture system that balances local hardware sensor data with global meteorological APIs to autonomously optimize soil moisture and prevent water waste.

## Project Overview
Traditional automated irrigation systems rely on rigid, blind timers that pump water regardless of actual environmental conditions (e.g., watering during a rainstorm). This project solves that by creating a hybrid IoT architecture. 

An ESP32 edge device calculates real-time soil evaporation using local heat and sunlight data, while simultaneously fetching live global rain forecasts. The water pump is strictly regulated by a mathematical decision engine, and all data is synchronized to a cloud backend for remote monitoring.

## Technology Stack
* **Hardware/Simulation:** ESP32 DevKit, DHT22 (Temp/Humidity), LDR (Photoresistor), OLED SSD1306 (Simulated via Wokwi).
* **Firmware:** C++ (Arduino Framework).
* **Cloud Backend:** Google Firebase Realtime Database (NoSQL).
* **Third-Party API:** OpenWeatherMap REST API (JSON deserialization).
* **Frontend Dashboard:** HTML5, CSS3, JavaScript (Firebase Web SDK).

## Key Features
1. **Mathematical Evaporation Modeling:** Replaces physical moisture sensors with a dynamic algorithm `Moisture -= (Temp * 0.1) + (Light * 0.005)` to simulate realistic soil drainage.
2. **Context-Aware Logic Engine:** The pump is hard-locked from turning on if the API detects incoming rain or if peak sunlight risks immediate evaporation.
3. **Live Web Command Center:** A custom dark-mode UI that listens to the Firebase data stream, updating the DOM in real-time without page refreshes.

## Repository Structure
* `sketch.ino` - The core C++ firmware for the ESP32.
* `diagram.json` - The Wokwi circuit topology file.
* `dashboard.html` - The frontend web UI.
* `Presentation_IoT.pdf` - Full academic slide deck outlining system architecture and future scope.

## How to Run
1. Open the `diagram.json` and `sketch.ino` in the Wokwi simulator.
2. Update the Firebase credentials and OpenWeatherMap API key in the C++ code.
3. Update the `databaseURL` inside `dashboard.html`.
4. Run the simulation and open `dashboard.html` in any modern web browser to view the live data stream.
