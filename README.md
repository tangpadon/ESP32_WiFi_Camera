An IoT-based real-time surveillance and video streaming system developed using the **ESP32-CAM**. The system provides real-time camera streaming through a web browser and allows users to remotely control the camera's Pan-Tilt movement through a web interface.

## Features

* Real-time video streaming using ESP32-CAM
* Web-based interface for remote camera control
* Pan-Tilt control for adjusting the camera's viewing direction
* Servo motor control using ESP32
* Asynchronous web server for responsive web interaction
* Hardware power management adjustments for more stable operation

## Hardware

* ESP32-CAM
* Servo Motor for Pan-Tilt camera movement
* Camera module
* Power supply and related hardware components

## Software & Libraries

The project was developed using the Arduino environment with the following libraries:

* **AsyncTCP** `v1.1.4` — Provides asynchronous TCP communication for the ESP32 and supports the WebServer functionality.
* **ESP32Servo** `v3.0.9` — Used to control servo motors on ESP32 boards.
* **ESPAsyncWebServer** `v3.1.0` — Provides an asynchronous web server for ESP32, allowing the system to handle web requests and provide the camera control interface.

## System Overview

The ESP32-CAM acts as the main controller of the surveillance system. It captures and transmits video while also communicating with the web interface through the network.

Users can access the web interface through a browser to monitor the camera and control its Pan-Tilt direction. Commands from the web interface are processed by the ESP32 and used to control the connected servo motors.

The system combines **IoT, embedded programming, web technologies, and hardware control** into a single prototype for remote surveillance.

## Development

This project provided hands-on experience in:

* ESP32 embedded programming
* IoT system development
* Real-time video streaming
* Web-based hardware control
* Servo motor and Pan-Tilt control
* Asynchronous web server development
* Hardware power management and system stability

## Project Goal

The main goal of this project is to demonstrate how an **ESP32-CAM can be integrated with web technologies to create a remotely accessible surveillance system**, while providing practical experience in connecting embedded hardware with a web-based control interface.
