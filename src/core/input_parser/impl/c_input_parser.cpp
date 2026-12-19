#include <bitset>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <term.h>
#include <unistd.h>
#include <termios.h>
#include <unordered_map>
#include <utf8proc.h>
#include <utility>
#include <vector>
#include "../c_input_parser.h"
#include "../../utils/logging.h"
#include "../../utils/utils.h"
#include "../../core_types.h"
#include "../../../../include/tuilib_types.h"

using namespace drivers;
using namespace c_input_parser_internals;
using namespace std;
using namespace core;

enum class KEY_TYPES: uint8_t{
#define TYPE(name, value) name = value,
#include "../../../../data/key_types.def"
#undef TYPE
};

long long c_input_parser_internals::make_key(int i, char c) {
    return (static_cast<long long>(i) << 8) | static_cast<unsigned char>(c);
}
static void dump_debug([[maybe_unused]] string_view m_buff, [[maybe_unused]] State& state, [[maybe_unused]] Data& data, [[maybe_unused]] size_t index,[[maybe_unused]] string msg, [[maybe_unused]] string func){
    fstream file("logs/debug-dump", ios::app);
    file << "=============" << msg  << "=============" << endl;
    file << "Function: " << func << endl;;
    file << "BUFF: '" << m_buff << "'" << endl;
    file << "DATA: 'EVENT: Kind = " << to_string(static_cast<uint8_t>(data.event.kind));
    file << " modifers = " << to_string(static_cast<uint8_t>(data.event.modifier));
    file << " text = '" << data.event.text << "'";
    file << " Key = " << to_string(static_cast<uint8_t>(data.event.key));
    file << endl;
    file << "INDEX: " << index << endl;
    file << "STATE:  " << to_string(static_cast<uint8_t>(state)) << endl;
    file.flush();
    file.close();
}

