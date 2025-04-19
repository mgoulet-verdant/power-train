import queue
from itertools import cycle

import matplotlib.pyplot as plt
from command import Command
from trace_item import TraceItem


class Plotter:
    def __init__(self, trace_command: Command):
        self.data_queue = queue.Queue()
        self.plotting = False
        self.trace_command = trace_command

    @property
    def active_trace_items(self) -> list[TraceItem]:
        return [
            TraceItem("T-Pos", 0, False, 12),
            TraceItem("T-Speed", 1, True, 14),
            TraceItem("Position", 2, False, 12),
            TraceItem("Command", 3, True),
            TraceItem("Error", 4, True),
            TraceItem("Integrator", 5, True),
            TraceItem("EncoderAbsAngle", 6, True, 10),
            TraceItem("EncoderTOn", 8, False),
            TraceItem("EncoderPeriod", 9, False),
            TraceItem("EncoderPosition", 10, True, 12)
        ]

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

        trace, timestamps, trace_items = self.flush_trace()

        enabled_trace_names = ", ".join(item.name for item in trace_items if item.is_enabled(trace))
        print(f"Trace Flags - {enabled_trace_names}")

        # Define a fixed list of colors for consistency
        color_list = ["#1f77b4", "#ff7f0e", "#2ca02c", "#d62728", "#9467bd", "#8c564b"]
        color_cycle = cycle(color_list)  # Cycle through the colors

        # Plot the data after exiting the loop
        _, ax1 = plt.subplots(figsize=(12, 8))
        ax2 = ax1.twinx()

        ax1.set_xlabel("Time (sec)")
        ax1.set_ylabel("Values")
        ax2.set_ylabel("Values")

        for item in trace_items:
            if item.is_enabled(trace):
                if item.is_secondary_axis:
                    ax2.plot(timestamps, item.data, label=item.name, color=next(color_cycle))
                else:
                    ax1.plot(timestamps, item.data, label=item.name, color=next(color_cycle))

        ax1.legend(loc="upper left")
        ax2.legend(loc="upper right")

        plt.title("Power Train Data Plot")
        plt.show(block=False)  # Non-blocking show
        print("Plotting complete.")

    def flush_trace(self) -> tuple[int, list[float], list[TraceItem]]:
        """Flush the trace data from within the data_queue into the respective given trace items"""
        # Extract the active trace flags from the global trace variable
        trace = self.trace_command.value
        trace_items = self.active_trace_items

        timestamps = []
        while not self.data_queue.empty():
            try:
                tick, values = self.data_queue.get_nowait()
                timestamps.append(float(tick) / 1024.0)

                value_position = 0
                for item in trace_items:
                    if item.is_enabled(trace) and len(values) > value_position:
                        item.append(values[value_position])
                        value_position += 1

            except queue.Empty:
                break
        return trace, timestamps, trace_items
