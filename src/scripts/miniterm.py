import sys

from shell_cli import ShellCli


def miniterm():
    # Configure serial port
    if len(sys.argv) != 2:
        print("Usage: python miniterm.py <serial_port>")
        sys.exit(1)

    serial_port = sys.argv[1]
    shell_cli = ShellCli(serial_port)
    shell_cli.run()


miniterm()
