import time
import serial
from pynput.keyboard import Controller, Key

keyboard = Controller()
ser = serial.Serial('COM10', 115200, timeout=1)  # replace COM port
new_left = 0
new_right = 0
while True:
    line = ser.readline().decode().strip()
    print("From ESP32-1 via gateway:", line)
    if line:
        if line == "THROW":
            keyboard.press(Key.space)
            time.sleep(0.05)
            keyboard.release(Key.space)
            continue
        try:
            f = float(line)
            new_left = f > 300
            new_right = f < -300

            if new_left: keyboard.press(Key.left)
            if new_right: keyboard.press(Key.right)
            time.sleep(min(0.05, abs(f) / 30000))
            if new_left: keyboard.release(Key.left)
            if new_right: keyboard.release(Key.right)
        except ValueError:
            print(f"err: {line}")
            time.sleep(1)
            pass
        # send response
        ser.write(b"ACK\n")
