#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <algorithm>
#include <utf8proc.h>
#include "../core_types.h"
#include "core/utils/logging.h"
#include "tuilib_types.h"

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
        cell.ch |= static_cast<uint32_t>((unsigned char)data[i]) << (i * 8);
    }
}
void c_cells::set_ch(c_cell& cell, char ch){
    cell.ch = 0;
    cell.ch = static_cast<uint32_t>(ch);
}
std::string c_cells::get_ch(const c_cell& cell) const{
    if (cell.flags & core::flags::LONG_STR){
        return m_long_strings[cell.ch];
    }
    std::array<char, 4> values;
    uint32_t value = cell.ch;
    for (size_t i = 0; i < 4; i ++){
        values[i] = static_cast<char>((value >> (i * 8)) & 0xff);
    }
    return std::string(values.data());
}
constexpr uint32_t unicode_space(const char* space){
    uint32_t value = 0;
    for (size_t i = 0; i < 4; i ++){
        if (space[i] == '\0'){
            break;
        }
        value |= static_cast<uint32_t>((unsigned char)space[i]) << (i * 8);
    }
    return value;
}
bool c_cells::is_space(const c_cell& cell) const{
    if (cell.flags & core::flags::LONG_STR || is_multy_cel(cell)){
        return false;
    }
    if ('!' <= cell.ch  && cell.ch <= '~'){
        return false;
    }
    if (cell.ch == static_cast<uint32_t>(' ') || cell.ch == unicode_space("　")){
        return true;
    }
    utf8proc_uint8_t buff[4] = {
        static_cast<utf8proc_uint8_t>((cell.ch >> 0) & 0xff),
        static_cast<utf8proc_uint8_t>((cell.ch >> 8) & 0xff),
        static_cast<utf8proc_uint8_t>((cell.ch >> 16) & 0xff),
        static_cast<utf8proc_uint8_t>((cell.ch >> 24) & 0xff)
    };
    utf8proc_int32_t cp;
    int consumed = utf8proc_iterate(buff, 4, &cp);
    if (consumed < 0){ // invalid UTF-8
        return false;
    } 
    int catagory = utf8proc_category(cp);
    return catagory == UTF8PROC_CATEGORY_ZS;
}

int c_cells::set_multy_cell(c_cell& cell, c_multy_cell mc){
    m_multy_cells.push_back(mc);
    cell.ch = m_multy_cells.size() - 1;
    cell.flags |= ::flags::MULTY_CELL;
    return cell.ch;
}
void c_cells::set_multy_cell_idx(c_cell& cell, int idx){
    cell.ch = idx;
    cell.flags |= ::flags::MULTY_CELL;
}
c_multy_cell& c_cells::get_multy_cell(const c_cell& cell){
    // NOTE: this should not happen however if it dose i want to know why. This code can be removed eventually once i know this won't happen.
    if (cell.ch > m_multy_cells.size()){ 
        logger::error("[c_cells] cell.ch is not a valid cell. Cell.ch=" + std::to_string(cell.ch) + ", cell.flags=" + std::to_string(cell.flags) + ", m_multy_cells.size()=" + std::to_string(m_multy_cells.size()));
        throw std::runtime_error("[c_cells] cell.ch is not a valid cell. Cell.ch=" + std::to_string(cell.ch) + ", cell.flags=" + std::to_string(cell.flags) + ", m_multy_cells.size()=" + std::to_string(m_multy_cells.size()));
    }
    return m_multy_cells[cell.ch];
}
bool c_cells::is_multy_cel(const c_cell& cell) const{
    return cell.flags & ::flags::MULTY_CELL;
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

