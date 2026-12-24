# Smart Railway Crossing Safety System

A miniature IoT model of a railway crossing. It detects a train, closes the gate, warns road traffic and shows the status on a web dashboard.

## How it works

1. A force sensor (FSR) on the track detects the train.
2. The buzzer and warning LED turn on, and road traffic gets a red signal.
3. A servo motor closes the gate.
4. The dashboard shows the current status.

## Dashboard

- Train: detected or clear
- Gate: open or closed
- Warning: on or off

## Components

- NodeMCU ESP8266 (CP2102)
- TowerPro SG90 micro servo motor
- Force sensitive resistor (FSR), 14.7 mm
- 5 V buzzer
- Red and green LEDs
- Resistors
- Breadboard (400 points)
- Jumper wires (male-male and male-female)

## Setup

1. Wire the components to the NodeMCU.
2. Enter your Wi-Fi name and password in the code.
3. Upload the code to the board and open the dashboard.
