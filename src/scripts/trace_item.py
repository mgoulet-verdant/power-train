class TraceItem:
    def __init__(self, name: str, bit: int, secondary_axis: bool, q: int = None):
        self.__name = name
        self.__bit_value = 1 << bit
        self.__q = q
        self.__secondary_axis = secondary_axis
        self.__data = []

    @property
    def name(self) -> str:
        return self.__name

    @property
    def bit_value(self) -> int:
        return self.__bit_value

    @property
    def q(self) -> int:
        return self.__q

    @property
    def is_secondary_axis(self) -> bool:
        return self.__secondary_axis

    @property
    def data(self) -> list[float]:
        return self.__data

    def is_enabled(self, trace: int) -> bool:
        return (trace & self.bit_value) != 0

    def append(self, value: int):
        if (self.q is not None):
            self.data.append(float(value) / float(1 << self.q))
        else:
            self.data.append(value)
