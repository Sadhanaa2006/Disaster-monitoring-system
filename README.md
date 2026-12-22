# 🌍 IoT-Based Disaster Monitoring System

An IoT-based disaster monitoring system developed using multiple ESP32 sensor nodes to monitor flood conditions, fire hazards and air pollution in real time.

The system uses Wi-Fi and MQTT communication to transmit environmental data from individual sensor nodes to a centralized ESP32 gateway.

## 📌 Project Overview

The main objective of this project is to develop a low-cost, scalable disaster monitoring system capable of identifying potentially dangerous environmental conditions.

The system consists of three independent monitoring nodes and one central gateway. Each node collects sensor readings, processes the data, classifies the disaster risk and transmits the information to the gateway.

## ✨ Features

- 🌊 Real-time Flood Monitoring
- 🔥 Fire and Smoke Detection
- 🌫️ Air Pollution Monitoring
- 🌡️ Temperature Monitoring
- 💧 Humidity Monitoring
- 🌧️ Rain Intensity Monitoring
- 📡 Wireless MQTT Communication
- 📊 Centralized Data Monitoring
- 🚦 Automatic Disaster Risk Classification
- 🔗 Multi-Node ESP32 Communication

## 🛠️ Hardware Components

| Component | Purpose |
|---|---|
| ESP32 | Processing and wireless communication |
| HC-SR04 | Water level monitoring |
| Rain Sensor | Rain intensity monitoring |
| Flame Sensor | Fire detection |
| MQ-2 | Smoke and gas detection |
| MQ-135 | Air pollution monitoring |
| DHT22 | Temperature and humidity monitoring |

## 📊 Monitoring Nodes

### 🌊 Node 1 – Flood Monitoring

Monitors water levels and rainfall conditions to identify potential flood risks.

**Parameters monitored:**
- Water surface distance
- Rain intensity
- Temperature
- Humidity
- Flood risk status

### 🔥 Node 2 – Fire Monitoring

Monitors environmental conditions associated with potential fire hazards.

**Parameters monitored:**
- Flame detection
- Smoke sensor value
- Temperature
- Humidity
- Fire risk status

### 🌫️ Node 3 – Air Pollution Monitoring

Monitors surrounding air quality using the MQ-135 sensor.

**Parameters monitored:**
- Air quality sensor value
- Temperature
- Humidity
- Pollution risk status

### 🖥️ Main Node – Central Gateway

The central ESP32 gateway receives data from all three monitoring nodes through the MQTT broker.

**Functions:**
- Receives data from all three nodes
- Displays real-time sensor readings
- Displays disaster risk status
- Provides centralized monitoring

## 🚦 Disaster Risk Classification

| Status | Description |
|---|---|
| 🟢 SAFE | Normal environmental conditions |
| 🟡 WARNING | Abnormal environmental conditions |
| 🔴 DANGER | Potentially critical disaster conditions |

## 📡 MQTT Communication

Each sensor node publishes its processed data in JSON format to a dedicated MQTT topic.

| Node | MQTT Topic |
|---|---|
| Flood Monitoring | `indusshield/flood` |
| Fire Monitoring | `indusshield/fire` |
| Air Pollution | `indusshield/air` |

The central gateway subscribes to all three topics and receives the transmitted data.

## 💻 Software and Technologies

- ESP32
- Arduino C++
- Velxio Simulator
- MQTT Protocol
- HiveMQ Broker
- Wi-Fi Communication
- JSON Data Format

## 📸 Screenshots

### Circuit Diagram
![Circuit Diagram](Circuit%20Diagram.png)

### 🌊 Flood Monitoring Output
![Flood Monitoring](Output%20-%20Flood.png)

### 🔥 Fire Monitoring Output
![Fire Monitoring](Output%20-%20Fire%20.png)

### 🌫️ Air Pollution Monitoring Output
![Air Pollution Monitoring](Output%20-%20Air.png)

### 🖥️ Central Gateway Output
![Gateway Output](Output%20-%20Gateway.png)

## ⚙️ Working Principle

→ ESP32 initializes the connected sensors.

→ Each monitoring node collects environmental data.

→ ESP32 processes the sensor readings.

→ Disaster risk status is classified as SAFE, WARNING or DANGER.

→ Sensor data is converted into JSON format.

→ Data is transmitted through Wi-Fi using MQTT.

→ The central gateway receives data from all three nodes.

→ Environmental readings and disaster statuses are displayed in the Serial Monitor.

## 🎯 Applications

→ Smart Cities

→ Disaster Management Systems

→ Flood-Prone Areas

→ Industrial Safety Monitoring

→ Environmental Monitoring

→ Smart Campuses

→ Early Warning Systems


## 👩‍💻 Author

**Sadhanaa2006**

ECE Student | Embedded Systems & IoT Enthusiast
