#include <string>
#include <inttypes.h>

namespace core_utils{
    int c_utf8_byte_len(unsigned char firstbyte);
    int c_utf8_char_width(std::string_view ch);
    inline uint64_t c_blend_colors(const uint64_t isrc, const uint64_t idst, uint8_t sa) {
        uint64_t ires = (isrc * sa + idst * (255 - sa)) >> 8; // all equations for all values is done in a single register.
        return ires & 0xff00ff00ff; // and with bit mask to zero extra bytes.
    }
    inline uint8_t c_blend_alpha(const uint8_t sa, const uint8_t da){
        return static_cast<uint8_t>(((sa << 8) + (da * (255 - sa))) >> 8);
    }
}
