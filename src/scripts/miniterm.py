import serial
import threading
import sys
import time
import signal

running = True

def signal_handler(sig, frame):
    print("\nExiting...")
    global running
    running = False
    serial_thread.join(timeout=5)
    ser.close()
    sys.exit()

signal.signal(signal.SIGINT, signal_handler)
# Configure serial port (Adjust as needed)
ser = serial.Serial('/dev/cu.usbserial-1440', 115200, timeout=0.1)  # Change COM3 to /dev/ttyUSB0 on Linux

def hex_to_bytes(hex_string):
    """Convert a hex string to bytes (e.g., '1A' -> b'\x1A')."""
    try:
        return bytes.fromhex(hex_string)
    except ValueError:
        print("Invalid hex input. Enter two-digit hex values (e.g., 1A, 0F).")
        return None

def read_serial():
    """Continuously read and print incoming serial data."""
    while running:
        if ser.in_waiting:
            data = ser.read(ser.in_waiting)  # Read all available data
            print(data.decode('utf-8'), end='')  # Print as string with no newline
        time.sleep(0.05)  # Small delay to prevent CPU overuse

def user_input():
    """Get hex input from user asynchronously and send as binary."""
    while running:
        hex_input = input().strip()
        if len(hex_input) == 2:  # Ensure exactly 2 hex characters
            binary_data = hex_to_bytes(hex_input)
            if binary_data:
                ser.write(binary_data)
                #print(f"[Sent] {hex_input.upper()}")
        else:
            print("Please enter exactly 2 hex characters (e.g., 'A5').")

# Start serial reading thread
serial_thread = threading.Thread(target=read_serial, daemon=True)
serial_thread.start()

print("Starting serial monitor. Type two-digit hex values to send (e.g., '1A').")
print("Press Ctrl+C to exit.")

try:
    user_input()  # Runs in main thread to handle input
except KeyboardInterrupt:
    print("\nExiting...")
    ser.close()
    sys.exit()