size_t c_input_parser_internals::ground(string_view m_buff, State& state, Data& data, Context& cont, size_t index){
    for (size_t i = index; i < m_buff.size(); i++){
        const char& ch = m_buff[i];
        if (ch >= '\x20' && ch <= '\x7e'){ // Check if character is in printable ASCII
            if (data.has_data()){
                data.push(); // Push since multiple ASCII in a row are separate events.
            } 
            if (data.event.modifier != KeyModifiers::NONE){
                data.event.kind = Kind::Key;
                data.event.key = static_cast<Key>(ch);
            } else {
                data.event.kind = Kind::Text;
                if (ch >= 'A' && ch <= 'Z'){
                    data.event.key = static_cast<Key>(ch + ('a' - 'A'));
                } else {
                    data.event.key = static_cast<Key>(ch);
                }
                data.event.text = string(1, ch);
            }
            continue;
        } 
        else if (ch == '\x1b'){ // Check if character is the escape character.
            if (data.has_data()){
                data.push(); // Push since this is the start of a new sequence.
            }
            state = State::Esc;
            return i;
        } 
        else if (cont.ctrl_map.find(ch) != cont.ctrl_map.end()){ // check if character is the control map
            if (data.has_data()){
                data.push(); // Push since a ctrl character is always independent.
            }
            pair<Key, int> key = cont.ctrl_map[ch];
            data.event.key = key.first;
            data.event.modifier = data.event.modifier | static_cast<KeyModifiers>(key.second);
            data.event.kind = Kind::Key;
            continue;
        }
        else if (ch >= '\xC2' && ch <= '\xF4'){ // Check if character is a Unicode first byte.
            state = State::Utf8;
            return i;
        }
        else { //Unknown data move on.
            if (data.has_data()){
                data.push(); // since this byte was unknown there is no chance later bytes can affect this event.
            }
            continue;
        }
    }
    return m_buff.size();
}
static size_t esc(string_view m_buff, State& state, Data& data, [[maybe_unused]] Context& cont,  size_t index){ // implement lone escape key detection.
    index += 1;
    if (index >= m_buff.size()){
        data.exit = true;
        return index - 1;
    }
    const char& ch = m_buff[index];
    switch (ch){
        case '[':
            state = State::Csi;
            break;
        case 'O':
            state = State::Ss3;
            break;
        case ']':
            state = State::String;
            break;
        case 'P':
            state = State::String;
            break;
        case '_':
            state = State::String;
            break;
        case '^':
            state = State::String;
            break;
        case 'X':
            state = State::String; 
            break;
        default:
            data.event.modifier = KeyModifiers::ALT | data.event.modifier;
            state = State::Ground;
            return index;
    }
    return index;
}
size_t c_input_parser_internals::paste(string_view m_buff, State& state, Data& data, [[maybe_unused]] Context& cont, size_t index){
    std::vector<uint16_t> results;
    std::bitset<24> seps;
    bool was_esc = false;
    int csi_start = -1;
    for (size_t i = index; i < m_buff.size(); i++){
        const char& ch = m_buff[i];
        if (was_esc){
            if (ch == '['){
                csi_start = i + 1;
            }
            was_esc = false;
        }
        else if (csi_start != -1 && 0x40 <= ch && ch <= 0x7E){
            std::array<char, 2> r = core_utils::parse_csi_data(m_buff.substr(csi_start, (i - csi_start) + 1), results, seps);
            char last_byte = r[1];
            if (last_byte == '\0'){
                logger::warn("[c_input_parser_internals] broken CSI sequence.");
                dump_debug(m_buff, state, data, index, "[c_input_parser_internals] broken CSI sequence.", "paste");
            }
            if (results.size() == 1 && last_byte == '~' && results[0] == 201){
                data.event.kind = Kind::Paste;
                data.event.text = m_buff.substr(index, (csi_start - 2) - index); // subtract two to remove the \x1b[
                data.event.modifier = KeyModifiers::NONE;
                state = State::Ground;
                return i + 1;
            }
        }
        else if (ch == '\x1b'){ // Check if character is the escape character.
            was_esc = true;
        } 
    }
    data.exit = true;
    return index;
}
size_t c_input_parser_internals::ss3(string_view m_buff, State& state, Data& data, Context& cont, size_t index){ 
    index += 1;
    if (index >= m_buff.size()){
        data.exit = true;
        return index - 1;
    }
    const char& ch = m_buff[index];
    if (cont.ss3_map.find(ch) != cont.ss3_map.end()){
       data.event.kind = Kind::Key;
       data.event.key = cont.ss3_map[ch];
    } 
    else {
        logger::warn("[c_input_parser_internals] SS3 End Byte '" + string(1, ch) + "' Is not in table.");
    }
    state = State::Ground;
    return index + 1;
}
void c_input_parser_internals::sgr_mouse(Data& data, std::vector<uint16_t>& results, [[maybe_unused]] std::bitset<24>& seps, std::array<char, 2> chars){
    data.mouse_cords = {results[1], results[2]};
    data.event.kind = Kind::Key;
    if (chars[1] == 'm'){
        data.event.state = KeyState::Release;
    }
    else if (chars[1] == 'M'){
        data.event.state = KeyState::Press;
    }
    int button = results[0];
    if ((results[0] & 4) != 0){
        data.event.modifier = data.event.modifier | KeyModifiers::SHIFT;
        button -= 4;
    }
    if ((results[0] & 8) != 0){
        data.event.modifier = data.event.modifier | KeyModifiers::ALT;
        button -= 8;
    }
    if ((results[0] & 16) != 0){
        data.event.modifier = data.event.modifier | KeyModifiers::CTRL;
        button -= 16;
    }
    if ((results[0] & 32) != 0){
        data.event.key = Key::MOUSE_CURSOR_MOVE;
        return;
        button -= 32;
    }
    switch (button){
        case 0: 
            data.event.key = Key::MOUSE_LEFT; 
            break;
        case 1:
            data.event.key = Key::MOUSE_MIDDLE; 
            break;
        case 2:
            data.event.key = Key::MOUSE_RIGHT; 
            break;

        case 64:
            data.event.key = Key::MOUSE_WHEEL_UP;
            break;
        case 65:
            data.event.key = Key::MOUSE_WHEEL_DOWN;
            break;

        case 66:
            data.event.key = Key::MOUSE_WHEEL_LEFT;
            break;
        case 67:
            data.event.key = Key::MOUSE_WHEEL_RIGHT;
            break;

        case 128:
            data.event.key = Key::MOUSE_1;
            break;

        case 129:
            data.event.key = Key::MOUSE_2;
            break;

        default:
            data.event.key = Key::MOUSE_CURSOR_MOVE;
    }
}
size_t c_input_parser_internals::csi(string_view m_buff, State& state, Data& data, Context& cont, size_t index){ 
    vector<uint16_t> results;
    std::bitset<24> seps;
    size_t start_i = index + 1;
    for (size_t i = index + 1; i < m_buff.size(); i++){
        const char& ch  = m_buff[i];
        if (0x40 <= ch && ch <= 0x7E){
            std::array<char, 2> r_ch = core_utils::parse_csi_data(m_buff.substr(start_i, (i + 1) - start_i), results, seps);
            char end_ch = r_ch[1];
            char private_marker = r_ch[0];
            if (end_ch == '\0'){
                logger::warn("[c_input_parser_internals] Invalid CSI sequence.");
                dump_debug(m_buff, state, data, index, "[c_input_parser_internals] Invalid CSI sequence.", "csi");
                state = State::Ground;
                return i + 1;
            }
            if (end_ch == 'Z'){
                data.event.kind = Kind::Key;
                data.event.key = Key::TAB;
                data.event.modifier = data.event.modifier | KeyModifiers::SHIFT;
                state = State::Ground;
                return i + 1;
            }
            if (private_marker == '<' && results.size() == 3){
                sgr_mouse(data, results, seps, r_ch);
                state = State::Ground;
                return i + 1;
            }

            int param = 1;
            int modifer = 0;
            if (results.size() >= 1){
                param = results[0];
            } 
            if (end_ch == '~' && param == 200){
                state = State::Paste;
                return i + 1;
            }
            if (results.size() >= 2){
                modifer = results[1] - 1;
            }
            auto it = cont.csi_map.find(make_key(param, end_ch));
            if (it != cont.csi_map.end()){
                data.event.kind = Kind::Key;
                data.event.key = it->second;
                data.event.modifier = data.event.modifier | static_cast<KeyModifiers>(modifer);
            } else {
                std::string values;
                for (int p : results){
                    values += ", " ;
                    values += to_string(p);
                }
                dump_debug(m_buff, state, data, index, "[c_input_parser_internals] Unknown CSI sequence.", "csi");
                logger::warn("[c_input_parser_internals] CSI End Byte '" + string(1, end_ch) + "' With params '" + values + "' And private marker " + to_string(private_marker) + " is unknown.");
            }
            state = State::Ground;
            return i + 1;
        }
    }
    data.exit = true;
    return index;
}
size_t c_input_parser_internals::utf8(string_view m_buff, State& state, Data& data, [[maybe_unused]] Context& cont, size_t index){ // TODO make this function work better. Specifically zwj, as well as end of string cases.
    char first_byte = m_buff[index];
    size_t codepoint_len = core_utils::c_utf8_byte_len(first_byte);
    if (codepoint_len > 4){
        dump_debug(m_buff, state, data, index, "[c_input_parser_internals] Too long Unicode code point found.", "utf8");
        logger::warn("[c_input_parser_internals] Too long Unicode code point found.");
        state = State::Ground;
        return index + 1;
    }
    char codepoint[5] {first_byte, '\0', '\0', '\0', '\0'};
    for (size_t i = index  + 1; i < m_buff.size(); i++){
        if (i - index  <= codepoint_len){
            codepoint[i - index] = m_buff[i];
        }
        if (i - index  >= codepoint_len - 1){
            utf8proc_int32_t cp;
            int consumed = utf8proc_iterate(reinterpret_cast<utf8proc_uint8_t*>(codepoint), codepoint_len, &cp);
            if (consumed < 0){ // invalid UTF-8
                dump_debug(m_buff, state, data, i, "[c_input_parser_internals] Invalid utf8 bytes.", "utf8");
                logger::warn("[c_input_parser_internals] Invalid utf8 bytes.");
                state = State::Ground;
                return i + 1;
            } 
            int catagory = utf8proc_category(cp);
            if (catagory == UTF8PROC_CATEGORY_MC || catagory == UTF8PROC_CATEGORY_ME || catagory == UTF8PROC_CATEGORY_MN){
                data.event.text += string(codepoint);
            } 
            else if (cp == 0x200D){
                data.event.text += string(codepoint);
            } 
            else {
                if (data.has_data()){
                    data.push();
                }
                data.event.kind = Kind::Text;
                data.event.text += string(codepoint);
            }
            state = State::Ground;
            return i + 1;
        }
    }
    data.exit = true;
    return index;
}
static size_t parseInput(string& buffer, State& s, Data& d, Context& c){
    size_t idx = 0;
    size_t prev_idx = 0;
    int no_change_ider = 0;
    int MAX_NO_IDX_CHANGE = 5;
    bool clean_state {false};

    while (idx < buffer.size()){
        if (d.exit){
            d.exit = false;
            break;
        }
        if (++no_change_ider >= MAX_NO_IDX_CHANGE){
            logger::warn("[c_input_parser.cpp] Detected infinite loop.");
            dump_debug(buffer, s, d, idx, "", "parseInput");
            clean_state = true;
            break;
        }
        switch (s){
            case State::Ground:
                idx = ground(buffer, s, d, c, idx);
                break;
            case State::Utf8:
                idx = utf8(buffer, s, d, c, idx);
                break;
            case State::Esc:
                idx = esc(buffer, s, d, c, idx);
                break;
            case State::Ss3:
                idx = ss3(buffer, s, d, c, idx);
                break;
            case State::Csi:
                idx = csi(buffer, s, d, c, idx);
                break;
            case State::Paste:
                idx = paste(buffer, s, d, c, idx);
                break;
            default:
                logger::warn("[c_input_parser.cpp] No function defined for state: " + to_string(static_cast<uint8_t>(s)));
                dump_debug(buffer, s, d, idx, "[c_input_parser.cpp] No function defined for state: ", "parseInput");
                d.exit = true;
                clean_state = true;
        }
        if (idx > prev_idx){
            prev_idx = idx;
            no_change_ider = 0;
        }
    }
    if (d.has_data()){
        d.push();
    }
    if (clean_state){
        s = State::Ground;
        d.clear();
        return buffer.size();
    }
    return idx;
}
void c_input_parser::m_fill_context(){
    if (m_cont.csi_map.empty() && m_cont.ss3_map.empty()){
#define KEY(name, id, type, param, last_byte)\
        if (type == static_cast<uint8_t>(KEY_TYPES::CSI)){\
            long long key = make_key(param, static_cast<char>(last_byte));\
            m_cont.csi_map[key] = Key::name;\
        }\
        else if (type == static_cast<uint8_t>(KEY_TYPES::SS3)){\
            m_cont.ss3_map[static_cast<char>(last_byte)] = Key::name;\
        }\
        else if (type == static_cast<uint8_t>(KEY_TYPES::CTRL)){\
            m_cont.ctrl_map[static_cast<char>(last_byte)] = pair<Key, int>(Key::name, param);\
        }
#include "../../../../data/keys.def"
#undef KEY
    }
}

c_events c_input_parser::wait_events(int timeout_ms){
    m_events.clear();
    m_buff += m_settings.driver->poll_read_func(timeout_ms);
    if (!m_buff.empty()){
        size_t idx = parseInput(m_buff, m_state, m_data, m_cont);
        m_buff.erase(m_buff.begin(), m_buff.begin() + idx);
    }
    return c_events {m_data.mouse_cords,  m_events};
}

c_input_parser::c_input_parser(c_settings& settings): m_settings(settings), m_data(m_events){
    m_fill_context();
    logger::debug("[c_input_parser] Exiting Constructor.");
}
