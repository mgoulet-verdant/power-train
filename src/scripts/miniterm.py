import serial
import threading
import sys
import crc8
import matplotlib.pyplot as plt
import re
import queue
from command import Command, CommandParameter

class CommandContext:
    def __init__(self):
        self.all_commands = [
            Command("enable", "Enables or disables the train", [CommandParameter("activate", (0, 1), 0)], action=self.indicate_control_command),
            Command("bell", "Activates or deactivates the bell", [CommandParameter("activate", (0, 1), 0)], action=self.indicate_control_command),
            Command("headlight", "Activates or deactivates the headlight", [CommandParameter("activate", (0, 1), 0)], action=self.indicate_control_command),
            Command("front", "Triggers or resets the front coupler", [CommandParameter("trigger", (0, 1), 0)], action=self.indicate_control_command),
            Command("rear", "Triggers or resets the rear coupler", [CommandParameter("trigger", (0, 1), 0)], action=self.indicate_control_command),
            Command("trace", "Enables tracing of any of 16 values", [CommandParameter("trace", (0, 65536), 0)], action=self.indicate_control_command),
            Command("ramp", "Commands the train speed and acceleration from the current speed and position", [CommandParameter("speed", (-128.0, 128.0), 0), CommandParameter("accel", (-512.0, 512.0), 0)], action=self.indicate_ramp_command),
            Command("sleep", "Flushes all commands sent up until now and executes a blocking delay", [CommandParameter("ms", (0, 1000000), 0)], action=self.handle_sleep),
            Command("plot", "Starts a plot data acquisition stream", [CommandParameter("start_stop", (0, 1), 0)], action=self.handle_plot),
            Command("?", "Prints this help", [], action=self.handle_help),
            Command("q", "Exits the miniterm", [], action=self.handle_quit),
            Command("~", "Toggles verbose print-tracing of the plot data being acquired or not", [], action=self.handle_print_trace),
        ]
        self.control_command = False
        self.ramp_command = False
        self.print_trace = False

    def get_command(self, command_name):
        for command in self.all_commands:
            if command.name == command_name:
                return command
        raise ValueError(f"Command '{command_name}' not found.")

    def handle_help(self, _):
        print("Commands:")
        print("  enable <0|1> - Activate (1) or deactivate (0) the train")
        print("  bell <0|1> - Activate (1) or deactivate (0) the bell")
        print("  headlight <0|1> - Activate (1) or deactivate (0) the headlight")
        print("  front <0|1> - Trigger (1) or reset (0) the front coupler")
        print("  rear <0|1> - Trigger (1) or reset (0) the rear coupler")
        print("  ramp <speed [-128.0, 128.0]> <accel [-512.0, 512.0]> - Set speed and acceleration")
        print("  trace <value [0, 65536]> - Set trace value (bitmask)")
        print("  sleep <ms [0, 1000000]> - Pause execution for the specified milliseconds")
        print("  plot <0|1> - Start (1) or stop (0) plotting")
        print("  ~ - Toggle print trace")
        print("  ? - Print this help message")
        print("  q - Quit")

    def indicate_control_command(self, _):
        self.control_command = True

    def indicate_ramp_command(self, _):
        self.ramp_command = True
    
    def handle_sleep(self, ms):
        print(f"Sleeping for {ms} ms...")
        threading.Event().wait(ms / 1000.0)
        print(f"Done sleeping for {ms} ms")

    def handle_plot(self, start_stop):
        # TODO
        pass

    def handle_print_trace(self, _):
        pass
    
    def handle_quit(self, _):
        global running
        running = False

command_context = CommandContext()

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

def user_input2():
    global command_context

    while running:
        raw_input = input().strip()
        individual_command = raw_input.split(";")
        try:
            for cmd in command_context.all_commands:
                if cmd.extract_from_command(individual_command[0]):
                    cmd.invoke()
            
            #send_commands2()
        except ValueError as e:
            print(f"Error processing command(s): {raw_input}: {e}")
            help()


    for cmd in command_specs:
        print(cmd.help)

    cmd = Command("ramp", [CommandParameter("speed", (-128.0, 128.0), 0), CommandParameter("accel", (-512.0, 512.0), 0)])
    cmd.extract_from_command("ramp 10 1")
    print(f"Command: {cmd.name}, values: {cmd.values}")
    speed = cmd.get_value("speed")
    accel = cmd.get_value("accel")
    bad = cmd.get_value("bad")
    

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
        # Perform the blocking sleep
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


def get_command_values(command, filtered_command, value_ref, ranges, params=None):
    """Extract the values for the command. If the command starts with the filtered command, then extract the values
    to the right of the command. Return True if the values are valid and filtered, otherwise return False. 
    The actual values are returned via the value_ref parameter. The cardinality of the ranges array dictates how many 
    values are expected. If the ranges contain floats, the returned values are converted to floats; otherwise, they 
    are converted to ints. Range checking is performed on all values according to the ranges provided."""
    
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

def main():
    global running

    serial_thread = threading.Thread(target=read_serial)
    serial_thread.start()

    print("Starting serial monitor. Type two-digit hex values and then hit Enter to send (e.g., '1A').")
    print("Press Ctrl+C to exit.")

    try:
        #user_input()  # Runs in main thread to handle input
        user_input2()
    except KeyboardInterrupt:
        print("\nExiting...")
        running = False
        serial_thread.join(timeout=5)
        ser.close()
        sys.exit()

main()