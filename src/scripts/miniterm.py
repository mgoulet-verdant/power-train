import serial
import threading
import sys
import crc8
import matplotlib.pyplot as plt
import re
import queue


running = True
plotting = False
data_queue = queue.Queue()

activateTrain = 0
activateBell = 0
activateHeadlight = 0
triggerFrontCoupler = 0
triggerRearCoupler = 0
speed = 0
accel = 0
directionReverse = 0
trace = 0
print_trace = False

# Indicates if the message is a CtrlCommand_t or a RampCommand_t; True means CtrlCommand_t
controlPayload = False
rampPayload = False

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
                        if (plotting):
                            #print("raw plot line: ", line)
                            if print_trace:
                                print(f"Plotting: {tick}: {values}")
                            data_queue.put((tick, values))
                        else:
                            if print_trace:
                                print(f"Not plotting: {tick}: {values}")
                    else:
                        print(line)
                else:
                    buffer = line
            #print(data.decode('utf-8'), end='')  # Print as string with no newline

def filter_line(line):
    """Convert serial lines into plot data."""
    #line = "123, 456, 789"
    pattern = re.compile(r"(?P<tick>[\da-fA-F]+)(?P<values>(\s*,\s*-?[\da-fA-F]+)+)")
    match = pattern.match(line)
    if match is not None:
        tick = int(match.group("tick"))
        values = [int(v.strip(), 16) for v in match.group("values").split(",") if v.strip()]
        return tick, values
    return None, None

def start_plot():
    global data_queue
    global plotting
    print("Starting plot...")
    while not data_queue.empty():
        try:
            data_queue.get_nowait()  # Remove an item without blocking
        except queue.Empty:
            break
    plotting = True

def stop_plot():
    global plotting
    global data_queue
    print("Stopping plot...")
    plotting = False
    timestamps = []
    trajectory_values = []
    position_values = []
    command_values = []
    error_values = []
    integrator_values = []

    # Extract trace flags from the global trace variable
    trajectory_enabled = (trace & 0x01) != 0
    position_enabled = (trace & 0x02) != 0
    command_enabled = (trace & 0x04) != 0
    error_enabled = (trace & 0x08) != 0
    integrator_enabled = (trace & 0x10) != 0

    while not data_queue.empty():
        try:
            tick, values = data_queue.get_nowait()
            timestamps.append(tick)
            valuePosition = 0
            if trajectory_enabled and len(values) > valuePosition:
                trajectory_values.append(values[valuePosition])
                valuePosition += 1
            if position_enabled and len(values) > valuePosition:
                position_values.append(values[valuePosition])
                valuePosition += 1
            if command_enabled and len(values) > valuePosition:
                command_values.append(values[valuePosition])
                valuePosition += 1
            if error_enabled and len(values) > valuePosition:
                error_values.append(values[valuePosition])
                valuePosition += 1
            if integrator_enabled and len(values) > valuePosition:
                integrator_values.append(values[valuePosition])
                valuePosition += 1
        except queue.Empty:
            break

   

    print(f"Trace Flags - Trajectory: {trajectory_enabled}, Position: {position_enabled}, Command: {command_enabled}, Error: {error_enabled}, Integrator: {integrator_enabled}")
    

    # Plot the data after exiting the loop
    plt.figure()
    if trajectory_enabled:
        plt.plot(timestamps, trajectory_values, label="Trajectory")
    if position_enabled:
        plt.plot(timestamps, position_values, label="Position")
    if command_enabled:
        plt.plot(timestamps, command_values, label="Command")
    if error_enabled:
        plt.plot(timestamps, error_values, label="Error")
    if integrator_enabled:
        plt.plot(timestamps, integrator_values, label="Integrator")
    #plt.plot(timestamps, v1_values, label="v1")
    # plt.plot(timestamps, v2_values, label="v2")
    # plt.plot(timestamps, v3_values, label="v3")
    plt.xlabel("Time (ms)")
    plt.ylabel("Values")
    plt.legend()
    plt.title("Serial Data Plot")
    plt.show()
    print("Plotting complete.")

