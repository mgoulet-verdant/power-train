import re
import sys
import threading

import crc8
import serial
from command_processor import CommandProcessor
from plotter import Plotter

# trace 3; plot 1; enable 1; ramp 10 1; sleep 11000; ramp 0 1; sleep 11000; enable 0; plot 0
# trace 3; plot 1; enable 1; sleep 100; ramp 10 1; sleep 1000; ramp 10 3; sleep 1000; ramp 10 1; sleep 10000; ramp 0 10; sleep 2000; enable 0; plot 0


class ShellCli:
    def __init__(self, serial_port):
        self.running = True
        self.print_trace = False
        self.command_processor = CommandProcessor()
        self.plotter = Plotter(self.command_processor.get_command("trace"))
        self.command_processor.sleep_handler = self.handle_sleep
        self.command_processor.plot_handler = self.handle_plot
        self.command_processor.print_trace_handler = self.handle_print_trace
        self.command_processor.quit_handler = self.handle_quit
        self.PROMPT = "$ "

        self.ser = serial.Serial(serial_port, 115200, timeout=0.1)
        self.serial_thread = threading.Thread(target=self.read_serial)
        self.serial_thread.start()

    def run(self):
        print("Starting PowerTrain shell CLI. Type '?' for help. Press Ctrl+C to exit.")
        try:
            self.command_interpreter()
        except KeyboardInterrupt:
            print("\nInterrupted!")
            self.handle_quit()

    def handle_sleep(self, ms: int):
        # Sleep acts as a command flush
        self.send_commands()
        print(f"Sleeping for {ms} ms...")
        threading.Event().wait(ms / 1000.0)
        print(f"Done sleeping for {ms} ms")

    def handle_plot(self, start_stop: int):
        if start_stop == 0:
            self.plotter.stop_plot()
        elif start_stop == 1:
            self.plotter.start_plot()

    def handle_print_trace(self):
        self.print_trace = not self.print_trace
        if self.print_trace:
            print("Print trace enabled")
        else:
            print("Print trace disabled")

    def handle_quit(self):
        print("Quitting...")
        self.running = False
        self.serial_thread.join(timeout=5)
        self.ser.close()
        sys.exit()

    def hex_to_bytes(hex_string):
        """Convert a hex string to bytes (e.g., '1A' -> b'\x1A')."""
        try:
            return bytes.fromhex(hex_string)
        except ValueError:
            print("Invalid hex input. Enter two-digit hex values (e.g., 1A, 0F).")
            return None

    def read_serial(self):
        """Continuously read and print incoming serial data."""
        buffer = ""
        while self.running:
            data = self.ser.read(50).decode('utf-8', errors='ignore')
            if data:
                buffer += data  # Append new data to the buffer
                lines = buffer.splitlines(keepends=True)
                for line in lines:
                    if line.endswith('\n'):
                        buffer = buffer[len(line):]
                        line = line.strip()
                        # print(" -> raw line: ", line)
                        tick, values = self.filter_line(line)
                        if (tick is not None) and (values is not None):
                            if (self.plotter.plotting):
                                # print("raw plot line: ", line)
                                if self.print_trace:
                                    print(f"Plotting: {tick}: {values}")
                                self.plotter.add_data(tick, values)
                            else:
                                if self.print_trace:
                                    print(f"Not plotting: {tick}: {values}")
                        else:
                            print(line)
                    else:
                        buffer = line
                # print(data.decode('utf-8'), end='')  # Print as string with no newline

    def filter_line(self, line):
        """Convert serial lines into plot data."""
        # line = "123, 456, 789"
        pattern = re.compile(r"(?P<tick>[\da-fA-F]+)(?P<values>(\s*,\s*-?[\da-fA-F]+)+)")
        match = pattern.match(line)
        if match is not None:
            tick = int(match.group("tick"))
            values = [int(v.strip(), 10) for v in match.group("values").split(",") if v.strip()]
            return tick, values
        return None, None

    def command_interpreter(self):
        while self.running:
            raw_input = input(self.PROMPT).strip()
            individual_commands = raw_input.split(";")
            try:
                for individual_command in individual_commands:
                    for cmd in self.command_processor.all_commands:
                        if cmd.extract_from_command(individual_command):
                            cmd.invoke()
                            break

                self.send_commands()
            except ValueError as e:
                print(f"Error processing command(s): {raw_input}: {e}")
                self.command_processor.help()

    def send_commands(self):
        bytes = self.command_processor.get_control_command_bytes()
        self.send_payload_bytes(bytes) if bytes else None

        bytes = self.command_processor.get_ramp_command_bytes()
        self.send_payload_bytes(bytes) if bytes else None

        bytes = self.command_processor.get_openloop_command_bytes()
        self.send_payload_bytes(bytes) if bytes else None

    def send_payload_bytes(self, bytes):
        bytes = b'\xEB' + bytes
        hash = crc8.crc8()
        hash.update(bytes)
        crc_value = hash.digest()
        bytes += crc_value
        print(f"Packet bytes (big endian) = {bytes[::-1].hex().upper()}")
        self.ser.write(bytes)
