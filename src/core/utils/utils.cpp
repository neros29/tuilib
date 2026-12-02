#include "../core.h"
#include <utf8proc.h>

using namespace std;

int core_utils::c_utf8_byte_len(unsigned char firstByte) {
    // Check the value of the first byte to determine the sequence length
    if (firstByte >= 0x00 && firstByte <= 0x7F) {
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

std::array<u_int8_t, 4> core_utils::c_blend_colors(const std::array<u_int8_t, 4>& src, const std::array<u_int8_t, 4>& dst) {
    if (src[3] == 0) return dst;
    if (src[3] == 255) return src;

    std::array<uint8_t, 4> result;
    //integer promotion
    uint32_t inv_alpha_src = 256 - src[3];
    uint32_t alpha_src = src[3];
    // Integer lerp.
    for (int i = 0; i < 3; i ++){
        result[i] = static_cast<uint8_t>((src[i] * alpha_src + dst[i] * inv_alpha_src) >> 8);
    }
    // accumulate alpha
    result[3] = static_cast<uint8_t>(((alpha_src << 8) + (dst[3] * inv_alpha_src)) >> 8);
    return result;
}
