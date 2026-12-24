# Smart Railway Crossing Safety System

A miniature IoT model of a railway crossing. It detects a train, warns road traffic, closes the gate and shows the live status on a web dashboard served by the board itself.

## How it works

1. A force sensor (FSR) on the track detects the train.
2. The red LED turns on and the buzzer gives a warning.
3. A servo slowly closes the gate while the buzzer beeps.
4. When the sensor clears, a 30-second countdown starts.
5. If no new pressure arrives, the gate opens and the green LED turns on.

## Dashboard

The page updates every second and shows:

* Train detected or clear
* Gate open, moving or closed, with its angle
* Warning on or off
* Reopen countdown
* Live sensor reading and trigger threshold
* Number of detections
* A live view of the circuit

## Components

* NodeMCU ESP8266 (CP2102)
* TowerPro SG90 micro servo
* Force sensitive resistor (FSR), 14.7 mm
* 5 V buzzer
* Red and green LEDs
* Resistors
* Breadboard (400 points) and jumper wires

## Pins

| Part | NodeMCU pin |
|---|---|
| FSR (voltage divider output) | A0 |
| Servo signal | D4 |
| Buzzer | D5 |
| Red LED | D6 |
| Green LED | D7 |

The reading must rise when the FSR is pressed: connect the FSR between 3V3 and A0, and a resistor between A0 and GND.

## Setup

1. Install the Arduino IDE and add the ESP8266 board package.
2. Open `railway_crossing.ino` and select **NodeMCU 1.0 (ESP-12E Module)**.
3. Enter your Wi-Fi name and password at the top of the file. Do not commit your real password to GitHub.
4. Upload the sketch and open the Serial Monitor at **115200** baud.
5. Open the IP address it prints in a browser on the same Wi-Fi network.

## Calibration

The gate triggers when the sensor reading is above `threshold` (default 200). Watch the live reading on the dashboard with and without the train, then set `threshold` to a value between the two.

## Settings

| Variable | Default | Meaning |
|---|---|---|
| `threshold` | 200 | Sensor value that counts as a train |
| `gateOpenDelay` | 30000 | Wait before reopening, in milliseconds |
| `servoStepDelay` | 25 | Higher means a slower gate |
| `beepEveryNDegrees` | 6 | How often the buzzer toggles while the gate moves |
| `gateOpenAngle`, `gateClosedAngle` | 0, 90 | Servo positions |

## Limitations

* This is a model, not a real safety system.
* One pressure sensor cannot tell which way a train is going or confirm that it has passed.
* The detection count can rise more than once for one train if the pressure comes and goes.
