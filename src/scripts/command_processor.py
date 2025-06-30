from command import Command, CommandParameter


class CommandProcessor:
    def __init__(self):
        self.all_commands = [
            Command(
                "enable",
                "Enables or disables the train",
                [CommandParameter("activate", (0, 1), 0)],
                action=self.indicate_control_command,
            ),
            Command(
                "bell",
                "Activates or deactivates the bell",
                [CommandParameter("activate", (0, 1), 0)],
                action=self.indicate_control_command,
            ),
            Command(
                "headlight",
                "Activates or deactivates the headlight",
                [CommandParameter("activate", (0, 1), 0)],
                action=self.indicate_control_command,
            ),
            Command(
                "front",
                "Triggers or resets the front coupler",
                [CommandParameter("trigger", (0, 1), 0)],
                action=self.indicate_control_command,
            ),
            Command(
                "rear",
                "Triggers or resets the rear coupler",
                [CommandParameter("trigger", (0, 1), 0)],
                action=self.indicate_control_command,
            ),
            Command(
                "trace",
                "Enables tracing of any of 16 values",
                [CommandParameter("trace", (0, 65536), 0)],
                action=self.indicate_control_command,
            ),
            Command(
                "openloop",
                "Enables or disables open-loop control of the train",
                [
                    CommandParameter("enable", (0, 1), 0),
                    CommandParameter("motor_command", (-255, 255), 0),
                    CommandParameter("direction", (0, 1), 0),
                ],
                action=self.indicate_openloop_command,
            ),
            Command(
                "ramp",
                "Commands the train speed and acceleration from the current speed and position",
                [
                    CommandParameter("speed", (-128.0, 128.0), 0),
                    CommandParameter("accel", (-512.0, 512.0), 0),
                ],
                action=self.indicate_ramp_command,
            ),
            Command(
                "sleep",
                "Flushes all commands sent up until now and executes a blocking delay",
                [CommandParameter("ms", (0, 1000000), 0)],
                action=self.handle_sleep,
            ),
            Command(
                "plot",
                "Starts a plot data acquisition stream",
                [CommandParameter("start_stop", (0, 1), 0)],
                action=self.handle_plot,
            ),
            Command("?", "Prints this help", [], action=self.handle_help),
            Command("q", "Exits the miniterm", [], action=self.handle_quit),
            Command(
                "~",
                "Toggles verbose print-tracing of the plot data being acquired or not",
                [],
                action=self.handle_print_trace,
            ),
        ]
        self.is_control_command = False
        self.is_ramp_command = False
        self.is_openloop_command = False
        self.print_trace = False

        self.sleep_handler = None
        self.plot_handler = None
        self.quit_handler = None
        self.print_trace_handler = None

    def get_command(self, command_name):
        for command in self.all_commands:
            if command.name == command_name:
                return command
        raise ValueError(f"Command '{command_name}' not found.")

    def get_control_command_bytes(self):
        if not self.is_control_command:
            return None
        self.is_control_command = False

        ctrl_command_value = 0
        ctrl_command_value |= (0 & 3) << 0  # 2-bit '0' indicates CtrlCommand_t
        ctrl_command_value |= (self.get_command("enable").value & 1) << 2
        ctrl_command_value |= (self.get_command("bell").value & 1) << 3
        ctrl_command_value |= (self.get_command("headlight").value & 1) << 4
        ctrl_command_value |= (self.get_command("front").value & 1) << 5
        ctrl_command_value |= (self.get_command("rear").value & 1) << 6

        ctrl_command_value |= (self.get_command("trace").value & 0xFFFF) << 16

        return ctrl_command_value.to_bytes(4, byteorder="little")

    def get_ramp_command_bytes(self):
        if not self.is_ramp_command:
            return None

        self.is_ramp_command = False

        ramp_command = self.get_command("ramp")
        ramp_command_value = 0
        ramp_command_value |= (1 & 3) << 0  # 2-bit '1' indicates RampCommand_t
        accelbits = int(ramp_command.get_value("accel") * 16.0) & 0x3FFF
        ramp_command_value |= accelbits << 2
        speedbits = int(ramp_command.get_value("speed") * 16.0) & 0xFFFF
        ramp_command_value |= speedbits << 16
        return ramp_command_value.to_bytes(4, byteorder="little")

    def get_openloop_command_bytes(self):
        if not self.is_openloop_command:
            return None
        self.is_openloop_command = False

        openloop_command = self.get_command("openloop")

        openloop_command_value = 0
        openloop_command_value |= (2 & 3) << 0  # 2-bit '1' indicates RampCommand_t
        open_loop_enabled = openloop_command.get_value("enable")
        open_loop_direction = openloop_command.get_value("direction")
        open_loop_command = openloop_command.get_value("motor_command")
        openloop_command_value |= (open_loop_enabled & 1) << 2
        openloop_command_value |= (open_loop_direction & 1) << 3
        openloop_command_value |= (open_loop_command & 0xFF) << 8

        return openloop_command_value.to_bytes(4, byteorder="little")

    def handle_help(self, _):
        self.help()

    def help(self):
        print("Available commands:")
        for command in self.all_commands:
            print(f"  {command.usage} - {command.description}")

    def indicate_control_command(self, _):
        self.is_control_command = True

    def indicate_ramp_command(self, _):
        self.is_ramp_command = True

    def indicate_openloop_command(self, _):
        self.is_openloop_command = True

    def handle_sleep(self, params):
        if self.sleep_handler is not None:
            ms = params[0]
            self.sleep_handler(ms)

    def handle_plot(self, params):
        if self.plot_handler is not None:
            self.plot_handler(params[0])

    def handle_print_trace(self, _):
        if self.print_trace_handler is not None:
            self.print_trace_handler()

    def handle_quit(self, _):
        if self.quit_handler is not None:
            self.quit_handler()
