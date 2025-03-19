import serial
import threading
import sys
import crc8
import matplotlib.pyplot as plt
import re



running = True

activateTrain = 0
activateBell = 0
activateHeadlight = 0
triggerFrontCoupler = 0
triggerRearCoupler = 0
speed = 0
accel = 0
directionReverse = 0

# Configure serial port
if len(sys.argv) != 2:
    print("Usage: python miniterm.py <serial_port>")
    sys.exit(1)

serial_port = sys.argv[1]
ser = serial.Serial(serial_port, 115200, timeout=0.1)

def hex_to_bytes(hex_string):
    """Convert a hex string to bytes (e.g., '1A' -> b'\x1A')."""
    try:
        return bytes.fromhex(hex_string)
    except ValueError:
        print("Invalid hex input. Enter two-digit hex values (e.g., 1A, 0F).")
        return None

def read_serial():
    """Continuously read and print incoming serial data."""
    buffer = ""
    while running:
        data = ser.read(1000).decode('utf-8', errors='ignore')
        if data:
            buffer += data  # Append new data to the buffer
            lines = buffer.splitlines(keepends=True)
            for line in lines:
                if line.endswith('\n'):
                    buffer = buffer[len(line):]
                    line = line.strip()
                    #print(" -> raw line: ", line)
                    tick, values = filter_line(line)
                    if (tick is not None) and (values is not None):
                        print(f"Tick: {tick}, Values: {values}")
                        
                    else:
                        print("raw line: ", line)
                else:
                    buffer = line
            #print(data.decode('utf-8'), end='')  # Print as string with no newline

def filter_line(line):
    """Convert serial lines into plot data."""
    #line = "123, 456, 789"
    pattern = re.compile(r"(?P<tick>\d+)(?P<values>(\s*,\s*-?\d+)+)")
    match = pattern.match(line)
    if match is not None:
        tick = int(match.group("tick"))
        values = [int(v.strip()) for v in match.group("values").split(",") if v.strip()]
        return tick, values
    return None, None

def getCommandBytes():
    global activateTrain
    global activateBell
    global activateHeadlight
    global triggerFrontCoupler
    global triggerRearCoupler
    global speed
    global accel
    global directionReverse

    command = 0
    command |= activateTrain << 0
    command |= activateBell << 1
    command |= activateHeadlight << 2
    command |= triggerFrontCoupler << 3
    command |= triggerRearCoupler << 4
    command |= directionReverse << 5
    # Two spare bits not used
    command |= (speed & 0xF) << 8
    command |= (accel & 0xF) << 12

    return command.to_bytes(2, byteorder='little')

def user_input():
    global activateTrain
    global activateBell
    global activateHeadlight
    global triggerFrontCoupler
    global triggerRearCoupler
    global speed
    global accel
    global directionReverse
    global running

    """Get hex input from user asynchronously and send as binary."""
    while running:
        command = input().strip()
        if command == 'T':
            activateTrain = 1
        elif command == 't':
            activateTrain = 0
        elif command == 'B':
            activateBell = 1
        elif command == 'b':
            activateBell = 0
        elif command == 'H':
            activateHeadlight = 1
        elif command == 'h':
            activateHeadlight = 0
        elif command == 'F':
            triggerFrontCoupler = 1
        elif command == 'f':
            triggerFrontCoupler = 0
        elif command == 'R':
            triggerRearCoupler = 1
        elif command == 'r':
            triggerRearCoupler = 0
        elif command.startswith('s '):
            try:
                speed = int(command.split()[1])
            except ValueError:
                print("Invalid speed value")
        elif command.startswith('a '):
            try:
                accel = int(command.split()[1])
            except ValueError:
                print("Invalid acceleration value")
        elif command.startswith('d '):
            try:
                directionReverse = int(command.split()[1])
            except ValueError:
                print("Invalid direction value")
        elif command == '?':
            help()
        elif command == 'q':
            running = False
        else:
            print("Unknown command. Type '?' for help.")

        bytes = getCommandBytes()
        bytes = b'\xEB' + bytes
        hash = crc8.crc8()
        hash.update(bytes)
        crc_value = hash.digest()
        bytes += crc_value
        print(f"Packet bytes (big endian) = {bytes[::-1].hex().upper()}, b0={bytes[0]:02x}, b1={bytes[1]:02x}")
        ser.write(bytes)
        # hex_input = input().strip()
        # if len(hex_input) == 2:  # Ensure exactly 2 hex characters
        #     binary_data = hex_to_bytes(hex_input)
        #     if binary_data:
        #         ser.write(binary_data)
        #         #print(f"[Sent] {hex_input.upper()}")
        # else:
        #     print("Please enter exactly 2 hex characters (e.g., 'A5').")

def help():
    print("Commands:")
    print("  T - Activate train")
    print("  t - Deactivate train")
    print("  B - Activate bell")
    print("  b - Deactivate bell")
    print("  H - Activate headlight")
    print("  h - Deactivate headlight")
    print("  F - Trigger front coupler")
    print("  f - Reset front coupler")
    print("  R - Trigger rear coupler")
    print("  r - Reset rear coupler")
    print("  s <speed> - Set speed")
    print("  a <accel> - Set acceleration")
    print("  d <dir> - Set direction")
    print("  ? - Print this help message")
    print("  q - Quit")

def main():
    # filter_line("hello")
    # exit()
    # Start serial reading thread
    serial_thread = threading.Thread(target=read_serial)
    serial_thread.start()

    print("Starting serial monitor. Type two-digit hex values and then hit Enter to send (e.g., '1A').")
    print("Press Ctrl+C to exit.")

    # plt.plot([1, 2, 3, 4], [100, 200, 300, 400])
    # plt.ylabel('some numbers')
    # plt.show()


    try:
        user_input()  # Runs in main thread to handle input
    except KeyboardInterrupt:
        print("\nExiting...")
        running = False
        serial_thread.join(timeout=5)
        ser.close()
        sys.exit()

main()