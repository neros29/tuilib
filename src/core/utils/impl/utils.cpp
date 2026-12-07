#include "../utils.h"
#include <cstddef>
#include <cstdint>
#include <utf8proc.h>
#include <array>
#include <limits>
#include <vector>

using namespace std;

int core_utils::c_utf8_byte_len(unsigned char firstByte) {
    // Check the value of the first byte to determine the sequence length
    if (firstByte <= 0x7F) {
        // 0xxxxxxx: 1 byte
        return 1;
    } else if (firstByte >= 0xC2 && firstByte <= 0xDF) {
        // 110xxxxx: 2 bytes
        return 2;
    } else if (firstByte >= 0xE0 && firstByte <= 0xEF) {
        // 1110xxxx: 3 bytes
        return 3;
    } else if (firstByte >= 0xF0 && firstByte <= 0xF7) {
        // 11110xxx: 4 bytes
        return 4;
    } else if (firstByte >= 0xF8 && firstByte <= 0xFB) {
        // 111110xx: 5 bytes
        return 5;
    } else if (firstByte == 0xFC) {
        // 1111110x: 6 bytes
        return 6;
    } 
    else {
        // Invalid first byte - not a valid sequence
        return -1; // Or throw an exception, depending on desired behavior
    }
}

int core_utils::c_utf8_char_width(std::string_view s){
    if (s.empty()) return 0;
    utf8proc_int32_t cp = 0;
    // utf8proc_iterate decodes the first codepoint from UTF-8 bytes.
    // It returns number of bytes consumed, or a negative value on error.
    int consumed = utf8proc_iterate(
        reinterpret_cast<const utf8proc_uint8_t*>(s.data()),
        static_cast<utf8proc_ssize_t>(s.size()),
        &cp
    );

    if (consumed < 0) return 1;                 // invalid UTF-8
    if (static_cast<size_t>(consumed) != s.size()) {
        return 1;
    }
    int w = utf8proc_charwidth(cp);             // 0/1/2 (and sometimes -1)
    if (w < 0) return 1;                        // non-printable -> treat as 1
    return w;
}
std::array<char, 2> core_utils::parse_csi_data(std::string_view s, std::vector<uint16_t>& results, std::bitset<24>& separators){ 
    // for separators a 1 means the separator is a : a 0 means it was a ; so for example 6:5;5:6 the separator  for index 1 would be 1 but for index 3 would be 0 and index 5 would be 1
    results.clear();
    separators.reset();
    uint32_t value = 0;
    bool has_diget = false;
    char private_marker = '\0';
    for (const char ch : s){
        if (results.size() >= 24){ // this is what ghostty sets as maximum CSI param length.
            break;
        }
        if (0x3C <= ch && ch <= 0x3F){
            private_marker = ch;
        }
        else if (0x30 <= ch && ch <= 0x39){ // is digit
            value = (value * 10) + (ch - '0');
            if (value > std::numeric_limits<uint16_t>::max()){
                return {'\0', '\0'};
            }
            has_diget = true;
        }
        else if (ch == ':' || ch == ';'){
            results.push_back(static_cast<uint16_t>(value)); 
            separators.set(results.size() - 1, ch == ':');
            value = 0;
            has_diget = true;
        }
        else if (0x40 <= ch && ch <= 0x7E){
            if (has_diget){
                results.push_back(static_cast<uint16_t>(value));
            }
            return {private_marker, ch};
        } else {
            break;
        }
    }
    return {'\0', '\0'};
}

void core_utils::add_int(std::string& output_str, uint16_t value){
    if (value == 0) {
        output_str.push_back('0');
        return;
    }
    char digets[5] = "\0\0\0\0";
    int i = 0;
    while (value > 0){
        digets[i] = (value % 10) + '0';
        value /= 10;
        i ++;
    }
    while (i > 0){
        output_str.push_back(digets[--i]);
    }
}
