from typing import List
from logging import getLogger
import sys
import atexit
from typing import Callable, Optional
sys.path.append("build/")
from enum import IntEnum

import pytuilib as tui

logger = getLogger(__name__)
levels = {
    10: "DEBUG",
    20: "INFO",
    30: "WARNING",
    40: "ERROR",
    50: "CRITICAL",
}
with open("logs/test-log", "w") as f:
    f.write("");
def log(level, msg):
    with open("logs/test-log", "a") as f:
        f.write(f"[{levels[level]}]{msg}\n")

tui.set_logger(log)
def cleanup_logging():
    tui.set_logger(None)

atexit.register(cleanup_logging)

class style(IntEnum):
    NONE =          0
    BOLD =          1 << 0
    DIM =           1 << 1
    ITALIC =        1 << 2
    UNDERLINE =     1 << 3
    BLINKING =      1 << 4
    INVERSE =       1 << 5
    HIDDEN =        1 << 6
    STRIKETHROUGH = 1 << 7

class Key(IntEnum):
	NONE = 0
	MOUSE_LEFT = 1
	MOUSE_RIGHT = 2
	MOUSE_MIDDLE = 3
	MOUSE_1 = 4
	MOUSE_2 = 5
	MOUSE_WHEEL_DOWN = 6
	MOUSE_WHEEL_UP = 7
	MOUSE_WHEEL_LEFT = 8
	MOUSE_WHEEL_RIGHT = 9
	MOUSE_CURSOR_MOVE = 10
	UP = 11
	DOWN = 12
	RIGHT = 13
	LEFT = 14
	HOME = 15
	END = 16
	INSERT = 17
	DELETE = 18
	PAGE_UP = 19
	PAGE_DOWN = 20
	F1 = 21
	F2 = 22
	F3 = 23
	F4 = 24
	F5 = 25
	F6 = 26
	F7 = 27
	F8 = 28
	F9 = 29
	F10 = 30
	F11 = 31
	SPACE = 32
	K_0X21 = 33
	K_0X22 = 34
	K_0X23 = 35
	K_0X24 = 36
	K_0X25 = 37
	K_0X26 = 38
	K_0X27 = 39
	K_0X28 = 40
	K_0X29 = 41
	K_0X2A = 42
	K_0X2B = 43
	K_0X2C = 44
	K_0X2D = 45
	K_0X2E = 46
	K_0X2F = 47
	K_0 = 48
	K_1 = 49
	K_2 = 50
	K_3 = 51
	K_4 = 52
	K_5 = 53
	K_6 = 54
	K_7 = 55
	K_8 = 56
	K_9 = 57
	K_0X3A = 58
	K_0X3B = 59
	K_0X3C = 60
	K_0X3D = 61
	K_0X3E = 62
	K_0X3F = 63
	K_0X40 = 64
	F12 = 65
	BACKSPACE = 66
	TAB = 67
	ENTER = 68
	ESCAPE = 69
	CAPS_LOCK = 70
	SCROLL_LOCK = 71
	NUM_LOCK = 72
	PRINT_SCREEN = 73
	PAUSE = 74
	MENU = 75
	F13 = 76
	F14 = 77
	F15 = 78
	F16 = 79
	F17 = 80
	F18 = 81
	F19 = 82
	F20 = 83
	F21 = 84
	F22 = 85
	F23 = 86
	F24 = 87
	F25 = 88
	F26 = 89
	F27 = 90
	K_0X5B = 91
	K_0X5C = 92
	K_0X5D = 93
	K_0X5E = 94
	K_0X5F = 95
	K_0X60 = 96
	K_A = 97
	K_B = 98
	K_C = 99
	K_D = 100
	K_E = 101
	K_F = 102
	K_G = 103
	K_H = 104
	K_I = 105
	K_J = 106
	K_K = 107
	K_L = 108
	K_M = 109
	K_N = 110
	K_O = 111
	K_P = 112
	K_Q = 113
	K_R = 114
	K_S = 115
	K_T = 116
	K_U = 117
	K_V = 118
	K_W = 119
	K_X = 120
	K_Y = 121
	K_Z = 122
	K_0X7B = 123
	K_0X7C = 124
	K_0X7D = 125
	K_0X7E = 126
	F28 = 127
	F29 = 128
	F30 = 129
	F31 = 130
	F32 = 131
	F33 = 132
	F34 = 133
	F35 = 134
	KP_0 = 135
	KP_1 = 136
	KP_2 = 137
	KP_3 = 138
	KP_4 = 139
	KP_5 = 140
	KP_6 = 141
	KP_7 = 142
	KP_8 = 143
	KP_9 = 144
	KP_DECIMAL = 145
	KP_DIVIDE = 146
	KP_MULTIPLY = 147
	KP_SUBTRACT = 148
	KP_ADD = 149
	KP_ENTER = 150
	KP_EQUAL = 151
	KP_SEPARATOR = 152
	KP_LEFT = 153
	KP_RIGHT = 154
	KP_UP = 155
	KP_DOWN = 156
	KP_PAGE_UP = 157
	KP_PAGE_DOWN = 158
	KP_HOME = 159
	KP_END = 160
	KP_INSERT = 161
	KP_DELETE = 162
	KP_BEGIN = 163
	MEDIA_PLAY = 164
	MEDIA_PAUSE = 165
	MEDIA_PLAY_PAUSE = 166
	MEDIA_REVERSE = 167
	MEDIA_STOP = 168
	MEDIA_FAST_FORWARD = 169
	MEDIA_REWIND = 170
	MEDIA_TRACK_NEXT = 171
	MEDIA_TRACK_PREVIOUS = 172
	MEDIA_RECORD = 173
	LOWER_VOLUME = 174
	RAISE_VOLUME = 175
	MUTE_VOLUME = 176
	LEFT_SHIFT = 177
	LEFT_CONTROL = 178
	LEFT_ALT = 179
	LEFT_SUPER = 180
	LEFT_HYPER = 181
	LEFT_META = 182
	RIGHT_SHIFT = 183
	RIGHT_CONTROL = 184
	RIGHT_ALT = 185
	RIGHT_SUPER = 186
	RIGHT_HYPER = 187
	RIGHT_META = 188
	ISO_LEVEL3_SHIFT = 189
	ISO_LEVEL5_SHIFT = 190

