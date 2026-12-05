#include <array>
#include <cstdint>
#include <new>
#include <stdexcept>
#include <string>
#include <variant>
#include "../core_types.h"

using namespace std;
using namespace core;
using namespace drivers;


static void cheakInput(int r, int g, int b, int a){
    if (r > 255 || g > 255 || b > 255 || a > 255){
        throw invalid_argument{"colors must be bettween 0 and 255"};
    }
    if (r < 0 || g < 0 || b < 0 || a < 0){
        throw invalid_argument{"colors must be none negative"};
    }
}
static std::array<uint8_t, 3> m_int2arr(const uint64_t color) {
    return {
        static_cast<uint8_t>((color >> 0)  & 0xff),
        static_cast<uint8_t>((color >> 16)  & 0xff),
        static_cast<uint8_t>((color >> 32) & 0xff),
    };
}
static void m_clear(uint64_t& color){
    color = 0;
}
static void m_arr2int(uint64_t& color, std::array<uint8_t, 3> arr){
    m_clear(color);
    color |= static_cast<uint64_t>(arr[0]) << 0; 
    color |= static_cast<uint64_t>(arr[1]) << 16; 
    color |= static_cast<uint64_t>(arr[2]) << 32; 
}

void c_cell::set_fg(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha){
    m_fg_a = alpha;
    m_arr2int(m_fg, {red, green, blue});
}

void c_cell::set_ifg(uint64_t value){
    m_fg = value;
}
void c_cell::set_bg(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha){
    m_bg_a = alpha;
    m_arr2int(m_bg, {red, green, blue});
}
void c_cell::set_ibg(uint64_t value){
    m_bg = value;
}
void c_cell::set_ibga(uint8_t a){
    m_bg_a = a;
}
void c_cell::set_ifga(uint8_t a){
    m_fg_a = a;
}
void c_cell::set_ch(std::string_view chi){
    if (chi.size() < 8){
        array<char, 8> data;
        for (int i = 0; i < 8; i ++){
            if (i < chi.size()){
                data[i] = chi[i];
            } else {
                data[i] = '\0';
            }
        }
        m_ch = data;
    } else {
        m_ch = new std::string(chi);
    }
}
void c_cell::set_ch(char chi){
    array<char, 8> data = {chi, '\0'};
    m_ch = data;
}
std::string c_cell::get_ch() const{
    if (holds_alternative<std::monostate>(m_ch)){
        return " ";
    }
    else if (auto v = std::get_if<std::array<char, 8>>(&m_ch)){
        return std::string(v->data());
    }
    return std::string(*std::get<std::string*>(m_ch));
}

// get fg
std::array<uint8_t, 3> c_cell::get_fg() const{
    return m_int2arr(m_fg);
}
uint64_t c_cell::get_ifg() const{
    return m_fg;
}
// get bg
std::array<uint8_t, 3> c_cell::get_bg() const{
    return m_int2arr(m_bg);
}
uint64_t c_cell::get_ibg() const{
    return m_bg;
}

// get alpha
uint8_t c_cell::get_ibga() const{
    return m_bg_a;
}
uint8_t c_cell::get_ifga() const{
    return m_fg_a;
}
// set style
void c_cell::set_style(uint16_t flags){
    m_flags = (m_flags & ~flags::STYLE_MASK) | ((static_cast<uint32_t>(flags) << flags::STYLE_SHIFT) & flags::STYLE_MASK);
}
void c_cell::or_style(uint16_t flags){
    m_flags = m_flags | ((static_cast<uint32_t>(flags) << flags::STYLE_SHIFT) & flags::STYLE_MASK);
}
// get style and flags
uint16_t c_cell::get_style() const{
    return static_cast<uint16_t>((m_flags & flags::STYLE_MASK) >> flags::STYLE_SHIFT);
}
void c_cell::set_flags(uint16_t flags){
    m_flags = (m_flags & ~flags::SYSTEM_MASK) | (static_cast<uint32_t>(flags) << flags::SYSTEM_SHIFT);
};
void c_cell::or_flags(uint16_t flags){
    m_flags = m_flags | (static_cast<uint32_t>(flags) << flags::SYSTEM_SHIFT);
}
uint16_t c_cell::get_flags() const{
    return static_cast<uint16_t>((m_flags & flags::SYSTEM_MASK) >> flags::SYSTEM_SHIFT);
}
bool c_cell::is_def(std::string_view type) const{
    if (type == "ch"){
        return std::get_if<std::monostate>(&m_ch);
    }
    else if (type == "fg"){
        return !(m_fg_a);
    }
    else if (type == "bg"){
        return !(m_bg_a);
    }
    else {
        throw invalid_argument{"You must pass eather ch, fg, or bg into get_def."};
    }
}
bool c_cell::operator ==(const c_cell& chi) const{
    if (chi.m_bg != m_bg){
        return false;
    }
    if (chi.m_bg_a != m_bg_a){
        return false;
    }
    if (chi.m_fg_a != m_fg_a){
        return false;
    }
    if (chi.m_fg != m_fg){
        return false;
    }
    if (chi.m_ch != m_ch){
        return false;
    }
    if (chi.m_flags != m_flags){
        return false;
    }
    return true;
}

bool c_cell::operator !=(const c_cell& chi) const{
    return  !c_cell::operator==(chi);
}
void c_cell::clear(){
    if (holds_alternative<std::string*>(m_ch)){
        delete std::get<std::string*>(m_ch);
    }
    m_fg = 0;
    m_bg = 0;
    m_bg_a = 0;
    m_fg_a = 0;
    m_ch = std::monostate();
    m_flags = styles::NONE;
}
