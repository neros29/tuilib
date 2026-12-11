import pathlib

MAIN_KEYS = "data/keys.def"
UNIQUE_KEYS = "data/unique_keys.def"
TYPE_ENUM = "data/key_types.def"

pathlib.Path(MAIN_KEYS).parent.mkdir(exist_ok=True)
pathlib.Path(UNIQUE_KEYS).parent.mkdir(exist_ok=True)
pathlib.Path(TYPE_ENUM).parent.mkdir(exist_ok=True)

def clear():
    with open(MAIN_KEYS, "w") as f:
        f.write("// AUTO GENERATED FILE\n")
        f.write("// AUTHOR templates/generate_keys.py\n")

    with open(UNIQUE_KEYS, "w") as f:
        f.write("// AUTO GENERATED FILE\n")
        f.write("// AUTHOR templates/generate_keys.py\n")

    with open(TYPE_ENUM, "w") as f:
        f.write("// AUTO GENERATED FILE\n")
        f.write("// AUTHOR templates/generate_keys.py\n")

TYPES = {
        "NONE": 0,
        "ASCII": 1,
        "CSI": 2,
        "SS3": 3,
        "CTRL": 4,
        }

def creat_types():
    with open(TYPE_ENUM, "a") as f:
        for k, v in TYPES.items():
            f.write(f"TYPE({k}, {v})\n")

def to_str(s):
    return f"\"{s}\""

def write_keys(keys: list[dict]):
    have_ids = []
    used_ids = []
    need_ids = []
    for ch in keys:
        if ch.get("id") is not None:
            used_ids.append(ch.get("id"))
            have_ids.append(ch)
        else:
            need_ids.append(ch)
    for key in need_ids:
        done = False
        for i in have_ids:
            if i['name'] == key['name']:
                key['id'] = i['id']
                have_ids.append(key)
                done = True
                break
        if done:
            continue
        index = 0;
        while True:
            if index not in used_ids:
                key["id"] = index
                have_ids.append(key)
                used_ids.append(index);
                break
            index += 1;
    have_ids.sort(key=lambda x: int(x["id"]))
    for key in have_ids:
        creat_key(key)
    ks = {}
    for key in have_ids:
        if key['name'].upper() not in ks:
            ks[key['name'].upper()] = key['id']
    for k, v in ks.items():
        with open(UNIQUE_KEYS, "a") as f:
            f.write(f"U_KEY({k.upper()}, {int(v)}, \"{k.upper()}\")\n")

def creat_key(key: dict):
    with open(MAIN_KEYS, "a") as f:
        end_byte = ord(key.get('end_byte', "~"))
        f.write(f'KEY({key["name"].upper()}, {int(key["id"])}, {TYPES[key["type"].upper()]}, {int(key.get("parameter", "0"))}, {end_byte})\n')

clear()
creat_types()
keys = []

def add_csi(name: str, param: int, end_byte: str):
    keys.append({'name': name, 'type': 'CSI', 'parameter': param, 'end_byte': end_byte})

def add_ss3(name, end_byte):
    keys.append({'name': name, 'type': 'SS3', 'end_byte': end_byte})

def add_ss3_and_csi(name: str, param: int, end_byte: str):
    add_csi(name, param, end_byte)
    add_ss3(name, end_byte)

used_CO = []
def add_ctrl(name, CO_byte):
    if CO_byte not in used_CO:
        used_CO.append(CO_byte)
        keys.append({'name': name, 'type': 'CTRL', 'parameter': 4, 'end_byte': CO_byte})

def add_key(name, CO_byte):
    if CO_byte not in used_CO:
        used_CO.append(CO_byte)
        keys.append({'name': name, 'type': 'CTRL', 'end_byte': CO_byte})

def add_simple(name):
    keys.append({"name": name, 'type': 'NONE'})

import string
printable = string.printable.replace('\r', '').replace('\n', '').replace('\t', '').replace('\x0b', '').replace('\x0c', '').replace(' ', '')
keys.append({"name": 'SPACE', 'id': ord(' '), "type": 'ASCII'})
add_csi("SPACE", ord(' '), 'u')
for char in printable:
    char = char.lower()
    ascii_val = ord(char)
    if char.isalnum():
        name = f"K_{char.upper()}"
    else:
        name = f"K_0x{ascii_val:02X}"
    keys.append({"name": name, "id": ord(char), "type": 'ASCII'})
    add_csi(name, ord(char), 'u')

