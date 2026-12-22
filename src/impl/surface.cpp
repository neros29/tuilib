#include <array>
#include <cassert>
#include <memory>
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
using const_surf_ptr = std::shared_ptr<const core::c_surface>;
using surf_ptr = std::shared_ptr<core::c_surface>;

Surface::Surface(core::c_surface_context surf) : m_surface(surf), m_cell(surf){
    id = m_surf().id;
}
Surface::~Surface() {}

void Surface::fill_bg(int r, int g, int b, int a) {
    m_cheack_surf();
    for (size_t i = 0; i != m_surf().surface.size(); i++) {
        m_surf_fast().surface[i].bg = {static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b), static_cast<uint8_t>(a)};
    }
}
void Surface::fill_fg(int r, int g, int b, int a) {
    m_cheack_surf();
    for (size_t i = 0; i != m_surf().surface.size(); i++) {
        m_surf_fast().surface[i].fg = {static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b), static_cast<uint8_t>(a)};
    }
}
void Surface::fill_style(uint32_t s) {
    m_cheack_surf();
    for (size_t i = 0; i != m_surf().surface.size(); i++) {
        m_surf_fast().surface[i].style = s;
    }
}
void Surface::fill_ch(std::string_view str) {
    m_cheack_surf();
    c_cell tmp;
    m_cells().set_ch(tmp, str);
    for (size_t i = 0; i != m_surf().surface.size(); i++) {
        m_surf_fast().surface[i].ch = tmp.ch;
    }
}

void Surface::register_func(function<bool(Event)> func) {
    m_surf().inputFunc = func;
}

void Surface::set_z(int zi) {
    if (zi != m_surf().z) {
        m_surf().m_dirty = true;
        m_surf().z = zi;
    }
}
int Surface::get_z() const {
    return m_surf().z;
}

array<int, 2> Surface::get_size() const {
    return {static_cast<int>(m_surf().size[0]), static_cast<int>(m_surf().size[1])};
}
array<int, 2> Surface::get_offset() const {
    return m_surf().offset;
}
void Surface::set_offset(int x, int y) {
    if (x != m_surf().offset[0] || y != m_surf().offset[1]) {
        m_surf().m_dirty = true;
        m_surf().offset[0] = x;
        m_surf().offset[1] = y;
    }
}

void Surface::extend_size(string direction, int amount) {
    m_cheack_surf();
    c_cell cell;
    if (direction == "Down"){
        m_surf_fast().size[1] += amount;
        if (amount > 0){
            m_surf_fast().surface.resize(m_surf().size[0] * m_surf().size[1], cell);
        } else {
            size_t ammont_to_erase = std::abs(amount);
            if (ammont_to_erase > m_surf_fast().size[1]){
                throw invalid_argument("Size must not be zero.");
            } else {
                m_surf_fast().surface.erase(m_surf().surface.begin(), m_surf().surface.begin() + ammont_to_erase * m_surf().size[0]);
            }
        }
    }
    if (direction == "Up"){
        m_surf_fast().size[1] += amount;
        if (amount > 0){
            m_surf_fast().surface.insert(m_surf().surface.begin(), amount * m_surf().size[0], cell);
        } else {
            size_t ammont_to_erase = std::abs(amount);
            if (ammont_to_erase > m_surf_fast().size[1]){
                throw invalid_argument("Size must not be zero.");
            } else {
                m_surf_fast().surface.erase(m_surf().surface.end() - ammont_to_erase * m_surf().size[0], m_surf().surface.end());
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
            if (static_cast<size_t>(std::abs(amount)) > m_surf_fast().size[1]){
                throw invalid_argument("Size must not be zero.");
            }
            smaller = 0;
        }
        m_surf_fast().size[0] += amount;
        vector<c_cell> new_vec(m_surf_fast().size[0] * m_surf().size[1], cell);
        for (size_t y = 0; y < m_surf_fast().size[1] - smaller; y++){
            for (size_t x = 0; x < m_surf_fast().size[0] - smaller; x++){
                int old_idx = y * (m_surf_fast().size[0] - amount) + x;
                c_cell& ch = m_surf_fast().surface[old_idx];
                if (ch != cell){
                    int new_idx = y * m_surf_fast().size[0] + x + left_padding;
                    new_vec[new_idx] = ch;
                }
            }
        }
        m_surf_fast().surface.swap(new_vec);
    }
    m_surf_fast().m_dirty = true;
}

void Surface::draw_rect(std::array<int, 2> top_li, std::array<int, 2> bottom_ri, std::string_view str, std::array<int, 3> fg, std::array<int, 3> bg, int s){
    m_cheack_surf();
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

    size_t width = min(m_surf_fast().size[0], bottom_r[0]);
    size_t height = min(m_surf_fast().size[1], bottom_r[1]);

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
            int idx = y * m_surf_fast().size[0] + x;
            c_cell& cell = m_surf_fast().surface[idx];
            if (place_holder > 0){
                place_holder --;
                m_cells().set_multi_cell_idx(cell, place_holder_value); 
            }
            else if (str_idx < line.size()){
                int byte_width = core_utils::c_utf8_byte_len(line[str_idx]);
                std::string_view ch = line.substr(str_idx, byte_width);
                if (byte_width > 1){
                    place_holder = core_utils::c_utf8_char_width(ch) - 1;
                    c_multi_cell mc{
                        std::string(ch),
                        {-1, -1},
                        {-1, -1},
                        place_holder + 1
                    };
                    place_holder_value = m_cells().set_multi_cell(cell, mc);
                } else {
                    m_cells().set_ch(cell, ch);
                }
                str_idx += byte_width;
            } else {
                m_cells().set_ch(cell, ' ');
            }
            if (apply_fg) cell.fg = {static_cast<uint8_t>(fg[0]), static_cast<uint8_t>(fg[1]), static_cast<uint8_t>(fg[2]), 255};
            if (apply_bg) cell.bg = {static_cast<uint8_t>(bg[0]), static_cast<uint8_t>(bg[1]), static_cast<uint8_t>(bg[2]), 255};
            if (apply_s) cell.style = s;
        }
    }
    m_surf_fast().m_dirty = true;
}
void Surface::draw_multi_cell(std::array<int, 2> top_li, std::array<int, 2> bottom_ri, std::string_view str, int ammont, std::array<int, 2> cords, uint16_t flags){
    m_cheack_surf();
    std::array<size_t, 2> top_l {static_cast<size_t>(top_li[0]), static_cast<size_t>(top_li[1])};
    std::array<size_t, 2> bottom_r {static_cast<size_t>(bottom_ri[0]), static_cast<size_t>(bottom_ri[1])};
    size_t width = min(m_surf_fast().size[0], bottom_r[0]);
    size_t height = min(m_surf_fast().size[1], bottom_r[1]);
    c_multi_cell c{std::string(str), cords, {-1, -1}, ammont};
    int c_idx = -1;
    for (size_t y  = top_l[1]; y < height; y ++){
        for (size_t x  = top_l[0]; x < width; x ++){
            int idx = y * m_surf_fast().size[0] + x;
            c_cell& cell = m_surf_fast().surface[idx];
            cell.flags |= flags;
            if (c_idx == -1){
                c_idx = m_cells().set_multi_cell(cell, c);
            } else {
                m_cells().set_multi_cell_idx(cell, c_idx);
            }
        }
    }
}
Cell& Surface::operator[](int x) {
    m_cell.set_internal_surf_idx(x);
    return m_cell; 
}
