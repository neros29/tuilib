#include <array>
#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include <cmath>
#include "../../include/tuilib.h"
#include "../core/utils/utils.h"
#include "../core/core_types.h"
#include "tuilib_types.h"

using namespace std;
using namespace core;

/**
 * Blends two RGBA color arrays.
 * @param src The foreground color array [R, G, B, A] (0-255)
 * @param dst The background color array [R, G, B, A] (0-255)
 * @return A new 4-element array containing the blended color.
 */
Surface::Surface(c_surface& is) : m_is(is), m_settings(is.settings), id(m_is.id) {}
Surface::~Surface() {}
Surface::Surface(Surface &&surf): m_is(surf.m_is), m_settings(surf.m_settings), id(surf.id){}
Surface &Surface::operator=(Surface &&surf) {
    if (this != &surf) {
        m_is = surf.m_is;    // steal pointer
    }
    return *this;
}

void Surface::fill_bg(int r, int g, int b, int a) {
    for (size_t i = 0; i != m_is.surface.size(); i++) {
        m_is.surface[i].bg = {static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b), static_cast<uint8_t>(a)};
    }
}
void Surface::fill_fg(int r, int g, int b, int a) {
    for (size_t i = 0; i != m_is.surface.size(); i++) {
        m_is.surface[i].fg = {static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b), static_cast<uint8_t>(a)};
    }
}
void Surface::fill_style(uint32_t s) {
    for (size_t i = 0; i != m_is.surface.size(); i++) {
        m_is.surface[i].style = s;
    }
}
void Surface::fill_ch(std::string_view str) {
    c_cell tmp;
    m_settings.cells->set_ch(tmp, str);
    for (size_t i = 0; i != m_is.surface.size(); i++) {
        m_is.surface[i].ch = tmp.ch;
    }
}

void Surface::register_func(function<bool(Event)> func) {
    m_is.inputFunc = func;
}

void Surface::set_z(int zi) {
    if (zi != m_is.z) {
        m_is.m_dirty = true;
        m_is.z = zi;
    }
}
int Surface::get_z() const {
    return m_is.z;
}

array<int, 2> Surface::get_size() const {
    return {static_cast<int>(m_is.size[0]), static_cast<int>(m_is.size[1])};
}
array<int, 2> Surface::get_offset() const {
    return m_is.offset;
}
void Surface::set_offset(int x, int y) {
    if (x != m_is.offset[0] || y != m_is.offset[1]) {
        m_is.m_dirty = true;
        m_is.offset[0] = x;
        m_is.offset[1] = y;
    }
}

void Surface::extend_size(string direction, int amount) {
    c_cell chr;
    m_settings.cells->set_ch(chr, m_is.defulat_ch);
    if (direction == "Down"){
        m_is.size[1] += amount;
        if (amount > 0){
            m_is.surface.resize(m_is.size[0] * m_is.size[1], chr);
        } else {
            size_t ammont_to_erase = std::abs(amount);
            if (ammont_to_erase > m_is.size[1]){
                throw invalid_argument("Size must not be zero.");
            } else {
                m_is.surface.erase(m_is.surface.begin(), m_is.surface.begin() + ammont_to_erase * m_is.size[0]);
            }
        }
    }
    if (direction == "Up"){
        m_is.size[1] += amount;
        if (amount > 0){
            m_is.surface.insert(m_is.surface.begin(), amount * m_is.size[0], chr);
        } else {
            size_t ammont_to_erase = std::abs(amount);
            if (ammont_to_erase > m_is.size[1]){
                throw invalid_argument("Size must not be zero.");
            } else {
                m_is.surface.erase(m_is.surface.end() - ammont_to_erase * m_is.size[0], m_is.surface.end());
            }
        }
    }
    if (direction == "Right" || direction == "Left"){
        int left_padding = 0;
        int smaller = amount;
        if (direction == "Left"){
            left_padding = amount;
        }
        if (amount < 0){
            if (static_cast<size_t>(std::abs(amount)) > m_is.size[1]){
                throw invalid_argument("Size must not be zero.");
            }
            smaller = 0;
        }
        m_is.size[0] += amount;
        vector<c_cell> new_vec(m_is.size[0] * m_is.size[1], chr);
        for (size_t y = 0; y < m_is.size[1] - smaller; y++){
            for (size_t x = 0; x < m_is.size[0] - smaller; x++){
                int old_idx = y * (m_is.size[0] - amount) + x;
                c_cell& ch = m_is.surface[old_idx];
                if (ch != chr){
                    int new_idx = y * m_is.size[0] + x + left_padding;
                    new_vec[new_idx] = ch;
                }
            }
        }
        m_is.surface.swap(new_vec);
    }
    m_is.m_dirty = true;
}