def get_control_command_bytes():
    global activateTrain
    global activateBell
    global activateHeadlight
    global triggerFrontCoupler
    global triggerRearCoupler
    global directionReverse
    global trace

    ctrl_command = 0
    ctrl_command |= (0 & 3) << 0 # 2-bit '0' indicates CtrlCommand_t
    ctrl_command |= (activateTrain & 1) << 2
    ctrl_command |= (activateBell & 1) << 3
    ctrl_command |= (activateHeadlight & 1) << 4
    ctrl_command |= (triggerFrontCoupler & 1) << 5
    ctrl_command |= (triggerRearCoupler & 1) << 6
    ctrl_command |= (trace & 0xFFFF) << 16

    return ctrl_command.to_bytes(4, byteorder='little')

def get_ramp_command_bytes():
    global speed
    global accel
    ramp_command = 0
    ramp_command |= (1 & 3) << 0 # 2-bit '1' indicates RampCommand_t
    accelbits = int(accel * 16.0) & 0x3FFF
    ramp_command |= accelbits << 2
    speedbits = int(speed * 16.0) & 0xFFFF
    ramp_command |= speedbits << 16

    return ramp_command.to_bytes(4, byteorder='little')

def user_input():
    global controlPayload
    global activateTrain
    global activateBell
    global activateHeadlight
    global triggerFrontCoupler
    global triggerRearCoupler
    global speed
    global accel
    global directionReverse
    global running
    global trace

    """Get hex input from user asynchronously and send as binary."""
    while running:
        raw_input = input().strip()
        commands = raw_input.split(";")
        try:
            for command in commands:
                process_single_command(command.strip())
            send_commands()
        except ValueError as e:
            print(f"Error processing command(s): {raw_input}: {e}")
            help()

def process_single_command(command):
    global controlPayload
    global rampPayload
    global activateTrain
    global activateBell
    global activateHeadlight
    global triggerFrontCoupler
    global triggerRearCoupler
    global speed
    global accel
    global directionReverse
    global running
    global trace
    global print_trace
    
    # trace 3; ramp 10 1; plot 1; enable 1; sleep 5000; ramp 10 2; sleep 5000; enable 0; plot 0  

    command_values = []
    if get_command_values(command, 'enable', command_values, [(0, 1)], ["activate"]):
        activateTrain = command_values[0]
        controlPayload = True
        return

    if get_command_values(command, 'bell', command_values, [(0, 1)]):
        activateBell = command_values[0]
        controlPayload = True
        return
    
    if get_command_values(command, 'headlight', command_values, [(0, 1)]):
        activateHeadlight = command_values[0]
        controlPayload = True
        return
    
    if get_command_values(command, 'front', command_values, [(0, 1)]):
        triggerFrontCoupler = command_values[0]
        controlPayload = True
        return
    
    if get_command_values(command, 'rear', command_values, [(0, 1)]):
        triggerRearCoupler = command_values[0]
        controlPayload = True
        return
    
    if get_command_values(command, 'ramp', command_values, [(-128.0, 128.0), (-512.0, 512.0)], ["speed rot/sec", "accel rot/sec^2"]):
        speed = command_values[0]
        accel = command_values[1]
        rampPayload = True
        return
    
    if get_command_values(command, 'trace', command_values, [(0, 65536)], ["trace bits"]):
        trace = command_values[0]
        controlPayload = True
        return
    
    if get_command_values(command, 'sleep', command_values, [(0, 1000000)], ["ms"]):
        # Use sleep as a flush-point for whatever commands have been made so far
        send_commands()
        
        ms = command_values[0]
        print(f"Sleeping for {ms} ms...")
        threading.Event().wait(ms / 1000.0)
        print(f"Done sleeping for {ms} ms")
        return
    
    if get_command_values(command, 'plot' , command_values, [(0, 1)], ["start/stop"]):
        if command_values[0] == 1:
            start_plot()
        else:
            stop_plot()
        return

    if command == '~':
        print_trace = not print_trace
        print(f"Print trace: {print_trace}")
        return
    
    if command == '?':
        help()
        return
    
    if command == 'q':
        running = False
        return
    
    print("Unknown command. Type '?' for help.")



    # if command.startswith('enable'):
    #     activateTrain = get_command_value(command, 'enable')
    #     controlPayload = True
    # elif command.startswith('bell'):

    #     cmd_parts = command.split()
    #     if len(cmd_parts) != 2:
    #         print("Invalid bell command. Usage: bell <value>")
    #         return
    #     try:
    #         bell_value = int(command.split()[1])
    #         if bell_value not in [0, 1]:
    #             print("Invalid bell value. Use 0 or 1.")
    #             return
    #         activateBell = bell_value
    #         controlPayload = True
    #     except ValueError:
    #         print("Invalid bell value. Use 0 or 1.")
    # elif command == 'b':
    #     activateBell = 0
    #     controlPayload = True
    # elif command == 'H':
    #     activateHeadlight = 1
    # elif command == 'h':
    #     controlPayload = True
    #     activateHeadlight = 0
    # elif command == 'F':
    #     triggerFrontCoupler = 1
    #     controlPayload = True
    # elif command == 'f':
    #     triggerFrontCoupler = 0
    #     controlPayload = True
    # elif command == 'R':
    #     triggerRearCoupler = 1
    #     controlPayload = True
    # elif command == 'r':
    #     triggerRearCoupler = 0
    #     controlPayload = True
    # elif command.startswith('ramp'):
    #     cmd_parts = command.split()
    #     if len(cmd_parts) != 3 and len(cmd_parts) != 2:
    #         print("Invalid ramp command. Usage: ramp <speed> [<accel>]")
    #         return
    #     try:
    #         speed = float(command.split()[1])
    #         if len(cmd_parts) == 3:
    #             # If acceleration is provided, use it
    #             accel = float(command.split()[2])
    #         rampPayload = True
    #     except ValueError:
    #         print("Invalid speed or acceleration value: " + ValueError)
    # elif command.startswith('plot'):
    #     plot_cmd = command.split()[1]
    #     if (plot_cmd == "start"):
    #         start_plot()
    #     elif (plot_cmd == "stop"):
    #         stop_plot()
    #     else:
    #         print("Invalid plot command. Use 'plot start' or 'plot stop'")
    #         help()
    # elif command.startswith('trace '):
    #     try:
    #         trace = int(command.split()[1])
    #         controlPayload = True
    #         print(f"Trace value set to: {trace:#02x}")
    #     except ValueError:
    #         print("Invalid trace value")

