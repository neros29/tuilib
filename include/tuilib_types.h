#pragma once
#include <array>
#include <cstdint>
#include <string>

namespace drivers {
    namespace setup_flags {
        constexpr uint16_t APPLICATION = 1 << 0;
        constexpr uint16_t STANDARD = 0x1 << 1 ;
        constexpr uint16_t MOUSE_CLICKS_ONLY = 0x1 << 2 ;
        constexpr uint16_t MOUSE_DRAG_MOVEMENT = 0x1 << 3 ;
        constexpr uint16_t MOUSE_ALL_MOVEMENT = 0x1 << 4 ;
        constexpr uint16_t KITTY_INPUT_DECIDE = 0x1 << 5 ;
        constexpr uint16_t FORCE_KITTY_INPUT_1 = 0x1 << 6 ;
        constexpr uint16_t NORMAL = MOUSE_DRAG_MOVEMENT | APPLICATION | STANDARD | KITTY_INPUT_DECIDE;
    }
}
namespace flags{
    constexpr uint16_t NONE = 0;
    constexpr uint16_t MULTI_CELL = 1 << 1;
    constexpr uint16_t DRAW_OVER = 1 << 2;
    constexpr uint16_t ZERO_WIDTH = 1 << 3;
    constexpr uint16_t NO_ALPHA_BLEND = 1 << 4;
};
namespace engine_flags{
    constexpr uint16_t NONE = 0;
    constexpr uint16_t NO_ALPHA_BLEND = 1 << 1;
}
namespace styles{
    constexpr uint16_t NONE =          0;
    constexpr uint16_t BOLD =          1 << 0;
    constexpr uint16_t DIM =           1 << 1;
    constexpr uint16_t ITALIC =        1 << 2;
    constexpr uint16_t UNDERLINE =     1 << 3;
    constexpr uint16_t BLINKING =      1 << 4;
    constexpr uint16_t INVERSE =       1 << 5;
    constexpr uint16_t HIDDEN =        1 << 6;
    constexpr uint16_t STRIKETHROUGH = 1 << 7;
};
enum class KeyModifiers : uint8_t{
    NONE =      0,
	SHIFT =     0b1,
	ALT =       0b10,
	CTRL =      0b100,
	SUPER =     0b1000,
	HYPER =     0b10000,
	META =      0b100000,
	CAPS_LOCK = 0b1000000,
	NUM_LOCK =  0b10000000,
};
inline KeyModifiers operator|(KeyModifiers lhs, KeyModifiers rhs) {
    return static_cast<KeyModifiers>(
        static_cast<uint8_t>(lhs) | static_cast<uint8_t>(rhs)
    );
}

// We also overload the bitwise AND operator for checking flags
inline bool operator&(KeyModifiers lhs, KeyModifiers rhs) {
    return static_cast<bool>(
        static_cast<uint8_t>(lhs) & static_cast<uint8_t>(rhs)
    );
}

enum class Key : uint32_t{
#define U_KEY(name, id, text) name = id,
#include "../data/unique_keys.def"
#undef U_KEY
};
enum class Kind: uint8_t { Key, Text, Paste, Resize};
enum class Type: uint8_t { Local, Global};
enum class KeyState: uint8_t { Press, Release, Repeat};

struct Event{
    Kind kind = Kind::Key;
    KeyModifiers modifier = KeyModifiers::NONE;
    std::string text = {""};
    Key key = Key::NONE;
    Type type = Type::Local;
    std::array<int, 2> mouse_cords {-1, -1};
    KeyState state = KeyState::Press;
    bool operator==(Event e) const{
        return kind == e.kind && modifier == e.modifier && key == e.key && text == e.text;
    };
};
namespace std {
    inline std::string to_string(Key a){
        switch (a){
#define U_KEY(name, id, text)\
            case static_cast<Key>(id): return text;
#include "../data/unique_keys.def"
#undef U_KEY
            default:
                return "NONE";
        }
        return "NONE";
    }
    inline std::string to_string(Event e){
        return "Kind: " + std::to_string(static_cast<uint8_t>(e.kind)) +" Key: " + std::to_string(e.key) + " Text: " + e.text + " mods: " + std::to_string(static_cast<uint8_t>(e.modifier));
    }
}
