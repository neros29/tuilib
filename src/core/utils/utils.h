#pragma once
#include <bitset>
#include <vector>
#include <array>
#include <inttypes.h>
#include <string_view>

namespace core_utils{
    int c_utf8_byte_len(unsigned char firstbyte);
    int c_utf8_char_width(std::string_view ch);
    inline std::array<uint8_t, 4> c_blend_colors(const std::array<uint8_t, 4>& src, const std::array<uint8_t, 4>& dst) {
        if (src[3] == 0) return dst;
        if (src[3] == 255) return src;

        std::array<uint8_t, 4> result;
        //integer promotion
        uint32_t inv_alpha_src = 256 - src[3];
        uint32_t alpha_src = src[3];

        // Integer lerp.
        result[0] = static_cast<uint8_t>((src[0] * alpha_src + dst[0] * inv_alpha_src) >> 8);
        result[1] = static_cast<uint8_t>((src[1] * alpha_src + dst[1] * inv_alpha_src) >> 8);
        result[2] = static_cast<uint8_t>((src[2] * alpha_src + dst[2] * inv_alpha_src) >> 8);

        // accumulate alpha
        result[3] = static_cast<uint8_t>(((src[3] << 8) + (dst[3] * (256 - src[3]))) >> 8);
        return result;
    }
    std::array<char, 2> parse_csi_data(std::string_view s, std::vector<uint16_t>& results, std::bitset<24>& separators); // for separators a 1 means the separator is a : a 0 means it was a ; so for example 6:5;5:6 the separator  for index 1 would be 1 but for index 3 would be 0 and index 5 would be 1
    void add_int(std::string& ouput_str, uint16_t value);
}
