# Arduino 5-Sensor Line-Following Robot Car

An Arduino Uno robot car with **automatic line-following**, **manual keyboard control**, and **ultrasonic obstacle stopping**. A Python desktop application sends movement commands to the Arduino over USB serial.

![Arduino 5-Sensor Line-Following Robot Car](<Arduino 5-Sensor Line-Following Robot.png>)

## Features

- Automatic line-following using five digital ground/IR sensors.
- Obstacle detection with an ultrasonic distance sensor.
- Manual forward, backward, left, right, and stop commands.
- Adjustable manual motor speed.
- USB serial communication at 9600 baud.
- Momentary keyboard movement: releasing a movement key sends a stop command.

## Hardware

The Arduino sketch is configured for the following components:

- Arduino Uno
- L298N-compatible dual H-bridge motor driver (as specified in the sketch)
- Two DC drive motors and robot chassis
- Five digital ground/line sensors
- Ultrasonic sensor (TRIG/ECHO)
- Battery/power supply suitable for the motors and driver
- USB cable for connecting the Arduino to the computer

> **Important:** Check the labels and electrical specifications on your actual motor-driver board before wiring. The supplied board photo alone does not establish its exact model or terminal order.

## Pin connections

### Five ground/line sensors

| Sensor output | Arduino Uno pin |
|---|---:|
| OUT1 | D7 |
| OUT2 | D8 |
| OUT3 | D10 |
| OUT4 | D11 |
| OUT5 | D12 |

The sketch assumes the sensors are active-low and detect a dark line. These settings are defined by `SENSOR_ACTIVE_LOW` and `LINE_DARK` in the `.ino` file. Change them if your sensor module behaves differently.

### Motor driver

| Motor-driver signal | Arduino Uno pin |
|---|---:|
| ENA | D2 |
| IN1 | D3 |
| IN2 | D5 |
| IN3 | D6 |
| IN4 | D9 |
| ENB | D4 |

The sketch uses ENA/ENB with `analogWrite()` to set motor speed. **Arduino Uno D2 and D4 are not PWM pins.** On a standard Uno, PWM is available on D3, D5, D6, D9, D10, and D11. Therefore, the current ENA=D2 and ENB=D4 configuration will not provide normal variable-speed PWM control. Review the wiring and move the enable connections to suitable free PWM pins, then update the pin definitions, before relying on speed control. Ensure the revised pins do not conflict with the sensor and direction pins.

### Ultrasonic sensor

| Sensor wire / signal | Connection |
|---|---|
| Red / VCC | 5V |
| Brown / GND | GND |
| Orange / TRIG | A0 |
| Yellow / ECHO | A1 |

Use a common ground between the Arduino, motor driver, sensors, and power system. Do not power motors directly from an Arduino I/O pin.

## Repository files

```text
.
├── robot_auto_manual_line_follower.ino   # Arduino firmware
├── robot_control.py                       # Python keyboard controller
└── README.md                               # Project documentation
```

If you rename either source file, update the commands below accordingly.

## Software requirements

### Arduino

- Arduino IDE
- Arduino Uno board support

No third-party Arduino library is used by the supplied sketch; it uses the standard Arduino core functions.

### Python controller

- Python 3
- `pyserial`
- `pynput`

Install the dependencies:

```bash
python -m pip install pyserial pynput
```

On Windows, `py` can be used instead of `python`:

```powershell
py -m pip install pyserial pynput
```

## Setup and run

1. Assemble the chassis, motors, sensors, motor driver, and ultrasonic sensor.
2. Check all power and ground connections. Keep the wheels off the floor during the first motor test.
3. Open `robot_auto_manual_line_follower.ino` in Arduino IDE.
4. Select **Arduino Uno** and the correct serial/COM port.
5. Upload the sketch to the board.
6. Connect the Arduino to the computer over USB.
7. Open `robot_control.py` and set `SERIAL_PORT` to the Arduino's port. The default in this script is `COM5`:

   ```python
   SERIAL_PORT = "COM5"
   BAUD_RATE = 9600
   ```

8. Close Arduino IDE Serial Monitor (only one program can normally use the serial port at a time).
9. Run the Python controller:

   ```bash
   python robot_control.py
   ```

   On Windows:

   ```powershell
   py robot_control.py
   ```

The controller lists detected serial ports, connects at 9600 baud, and prints Arduino responses with the `[ARDUINO]` prefix.