def get_command_values(command, filtered_command, value_ref, ranges, params=None):
    """Extract the values for the command. If the command starts with the filtered command, then extract the values
    to the right of the command. Return True if the values are valid and filtered, otherwise return False. 
    The actual values are returned via the value_ref parameter. The cardinality of the ranges array dictates how many 
    values are expected. If the ranges contain floats, the returned values are converted to floats; otherwise, they 
    are converted to ints."""
    
    if not command.startswith(filtered_command):
        return False
    
    if not params:
        params = ["value"] * len(ranges)
    
    if len(params) != len(ranges):
        raise ValueError(f"Length of 'params' ({len(params)}) must match length of 'ranges' ({len(ranges)}).")
    usage_params = " ".join([f"<{param} [{r[0]}, {r[1]}]>" for param, r in zip(params, ranges)])
    
    usage = f"Usage: {filtered_command} {usage_params}"
    
    cmd_parts = command.split()
    if len(cmd_parts) != len(ranges) + 1:
        raise ValueError(f"Invalid {filtered_command} command. Usage: {usage}")
    
    try:
        for i, range_pair in enumerate(ranges):
            value = float(cmd_parts[i + 1]) if any(isinstance(x, float) for x in range_pair) else int(cmd_parts[i + 1])
            if value < range_pair[0] or value > range_pair[1]:
                raise ValueError(f"Value {value} out of range {range_pair} for {filtered_command}.")
            value_ref.append(value)
    except ValueError as e:
        raise ValueError(f"Invalid {filtered_command} value: {e}: Usage: {usage}")
    
    return True

def send_commands():
    global controlPayload
    global rampPayload

    if controlPayload:
        bytes = get_control_command_bytes()
        send_payload_bytes(bytes)
    if rampPayload:
        bytes = get_ramp_command_bytes()
        send_payload_bytes(bytes)

    controlPayload = False
    rampPayload = False

def send_payload_bytes(bytes):
    bytes = b'\xEB' + bytes
    hash = crc8.crc8()
    hash.update(bytes)
    crc_value = hash.digest()
    bytes += crc_value
    print(f"Packet bytes (big endian) = {bytes[::-1].hex().upper()}")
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
    print("  P - Start plotting")
    print("  p - Stop plotting")
    print("  trace <value> - Set trace value")
    print("  ? - Print this help message")
    print("  q - Quit")

def main():
    global running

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