// void Surface::blit(Surface &surf) {
//     assert(m_is.surface.size() == m_is.size[0] * m_is.size[1]);
//     size_t x = 0;
//     size_t y = 0;
//     for (size_t i = 0; i != m_is.surface.size(); i++) {
//         int r_x = x - surf.m_is.r_cords[0];
//         int r_y = y - surf.m_is.r_cords[1];
//         if (r_x < surf.m_is.size[0] && r_y < surf.m_is.size[1]) {
//             if (r_x >= 0 && r_y >= 0) {
//                 size_t index = (surf.m_is.size[0] * r_y) + r_x;
//                 c_cell& newCharacter = surf.m_is.surface[index];
//                 c_cell& oldCharacter = m_is.surface[i];
//
//                 if (!newCharacter.is_def("ch")){
//                     oldCharacter.set_ch(newCharacter.get_ch());
//                     oldCharacter.or_style(newCharacter.get_style());
//                     if (!newCharacter.is_def("fg")){
//                         auto fg = newCharacter.get_fg();
//                         oldCharacter.set_fg(fg[0], fg[1], fg[2], fg[3]);
//                     }
//                 } 
//                 oldCharacter.or_flags(newCharacter.get_flags());
//                 auto bg = core_utils::c_blend_colors(oldCharacter.get_bg(), newCharacter.get_bg());
//                 oldCharacter.set_bg(bg[0], bg[1], bg[2], bg[3]);
//             }
//         }
//         if (x == m_is.size[0] - 1) {
//             x = 0;
//             y++;
//         } else {
//             x++;
//         }
//     }
//     m_is.m_dirty = true;
// }

void Surface::drawRect(std::array<int, 2> top_li, std::array<int, 2> bottom_ri, std::string_view str, std::array<int, 3> fg, std::array<int, 3> bg, int s){
    std::array<size_t, 2> top_l {static_cast<size_t>(top_li[0]), static_cast<size_t>(top_li[1])};
    std::array<size_t, 2> bottom_r {static_cast<size_t>(bottom_ri[0]), static_cast<size_t>(bottom_ri[1])};
    // create list of lines
    std::vector<std::string_view> str_line;
    size_t start = 0;
    size_t end = str.find('\n');
    while (end != std::string_view::npos){
        str_line.push_back(str.substr(start, end - start));
        start = end + 1;
        end = str.find('\n', start);
    }
    str_line.push_back(str.substr(start));

    size_t width = min(m_is.size[0], bottom_r[0]);
    size_t height = min(m_is.size[1], bottom_r[1]);

    bool apply_fg {fg[0] >= 0 && fg[1] >= 0 && fg[2] >= 0};
    bool apply_bg {bg[0] >= 0 && bg[1] >= 0 && bg[2] >= 0};
    bool apply_s {s >= 0};

    for (size_t y = top_l[1]; y < height; y ++){
        std::string_view line;
        if (y - top_l[1] < str_line.size()){
            line = str_line[y - top_l[1]];
        } else {
            line = "";
        }
        int place_holder_value = 0;
        int place_holder = 0;
        size_t str_idx = 0;
        for (size_t x = top_l[0]; x < width; x ++){
            int idx = y * m_is.size[0] + x;
            c_cell& cell = m_is.surface[idx];
            if (place_holder > 0){
                place_holder --;
                m_settings.cells->set_multy_cell_idx(cell, place_holder_value); 
            }
            else if (str_idx < line.size()){
                int byte_width = core_utils::c_utf8_byte_len(line[str_idx]);
                std::string_view ch = line.substr(str_idx, byte_width);
                if (byte_width > 1){
                    place_holder = core_utils::c_utf8_char_width(ch) - 1;
                    c_multy_cell mc{
                        std::string(ch),
                        {-1, -1},
                        place_holder + 1
                    };
                    place_holder_value = m_settings.cells->set_multy_cell(cell, mc);
                } else {
                    m_settings.cells->set_ch(cell, ch);
                }
                str_idx += byte_width;
            } else {
                m_settings.cells->set_ch(cell, ' ');
            }
            if (apply_fg) cell.fg = {static_cast<uint8_t>(fg[0]), static_cast<uint8_t>(fg[1]), static_cast<uint8_t>(fg[2]), 255};
            if (apply_bg) cell.bg = {static_cast<uint8_t>(bg[0]), static_cast<uint8_t>(bg[1]), static_cast<uint8_t>(bg[2]), 255};
            if (apply_s) cell.style = s;
        }
    }
    m_is.m_dirty = true;
}
void Surface::drawMultyCell(std::array<int, 2> top_li, std::array<int, 2> bottom_ri, std::string_view str, int ammont){
    std::array<size_t, 2> top_l {static_cast<size_t>(top_li[0]), static_cast<size_t>(top_li[1])};
    std::array<size_t, 2> bottom_r {static_cast<size_t>(bottom_ri[0]), static_cast<size_t>(bottom_ri[1])};
    size_t width = min(m_is.size[0], bottom_r[0]);
    size_t height = min(m_is.size[1], bottom_r[1]);
    c_multy_cell c{std::string(str), {-1, -1}, ammont};
    int c_idx = -1;
    for (size_t y  = top_l[1]; y < height; y ++){
        for (size_t x  = top_l[0]; x < width; x ++){
            int idx = y * m_is.size[0] + x;
            c_cell& cell = m_is.surface[idx];
            if (c_idx == -1){
                c_idx = m_settings.cells->set_multy_cell(cell, c);
            } else {
                m_settings.cells->set_multy_cell_idx(cell, c_idx);
            }
        }
    }
}
Cell Surface::operator[](int x) {return Cell(m_is, m_is.surface[x]); }
const Cell Surface::operator[](int x) const { return Cell(m_is, m_is.surface[x]); }
