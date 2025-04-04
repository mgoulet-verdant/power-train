import queue

import matplotlib.pyplot as plt
from command import Command


class Plotter:
    def __init__(self, trace_command: Command):
        self.data_queue = queue.Queue()
        self.plotting = False
        self.trace_command = trace_command

    def add_data(self, tick, values):
        self.data_queue.put((tick, values))

    def start_plot(self):
        print("Starting plot...")
        while not self.data_queue.empty():
            try:
                self.data_queue.get_nowait()  # Remove an item without blocking
            except queue.Empty:
                break
        self.plotting = True

    def stop_plot(self):
        print("Stopping plot...")
        self.plotting = False
        timestamps = []
        trajectory_values = []
        position_values = []
        command_values = []
        error_values = []
        integrator_values = []

        # Extract trace flags from the global trace variable
        trace = self.trace_command.value
        trajectory_enabled = (trace & 0x01) != 0
        position_enabled = (trace & 0x02) != 0
        command_enabled = (trace & 0x04) != 0
        error_enabled = (trace & 0x08) != 0
        integrator_enabled = (trace & 0x10) != 0

        while not self.data_queue.empty():
            try:
                tick, values = self.data_queue.get_nowait()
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

        print(
            f"Trace Flags - Trajectory: {trajectory_enabled}, Position: {position_enabled}, Command: {command_enabled}, Error: {error_enabled}, Integrator: {integrator_enabled}")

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
        # plt.plot(timestamps, v1_values, label="v1")
        # plt.plot(timestamps, v2_values, label="v2")
        # plt.plot(timestamps, v3_values, label="v3")
        plt.xlabel("Time (ms)")
        plt.ylabel("Values")
        plt.legend()
        plt.title("Serial Data Plot")
        plt.show()
        print("Plotting complete.")
