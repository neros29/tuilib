#pragma once
#include <array>
#include <cstdint>
#include <string>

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
enum class modifers : uint8_t{
    none =      0,
	shift =     0b1,
	alt =       0b10,
	ctrl =      0b100,
	super =     0b1000,
	hyper =     0b10000,
	meta =      0b100000,
	caps_lock = 0b1000000,
	num_lock =  0b10000000,
};
inline modifers operator|(modifers lhs, modifers rhs) {
    return static_cast<modifers>(
        static_cast<uint8_t>(lhs) | static_cast<uint8_t>(rhs)
    );
}

// We also overload the bitwise AND operator for checking flags
inline bool operator&(modifers lhs, modifers rhs) {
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
enum class KeyState: uint8_t { Pressed, Released};

struct Event{
    Kind kind;
    modifers modifer;
    std::string text;
    Key key;
    Type type = Type::Local;
    std::array<int, 2> mouse_cords {-1, -1};
    KeyState state = KeyState::Pressed;
    bool operator==(Event e) const{
        return kind == e.kind && modifer == e.modifer && key == e.key && text == e.text;
    };
};
namespace std {
    inline std::string to_string(Key a){
        switch (a){
#define U_KEY(name, id, text)\
            case static_cast<Key>(id): return text;
#include "../data/unique_keys.def"
#undef U_KEY
        }
        return "NONE";
    }
    inline std::string to_string(Event e){
        return "Kind: " + std::to_string(static_cast<uint8_t>(e.kind)) +" Key: " + std::to_string(e.key) + " Text: " + e.text + " mods: " + std::to_string(static_cast<uint8_t>(e.modifer));
    }
}
