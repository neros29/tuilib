#pragma once
#include <bitset>
#include <vector>
#include <array>
#include <inttypes.h>
#include <string_view>

namespace core_utils{
    int c_utf8_byte_len(unsigned char firstbyte);
    int c_utf8_char_width(std::string_view ch);
    inline uint64_t c_blend_colors(const uint64_t isrc, const uint64_t idst, uint8_t sa) {
        uint64_t ires = (isrc * sa + idst * (255 - sa)) >> 8; // all equations for all values is done in a single register.
        return ires & 0xff00ff00ff; // and with bit mask to zero extra bytes.
    }
    inline uint8_t c_blend_alpha(const uint8_t sa, const uint8_t da){
        // return static_cast<uint8_t>(((sa << 8) + (da * (255 - sa))) >> 8);
        return static_cast<uint8_t>(
            ((sa << 8) + (da * (256 - sa))) >> 8
        );
    }
    std::array<char, 2> parse_csi_data(std::string_view s, std::vector<uint16_t>& results, std::bitset<24>& separators); // for separators a 1 means the separator is a : a 0 means it was a ; so for example 6:5;5:6 the separator  for index 1 would be 1 but for index 3 would be 0 and index 5 would be 1
    void add_int(std::string& ouput_str, uint16_t value);
}