add_simple("MOUSE_LEFT")
add_simple("MOUSE_RIGHT")
add_simple("MOUSE_MIDDLE")
add_simple("MOUSE_1")
add_simple("MOUSE_2")
add_simple("MOUSE_WHEEL_DOWN")
add_simple("MOUSE_WHEEL_UP")
add_simple("MOUSE_WHEEL_LEFT")
add_simple("MOUSE_WHEEL_RIGHT")
add_simple("MOUSE_CURSOR_MOVE")

keys.append({"name": 'NONE', 'id': 0, 'type': 'NONE'})
add_ss3_and_csi('UP', 1, 'A')
add_ss3_and_csi('DOWN', 1, 'B')
add_ss3_and_csi('RIGHT', 1, 'C')
add_ss3_and_csi('LEFT', 1, 'D')

# | Home | `CSI H`, `SS3 H` (xterm and most modern terminals); `CSI 1 ~` (Linux console, screen, tmux); `CSI 7 ~` (rxvt) |
add_ss3_and_csi('HOME', 1, 'H')
add_csi('HOME', 1,'~')
add_csi('HOME', 7,'~')

# | End | `CSI F`, `SS3 F` (xterm and most modern); `CSI 4 ~` (Linux console, screen, tmux); `CSI 8 ~` (rxvt) |
add_ss3_and_csi('END', 1, 'F')
add_csi('END', 4,'~')
add_csi('END', 8,'~')

# | Insert | `CSI 2 ~` |
add_csi('INSERT', 2, '~')
# | Delete | `CSI 3 ~` |
add_csi('DELETE', 3, '~')
# | PageUp | `CSI 5 ~` |
add_csi('PAGE_UP', 5, '~')
# | PageDown | `CSI 6 ~` |
add_csi('PAGE_DOWN', 6, '~')

# | F1-F4 | `SS3 P` `SS3 Q` `SS3 R` `SS3 S` | `CSI 11 ~` ... `CSI 14 ~` | `CSI [ A` ... `CSI [ D` |
for i in range(1, 5):
    add_ss3(f'F{i}', chr(ord('P') + (i - 1)))
    add_csi(f'F{i}', 11 + (i - 1), '~')
    # add_csi(f'F{i}', 1, chr(ord('A') + (i - 1))) 
# | F5 | `CSI 15 ~` | `CSI 15 ~` | `CSI [ E` |
add_csi('F5', 15, '~')
add_csi('F5', 1, 'E')
# | F6-F10 | `CSI 17 ~` `18` `19` `20` `21` | same | `CSI 17 ~` ... `CSI 21 ~` |
for i in range(6, 11):
    add_csi(f'F{i}', (17 - 6) + i, '~')
# | F11, F12 | `CSI 23 ~`, `CSI 24 ~` | same | same |
for i in range(11, 13):
    add_csi(f'F{i}', (23 - 11) + i, '~')
# | F13-F20 | `CSI 25 ~` `26` `28` `29` `31` `32` `33` `34` (VT220 style) | same | same |

add_key('BACKSPACE', chr(0x7f))
add_key('BACKSPACE', chr(0x08))
add_key('TAB', chr(0x09))
add_key('ENTER', chr(0x0D))

add_ctrl("SPACE", chr(0x0))
for ch in "abcdefghijklmnopqrstuvwxyz":
    add_ctrl(f'K_{ch.upper()}', chr(ord(ch) & 0x1F))
for num, ch in enumerate("4567"):
    add_ctrl(f'K_{ch.upper()}', chr(num + 0x1C))

# Kitty support
	
