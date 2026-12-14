#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <algorithm>
#include "../core_types.h"

using namespace core;

void c_cells::set_ch(c_cell& cell, std::string_view data){
    cell.ch = 0;
    if (data.size() >= 4){
        auto it = std::find(m_long_strings.begin(), m_long_strings.end(), data);
        if (it != m_long_strings.end()){
            cell.ch = std::distance(m_long_strings.begin(), it);
        } else {
            m_long_strings.push_back(std::string(data));
            cell.ch = m_long_strings.size() - 1;
        }
        cell.flags |= core::flags::LONG_STR;
        return;
    }
    for (size_t i = 0; i < 4; i ++){
        if (i >= data.size()){
            break;
        }
        cell.ch |= static_cast<uint64_t>((unsigned char)data[i]) << (i * 8);
    }
}
void c_cells::set_ch(c_cell& cell, char ch){
    cell.ch = 0;
    cell.ch = static_cast<uint64_t>(ch);
}
std::string c_cells::get_ch(const c_cell& cell) const{
    if (cell.flags & core::flags::LONG_STR){
        return m_long_strings[cell.ch];
    }
    std::array<char, 4> values;
    uint64_t value = cell.ch;
    for (size_t i = 0; i < 4; i ++){
        values[i] = static_cast<char>((value >> (i * 8)) & 0xff);
    }
    return std::string(values.data());
}
static constexpr uint64_t SPACE_VAL = static_cast<uint64_t>(' ');
bool c_cells::is_space(const c_cell& cell) const{
    if (cell.flags & core::flags::LONG_STR){
        return false;
    }
    return cell.ch == SPACE_VAL;
}

void c_cell::clear(){
    ch = 0;
    fg = {0, 0, 0, 0};
    bg = {0, 0, 0, 0};
    flags = 0;
    style = 0;
}

// get style and flags
bool c_cell::operator ==(const c_cell& chi) const{
    if (chi.ch != ch){
        return false;
    }
    if (chi.bg != bg){
        return false;
    }
    if (chi.fg != fg){
        return false;
    }
    if (chi.flags != flags){
        return false;
    }
    if (chi.style != style){
        return false;
    }
    return true;
}

bool c_cell::operator !=(const c_cell& chi) const{
    return  !c_cell::operator==(chi);
}