## Keyboard controls

| Key | Action | Mode |
|---|---|---|
| `M` | Switch to manual mode | Any |
| `O` | Switch to automatic mode | Any |
| `W` | Forward while held | Manual |
| `S` | Backward while held | Manual |
| `A` | Turn left while held | Manual |
| `D` | Turn right while held | Manual |
| `X` | Stop motors | Any |
| `+` / `-` | Increase / decrease speed by 10 | Manual |
| `Q` | Send stop and quit the controller | Any |

Movement is momentary: when `W`, `A`, `S`, or `D` is released in manual mode, the Python controller sends `X` to stop the motors. Manual speed is limited in the Arduino sketch to the range 60–255.

## Serial command reference

The Python application communicates with the Arduino using single-character commands:

| Command | Meaning |
|---|---|
| `M` | Manual mode |
| `O` | Automatic mode |
| `W` | Forward (manual mode) |
| `S` | Backward (manual mode) |
| `A` | Left (manual mode) |
| `D` | Right (manual mode) |
| `X` | Stop |
| `+` | Increase manual speed by 10 |
| `-` | Decrease manual speed by 10 |

The Arduino reports mode changes and speed updates over serial, for example `MODE:MANUAL`, `MODE:AUTO`, and `SPEED:160`.

## How automatic mode works

1. The robot reads all five ground sensors.
2. Each sensor is assigned a position weight: `-4`, `-2`, `0`, `2`, and `4` from left to right.
3. The average weight of the sensors detecting the line determines the steering correction.
4. If no sensor sees the line, the robot searches in the direction of the last detected line position. If no previous direction is known, it stops.
5. Before following the line, the robot checks the ultrasonic distance. If an obstacle is detected closer than the configured threshold, the motors stop.

### Default firmware settings

| Setting | Default |
|---|---:|
| Manual speed | 160 |
| Automatic base speed | 135 |
| Automatic turning speed | 115 |
| Obstacle stop distance | 15 cm |
| Serial baud rate | 9600 |
| Sensor count | 5 |

These values are defined near the top of the Arduino sketch and can be tuned for the robot, sensor height, track, motor characteristics, and battery voltage.

## Troubleshooting

- **Python cannot open the serial port:** Confirm `SERIAL_PORT`, reconnect the USB cable, and close Arduino IDE Serial Monitor or any other serial terminal.
- **No serial port is listed:** Check the USB cable, USB-to-serial driver, and Device Manager (Windows).
- **Python reports a missing module:** Run `python -m pip install pyserial pynput` using the same Python installation that runs the script.
- **Robot moves in the wrong direction:** Check motor polarity and the IN1–IN4 wiring. Swap the motor leads or adjust the direction logic as appropriate.
- **Line following behaves backwards:** Check sensor order, sensor output polarity, and the `SENSOR_ACTIVE_LOW` / `LINE_DARK` settings.
- **Robot does not stop for obstacles:** Check TRIG/ECHO wiring, sensor power, common ground, and `OBSTACLE_STOP_CM`.
- **Speed adjustment has little or no effect:** Verify that the motor-driver enable pins are connected to PWM-capable Arduino pins. The current D2/D4 enable assignments are not PWM-capable on an Uno.

## Safety notes

- Test with the wheels lifted before placing the robot on the floor.
- Keep fingers, hair, and loose cables away from wheels and gears.
- Use a motor supply within the ratings of the motors and driver.
- Verify polarity and wiring before powering the circuit; incorrect wiring can damage components.
- The ultrasonic stop is a simple software threshold, not a certified safety system. Supervise the robot during operation and provide a physical stop/power disconnect.

## Notes

This README documents the uploaded Arduino sketch and Python controller. The pin assignments and behavior above reflect those files; verify the physical wiring before applying power, especially the motor-driver enable/PWM connections.



## 🎥 Project Demo

Watch the Arduino 5-Sensor Line-Following Robot in action!

[![Arduino 5-Sensor Line-Following Robot](https://img.youtube.com/vi/jjjiFXwIbhg/hqdefault.jpg)](https://youtube.com/shorts/jjjiFXwIbhg?si=t-SxtcktWMDJDS84)

▶️ [Watch Full Demo on YouTube](https://youtube.com/shorts/jjjiFXwIbhg?si=t-SxtcktWMDJDS84)