class modifers(int):
    none =      0
    shift =     0b1
    alt =       0b10
    ctrl =      0b100
    super =     0b1000
    hyper =     0b10000
    meta =      0b100000
    caps_lock = 0b1000000
    num_lock =  0b10000000

class Kind(IntEnum):
    Key = 0;
    Text = 1;
    Paste = 2;
    Resize = 3;

class Cell:
    def __init__(self, character: tui.Cell) -> None:
        self._char = character

    def set_bg(self, r: int, g: int, b: int, a: int = 255):
        return self._char.set_bg(r, g, b, a)

    def set_fg(self, r: int, g: int, b: int, a: int = 255):
        return self._char.set_fg(r, g, b, a)

    def set_ch(self, ch: str):
        return self._char.set_ch(ch)

    def set_style(self, style: style):
        return self._char.set_style(style)


class Surface:
    def __init__(self, surface: tui.Surface) -> None:
        self._surf = surface

    def fill_bg(self, r: int, g: int, b: int, a: int = 255):
        return self._surf.fill_bg(r, g, b, a)

    def fill_fg(self, r: int, g: int, b: int, a: int = 255):
        return self._surf.fill_fg(r, g, b, a)

    def fill_ch(self, ch: str):
        for i in range(self.size()[0] * self.size()[1]):
            self.__getitem__(i).set_ch(ch)

    def fill_style(self, style):
        self._surf.fill_style(style)
        
    def set_z(self, z: int):
        return self._surf.set_z(z)

    def get_z(self) -> int:
        return self._surf.get_z()

    def set_offset(self, x: int, y: int):
        return self._surf.set_offset(x, y)

    def extend_size(self, direction: str, amount: int):
        return self._surf.extend_size(direction, amount)

    def offset(self) -> List[int]:
        return self._surf.offset()

    def size(self) -> List[int]:
        return self._surf.size()

    def blit(self, surf):
        return self._surf.blit(surf.surf)

    def draw_rect(self, top_left: list, bottom_right: list, string: str, fg: list = [-1, -1, -1], bg: list = [-1, -1, -1], s: int = -1) -> None:
        return self._surf.draw_rect(top_left, bottom_right, string, fg, bg, s)

    def register_func(self, func: Callable):
        return self._surf.register_func(func)

    # def register_keys(self, keys: list[str]):
    #     return self._surf.register_keys(keys)
    #
    # def get_event(self, event: str):
    #     return self._surf.get_event(event)

    def __getitem__(self, index: int):
        return Cell(self._surf[index])

class Tui:
    def __init__(self) -> None:
        self._tui = tui.Tui()

    def append(self, size: list[int], offset: list[int], ch: str, z: int):
        return Surface(self._tui.append(size, offset, ch, z))

    def cleanup(self):
        self._tui.cleanup()

    def get_screen_size(self): 
        return self._tui.getScreenSize()

    def renderTick(self):
        return self._tui.renderTick()

    def inputTick(self, timeout_ms: int):
        return self._tui.inputTick(timeout_ms)

def register_func_wrapper(func: Callable):
    def wrapper(*args, **kwargs):
        new_args = list(args)
        for i, arg in enumerate(new_args):
            if isinstance(arg, tui.Event):
                new_args[i] = Event(arg)
        new_kwargs = {}
        for key, value in kwargs.items():
            if isinstance(value, tui.Event):
                new_kwargs[key] = Event(value)
            else:
                new_kwargs[key] = value
        return func(*new_args, **new_kwargs)

    return wrapper

class _PyEvent:
    def __init__(self) -> None:
        self.kind: int = Kind.Text
        self.text: str = ""
        self.key: int = Key.NONE
        self.modifer: int = modifers.none

class Event:
    def __init__(self, event: Optional[tui.Event] = None) -> None:
        self._event = event if event else _PyEvent()
        self.kind = Kind(self._event.kind)
        self.text = self._event.text
        try:
            self.key = Key(self._event.key)
        except ValueError:
            self.key = Key.NONE
        self.modifer = self._event.modifer
    def __eq__(self, value: object, /) -> bool:
        if isinstance(value, Event):
            return self.kind == value.kind and self.text == value.text and self.key == value.key and self.modifer == value.modifer
        return NotImplemented
