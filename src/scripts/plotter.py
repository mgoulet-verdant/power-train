import queue
from itertools import cycle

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
        trajectory_position_values = []
        trajectory_speed_values = []
        position_values = []
        command_values = []
        error_values = []
        integrator_values = []

        # Extract trace flags from the global trace variable
        trace = self.trace_command.value
        trajectory_position_enabled = (trace & 0x01) != 0
        trajectory_speed_enabled = (trace & 0x02) != 0
        position_enabled = (trace & 0x04) != 0
        command_enabled = (trace & 0x08) != 0
        error_enabled = (trace & 0x10) != 0
        integrator_enabled = (trace & 0x20) != 0

        while not self.data_queue.empty():
            try:
                tick, values = self.data_queue.get_nowait()
                timestamps.append(float(tick) / 1024.0)
                valuePosition = 0
                if trajectory_position_enabled and len(values) > valuePosition:
                    trajectory_position_values.append(float(values[valuePosition]) / float(1 << 12))
                    valuePosition += 1
                if trajectory_speed_enabled and len(values) > valuePosition:
                    trajectory_speed_values.append(float(values[valuePosition]) / float(1 << 14))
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
            f"Trace Flags - Trajectory: {trajectory_position_enabled}, Position: {position_enabled}, Command: {command_enabled}, Error: {error_enabled}, Integrator: {integrator_enabled}")

        # Define a fixed list of colors for consistency
        color_list = ["#1f77b4", "#ff7f0e", "#2ca02c", "#d62728", "#9467bd", "#8c564b"]
        color_cycle = cycle(color_list)  # Cycle through the colors

        # Plot the data after exiting the loop
        # plt.figure()
        fig1, ax1 = plt.subplots(figsize=(12, 8))
        ax2 = ax1.twinx()

        ax1.set_xlabel("Time (sec)")
        ax1.set_ylabel("Values")
        # ax1.tick_params(axis='y', labelcolor="blue")

        ax2.set_ylabel("Values")
        # ax2.tick_params(axis='y', labelcolor="blue")

        if trajectory_position_enabled:
            ax1.plot(timestamps, trajectory_position_values, label="T-Pos", color=next(color_cycle))

        if trajectory_speed_enabled:
            ax2.plot(timestamps, trajectory_speed_values, label="T-Speed", color=next(color_cycle))

        # if position_enabled:
        #     plt.plot(timestamps, position_values, label="Position")
        # if command_enabled:
        #     plt.plot(timestamps, command_values, label="Command")
        # if error_enabled:
        #     plt.plot(timestamps, error_values, label="Error")
        # if integrator_enabled:
        #     plt.plot(timestamps, integrator_values, label="Integrator")
        # plt.plot(timestamps, v1_values, label="v1")
        # plt.plot(timestamps, v2_values, label="v2")
        # plt.plot(timestamps, v3_values, label="v3")

        ax1.legend(loc="upper left")
        ax2.legend(loc="upper right")

        plt.title("Power Train Data Plot")
        plt.show()
        print("Plotting complete.")
