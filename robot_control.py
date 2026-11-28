"""
Fast-feedback Python keyboard controller for Robot_Auto_Manual_O_Command.ino

Install:
    py -m pip install pyserial pynput

Run:
    py robot_controller_O_command_fast.py

Change SERIAL_PORT if Arduino is not on COM5.

Controls:
    M = Manual mode
    O = Automatic mode
    W = Forward
    S = Backward
    A = Left
    D = Right
    X = Stop
    + / - = Speed up/down (manual mode)
    Q = Quit

Movement is momentary: release W/A/S/D to send STOP.
This script prints local key feedback immediately. Arduino messages are
printed separately with the [ARDUINO] prefix.
"""

import time
import threading
import serial
from serial.tools import list_ports
from pynput import keyboard

SERIAL_PORT = "COM5"
BAUD_RATE = 9600

arduino = None
mode = "AUTO"
running = True
pressed = set()
lock = threading.Lock()


def list_serial_ports():
    ports = list(list_ports.comports())
    print("Detected serial ports:")
    if not ports:
        print("  No serial ports found.")
    for port in ports:
        print(f"  {port.device}: {port.description}")


def send(command):
    """Write command to Arduino. Return True if sent."""
    if arduino is None or not arduino.is_open:
        return False
    try:
        arduino.write(command.encode("ascii"))
        # Do not wait for Arduino to reply; reader thread handles replies.
        return True
    except (serial.SerialException, OSError) as error:
        print(f"\n[SERIAL ERROR] {error}", flush=True)
        return False


def read_arduino():
    """Background thread: read Arduino messages with a short timeout."""
    while running and arduino is not None and arduino.is_open:
        try:
            message = arduino.readline().decode("utf-8", errors="replace").strip()
            if message:
                print(f"\n[ARDUINO] {message}", flush=True)
        except (serial.SerialException, OSError):
            break


def get_character(key):
    try:
        return key.char.lower()
    except AttributeError:
        return None


def on_press(key):
    global mode, running

    char = get_character(key)

    if char == "q":
        print("\n[EXIT] Sending STOP and closing...", flush=True)
        send("X")
        running = False
        return False

    if char == "m":
        mode = "MANUAL"
        with lock:
            pressed.clear()
        send("X")
        send("M")
        print("\n[MODE] MANUAL", flush=True)
        return

    if char == "o":
        mode = "AUTO"
        with lock:
            pressed.clear()
        send("X")
        send("O")
        print("\n[MODE] AUTOMATIC", flush=True)
        return

    if char == "x":
        with lock:
            pressed.clear()
        send("X")
        print("\n[COMMAND] STOP", flush=True)
        return

    if mode == "MANUAL":
        if char in ("w", "a", "s", "d"):
            with lock:
                if char in pressed:
                    return
                pressed.add(char)

            if send(char.upper()):
                names = {
                    "w": "FORWARD",
                    "a": "LEFT",
                    "s": "BACKWARD",
                    "d": "RIGHT",
                }
                print(f"\n[MANUAL] {names[char]}", flush=True)

        elif char in ("+", "="):
            send("+")
            print("\n[MANUAL] SPEED UP", flush=True)

        elif char in ("-", "_"):
            send("-")
            print("\n[MANUAL] SPEED DOWN", flush=True)


def on_release(key):
    char = get_character(key)

    if mode == "MANUAL" and char in ("w", "a", "s", "d"):
        with lock:
            if char not in pressed:
                return
            pressed.discard(char)

        send("X")
        print("[MANUAL] KEY RELEASED -> STOP", flush=True)


def main():
    global arduino, running

    list_serial_ports()
    print(f"\nConnecting to {SERIAL_PORT} at {BAUD_RATE} baud...", flush=True)

    try:
        arduino = serial.Serial(
            SERIAL_PORT,
            BAUD_RATE,
            timeout=0.05,
            write_timeout=0.2
        )
        time.sleep(2)  # Arduino Uno resets when serial port opens
    except serial.SerialException as error:
        print(f"\n[ERROR] Cannot open {SERIAL_PORT}: {error}", flush=True)
        print("Check SERIAL_PORT and close Arduino IDE Serial Monitor.", flush=True)
        return

    reader = threading.Thread(target=read_arduino, daemon=True)
    reader.start()

    print("\n[CONNECTED] Arduino Uno connected.", flush=True)
    print("M=Manual | O=Automatic | W/A/S/D=Move | X=Stop | +/-=Speed | Q=Quit", flush=True)

    try:
        with keyboard.Listener(on_press=on_press, on_release=on_release) as listener:
            listener.join()
    except KeyboardInterrupt:
        print("\n[EXIT] Keyboard interrupt.", flush=True)
    finally:
        running = False
        try:
            send("X")
            time.sleep(0.1)
            arduino.close()
        except Exception:
            pass
        print("[DISCONNECTED]", flush=True)


if __name__ == "__main__":
    main()
