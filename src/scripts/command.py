from abc import ABC, abstractmethod
from enum import Enum
from typing import Union


class CommandParameter:
    def __init__(self, param_name: str, range: tuple, defaultValue: Union[int, float]):
        if not (isinstance(range, tuple) and len(range) == 2 and all(isinstance(x, (int, float)) for x in range)):
            raise ValueError("Range must be a tuple of two integers or floats.")
        if not isinstance(defaultValue, (int, float)):
            raise ValueError("Default value must be an integer or float.")
        if defaultValue < range[0] or defaultValue > range[1]:
            raise ValueError(f"Default value {defaultValue} is out of range {range}.")
        # if not isinstance(defaultValue, type(range[0])):
        #     raise ValueError("Default value must be of the same type as any of the range values.")
        self.param_name = param_name
        self.range = range
        self.defaultValue = defaultValue
        self.value = type(defaultValue)(defaultValue)

    def param_usage(self):
        return f"<{self.param_name} [{self.range[0]}, {self.range[1]}]>"

    def reset(self):
        self.value = self.defaultValue


class Command:
    def __init__(self, name: str, description: str, params: list[CommandParameter], action=None):
        self.name = name
        self.params = params
        self.description = description
        self.action = action

    @property
    def usage(self):
        usage_params = " ".join(param.param_usage() for param in self.params)
        usage = f"{self.name} {usage_params}"
        return usage

    @property
    def help(self):
        return f"{self.name}: {self.description}\n  {self.usage}\n"

    @property
    def values(self):
        return [param.value for param in self.params]

    @property
    def value(self):
        return self.values[0]

    def get_value(self, param_name: str):
        return next((param.value for param in self.params if param.param_name == param_name),
                    ValueError(f"Parameter '{param_name}' not found in command '{self.name}'."))

    def extract_from_command(self, command: str):
        cmd_parts = command.split()

        if len(cmd_parts) == 0 or not cmd_parts[0].startswith(self.name):
            return False

        if len(cmd_parts) != len(self.params) + 1:
            raise ValueError(f"Invalid {self.name} command. Usage: {self.usage}")

        for i, part in enumerate(cmd_parts[1:]):
            param = self.params[i]
            value_type = type(param.range[0]) if param.range is not None else str
            if value_type in (int, float):
                try:
                    if part.startswith("0x"):
                        value = value_type(int(part, 16))
                    else:
                        value = value_type(part)
                except ValueError:
                    raise ValueError(f"Invalid type for parameter '{param.param_name}'. Expected {type(param.defaultValue).__name__}.")
            else:
                value = part

            if value_type in (int, float) and isinstance(param.range, tuple) and len(param.range) == 2:
                if value < param.range[0] or value > param.range[1]:
                    raise ValueError(
                        f"Value {value} out of range {param.range} for parameter '{param.param_name}'; must be in the range {param.range}.")
            elif isinstance(param.range, (list, tuple)) and len(param.range) > 2:
                if value not in param.range:
                    raise ValueError(f"Value {value} is not a valid option for parameter '{param.param_name}'; must be one of {param.range}.")
            elif param.range is None:
                pass  # No range checking needed
            else:
                raise ValueError(f"Invalid range definition for parameter '{param.param_name}': {param.range}.")

            param.value = value

        return True

    def invoke(self):
        if self.action is None:
            raise NotImplementedError(f"Command '{self.name}' does not have an action defined.")
        return self.action(self.values)