add_csi("ESCAPE", 27, 'u')
add_csi("ENTER", 13, 'u')
add_csi("TAB", 9, 'u')
add_csi("BACKSPACE", 127, 'u')
add_csi("INSERT", 2, '~')
add_csi("DELETE", 3, '~')
add_csi("LEFT", 1, 'D')
add_csi("RIGHT", 1, 'C')
add_csi("UP", 1, 'A')
add_csi("DOWN", 1, 'B')
add_csi("PAGE_UP", 5, '~')
add_csi("PAGE_DOWN", 6, '~')
add_csi("HOME", 1, 'H')
add_csi("HOME", 7, '~')   
add_csi("END", 1, 'F')
add_csi("END", 8, '~')   
add_csi("CAPS_LOCK", 57358, 'u')
add_csi("SCROLL_LOCK", 57359, 'u')
add_csi("NUM_LOCK", 57360, 'u')
add_csi("PRINT_SCREEN", 57361, 'u')
add_csi("PAUSE", 57362, 'u')
add_csi("MENU", 57363, 'u')
add_csi("F1", 1, 'P')
add_csi("F1", 11, '~')   
add_csi("F2", 1, 'Q')
add_csi("F2", 12, '~')   
add_csi("F3", 13, '~')
add_csi("F4", 1, 'S')
add_csi("F4", 14, '~')   
add_csi("F5", 15, '~')
add_csi("F6", 17, '~')
add_csi("F7", 18, '~')
add_csi("F8", 19, '~')
add_csi("F9", 20, '~')
add_csi("F10", 21, '~')
add_csi("F11", 23, '~')
add_csi("F12", 24, '~')
add_csi("F13", 57376, 'u')
add_csi("F14", 57377, 'u')
add_csi("F15", 57378, 'u')
add_csi("F16", 57379, 'u')
add_csi("F17", 57380, 'u')
add_csi("F18", 57381, 'u')
add_csi("F19", 57382, 'u')
add_csi("F20", 57383, 'u')
add_csi("F21", 57384, 'u')
add_csi("F22", 57385, 'u')
add_csi("F23", 57386, 'u')
add_csi("F24", 57387, 'u')
add_csi("F25", 57388, 'u')
add_csi("F26", 57389, 'u')
add_csi("F27", 57390, 'u')
add_csi("F28", 57391, 'u')
add_csi("F29", 57392, 'u')
add_csi("F30", 57393, 'u')
add_csi("F31", 57394, 'u')
add_csi("F32", 57395, 'u')
add_csi("F33", 57396, 'u')
add_csi("F34", 57397, 'u')
add_csi("F35", 57398, 'u')
add_csi("KP_0", 57399, 'u')
add_csi("KP_1", 57400, 'u')
add_csi("KP_2", 57401, 'u')
add_csi("KP_3", 57402, 'u')
add_csi("KP_4", 57403, 'u')
add_csi("KP_5", 57404, 'u')
add_csi("KP_6", 57405, 'u')
add_csi("KP_7", 57406, 'u')
add_csi("KP_8", 57407, 'u')
add_csi("KP_9", 57408, 'u')
add_csi("KP_DECIMAL", 57409, 'u')
add_csi("KP_DIVIDE", 57410, 'u')
add_csi("KP_MULTIPLY", 57411, 'u')
add_csi("KP_SUBTRACT", 57412, 'u')
add_csi("KP_ADD", 57413, 'u')
add_csi("KP_ENTER", 57414, 'u')
add_csi("KP_EQUAL", 57415, 'u')
add_csi("KP_SEPARATOR", 57416, 'u')
add_csi("KP_LEFT", 57417, 'u')
add_csi("KP_RIGHT", 57418, 'u')
add_csi("KP_UP", 57419, 'u')
add_csi("KP_DOWN", 57420, 'u')
add_csi("KP_PAGE_UP", 57421, 'u')
add_csi("KP_PAGE_DOWN", 57422, 'u')
add_csi("KP_HOME", 57423, 'u')
add_csi("KP_END", 57424, 'u')
add_csi("KP_INSERT", 57425, 'u')
add_csi("KP_DELETE", 57426, 'u')
add_csi("KP_BEGIN", 1, 'E')
add_csi("KP_BEGIN", 57427, '~')  
add_csi("MEDIA_PLAY", 57428, 'u')
add_csi("MEDIA_PAUSE", 57429, 'u')
add_csi("MEDIA_PLAY_PAUSE", 57430, 'u')
add_csi("MEDIA_REVERSE", 57431, 'u')
add_csi("MEDIA_STOP", 57432, 'u')
add_csi("MEDIA_FAST_FORWARD", 57433, 'u')
add_csi("MEDIA_REWIND", 57434, 'u')
add_csi("MEDIA_TRACK_NEXT", 57435, 'u')
add_csi("MEDIA_TRACK_PREVIOUS", 57436, 'u')
add_csi("MEDIA_RECORD", 57437, 'u')
add_csi("LOWER_VOLUME", 57438, 'u')
add_csi("RAISE_VOLUME", 57439, 'u')
add_csi("MUTE_VOLUME", 57440, 'u')
add_csi("LEFT_SHIFT", 57441, 'u')
add_csi("LEFT_CONTROL", 57442, 'u')
add_csi("LEFT_ALT", 57443, 'u')
add_csi("LEFT_SUPER", 57444, 'u')
add_csi("LEFT_HYPER", 57445, 'u')
add_csi("LEFT_META", 57446, 'u')
add_csi("RIGHT_SHIFT", 57447, 'u')
add_csi("RIGHT_CONTROL", 57448, 'u')
add_csi("RIGHT_ALT", 57449, 'u')
add_csi("RIGHT_SUPER", 57450, 'u')
add_csi("RIGHT_HYPER", 57451, 'u')
add_csi("RIGHT_META", 57452, 'u')
add_csi("ISO_LEVEL3_SHIFT", 57453, 'u')
add_csi("ISO_LEVEL5_SHIFT", 57454, 'u')

write_keys(keys)
