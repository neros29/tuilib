#include <array>
#include <cassert>
#include <cstddef>
#include <string>
#include <sys/types.h>
#include <unordered_map>
#include <vector>
#include <sys/ioctl.h>
#include <math.h>

#include "../c_render.h"
#include "../../utils/logging.h"
#include "../../utils/utils.h"
#include "../../../../include/tuilib_types.h"
#include "core/core_types.h"

using namespace core;
using namespace c_render_internals;

bool c_render_internals::cell_style_equal(const core::c_cell& cell1, const core::c_cell& cell2){
    if (cell1.bg != cell2.bg){
        return false;
    }
    if (cell1.fg != cell2.fg){
        return false;
    }
    if (cell1.style != cell2.style){
        return false;
    }
    return true;
}

void c_render_internals::genrate_ansi(c_settings& settings, const core::c_cell& cell, std::string& m_buffer){
    static std::string colors[256];
    if (colors[1].empty()){
        for (uint16_t i = 0; i <= 255; i++){
            core_utils::add_int(colors[i], i);
            colors[i].push_back(';');
        }
    }
    m_buffer.append("\x1b[0;");

    if (cell.fg[3] > 0 && !settings.cells->is_space(cell)){
        m_buffer.append("38;2;");
        m_buffer.append(colors[cell.fg[0]]);
        m_buffer.append(colors[cell.fg[1]]);
        m_buffer.append(colors[cell.fg[2]]);
    }
    if (cell.bg[3] > 0){
        m_buffer.append("48;2;");
        m_buffer.append(colors[cell.bg[0]]);
        m_buffer.append(colors[cell.bg[1]]);
        m_buffer.append(colors[cell.bg[2]]);
    }
    uint16_t style = cell.style;
    if (style != styles::NONE){
        if (style & styles::BOLD)          m_buffer.append("1;");
        if (style & styles::DIM)           m_buffer.append("2;");
        if (style & styles::ITALIC)        m_buffer.append("3;");
        if (style & styles::UNDERLINE)     m_buffer.append("4;");
        if (style & styles::BLINKING)      m_buffer.append("5;");
        if (style & styles::INVERSE)       m_buffer.append("7;");
        if (style & styles::HIDDEN)        m_buffer.append("8;");
        if (style & styles::STRIKETHROUGH) m_buffer.append("9;");
    }
    m_buffer[m_buffer.size() - 1] = 'm'; // over write trailing semicolon to avoid parsing problems in some terminals.
    if (cell.ch != 0 && cell.fg[3] > 0){
        m_buffer.append(settings.cells->get_ch(cell));
    } else{
        m_buffer += " ";
    }
}
void c_render_internals::render(c_settings& settings, std::array<size_t, 2> size, std::vector<c_cell>& screen, std::unordered_map<uint32_t, int>& multy_cell_count, std::unordered_map<uint32_t, std::array<uint8_t, 4>>& multy_cell_color){
    multy_cell_count.clear();
    for (size_t y = 0; y < size[1]; y ++){
        size_t y_offset = y * size[0];
        for (size_t x = 0; x < size[0]; x ++){
            size_t i = y_offset + x;
            c_cell& newCell = screen[i];
            newCell.clear();
            for (c_surface& surf: *settings.surfaces){ // surfs is sorted from highest z to lowest z
                int r_x = x - surf.offset[0];
                int r_y = y - surf.offset[1];
                if (r_x >= 0 && r_y >= 0){
                    if (static_cast<size_t>(r_x) < surf.size[0] && static_cast<size_t>(r_y) < surf.size[1]){
                        size_t index = surf.size[0] * r_y + r_x;
                        const c_cell& currentCell = surf[index];
                        if (newCell.ch == 0 && currentCell.ch != 0 && !settings.cells->is_space(currentCell)){
                            newCell.ch = currentCell.ch;
                            newCell.style = currentCell.style;
                            newCell.flags = currentCell.flags;
                            if (newCell.fg[3] > 0){
                                newCell.fg = core_utils::c_blend_colors(newCell.fg, currentCell.fg); 
                            } else {
                                newCell.fg = currentCell.fg;
                            }
                        }
                        if (newCell.bg[3] > 0){
                            newCell.bg = core_utils::c_blend_colors(newCell.bg, currentCell.bg);
                        } else {
                            newCell.bg = currentCell.bg;
                        }

                        if (newCell.fg[3] > 0){
                            newCell.fg = core_utils::c_blend_colors(newCell.fg, currentCell.bg); 
                        } else {
                            newCell.fg = currentCell.bg;
                        }

                        if (newCell.bg[3] >= 255){
                            break;
                        }
                    }
                }
            }
            if (settings.cells->is_multy_cel(newCell)){
                if (multy_cell_count.find(newCell.ch) != multy_cell_count.end() && multy_cell_color[newCell.ch] == newCell.bg){
                    multy_cell_count[newCell.ch] += 1;
                } else {
                    multy_cell_count[newCell.ch] = 1; // one indexed.
                    multy_cell_color[newCell.ch] = newCell.bg;
                }
            }
        }
    }
}
void c_render::m_setup_frame(){
    m_buff.clear();
    m_buff.append("\x1b[?25l");
    m_lastcell = core::c_cell();
}
void c_render::m_end_frame(int x, int y){
    m_buff.append("\x1b[0m");
    if (curser_on){
        m_buff.append("\x1b[?25h");
    }
    move_cursor(x, y);
    charactersRenderd += m_buff.size();
    m_settings.driver->write_func(m_buff);
}

void c_render::m_draw(int x, int y, const core::c_cell& cell){
        if (cell.flags & ::flags::PLACEHOLDER){
            m_cursor_loc[0] = -2;
            return;
        }
        if (!(m_cursor_loc[0] + 1 == x && m_cursor_loc[1] == y)){ 
            move_cursor(x, y);
        }
        else {
            m_cursor_loc[0] += 1;
        }
        if (cell_style_equal(cell, m_lastcell)){
            if (cell.ch != 0){
                m_buff.append(m_settings.cells->get_ch(cell));
            } else {
                m_buff.append(" ");
            }
        } else{
            genrate_ansi(m_settings, cell, m_buff);
            m_lastcell = cell; 
        }
}
void c_render::move_cursor(int x, int y){
    m_buff.append("\x1b[");
    core_utils::add_int(m_buff, y + 1);
    m_buff.append(";");
    core_utils::add_int(m_buff, x + 1);
    m_buff.append("H");
    m_cursor_loc = {x, y};
}
void c_render::m_initScreen(std::array<int, 4> rect){
    std::array<int, 2> new_offset = {rect[0], rect[1]};
    std::array<size_t, 2> new_size = {static_cast<size_t>(rect[2]), static_cast<size_t>(rect[3])};

    if (rect != m_draw_rect){
        c_cell cell;
        m_settings.cells->set_ch(cell, m_defaultCh);
        m_draw_rect = rect;
        m_size = {new_size[0] - new_offset[0], new_size[1] - new_offset[1]};
        m_screen.assign(m_size[0] * m_size[1], cell);
        m_lastScreen.assign(m_size[0] * m_size[1], cell);
        m_dirty = true;
    }
}
void c_render::clear(){
    c_cell cell;
    m_settings.cells->set_ch(cell, m_defaultCh);
    m_screen.assign(m_size[0] * m_size[1], cell);
    for (size_t i = 0; i < m_screen.size(); i++){
        int y = i / m_size[0] + m_draw_rect[1];
        int x = i % m_size[0] + m_draw_rect[0];
        m_draw(x, y, m_screen[i]);
    } 
    m_end_frame(m_draw_rect[0], m_draw_rect[1]);
}

void c_render::flip(std::array<int, 4> rect){
    m_initScreen(rect);
    render(m_settings, m_size, m_screen, m_multy_cell_count, m_multy_cell_color);
    m_setup_frame();
    c_cell empty_cell;
    m_settings.cells->set_ch(empty_cell, m_defaultCh);
    for (size_t i = 0; i < m_screen.size(); i++){
        int y = i / m_size[0] + m_draw_rect[1];
        int x = i % m_size[0] + m_draw_rect[0];
        if (m_screen[i] != m_lastScreen[i] || m_dirty || m_settings.cells->is_multy_cel(m_screen[i])){
            if (m_settings.cells->is_multy_cel(m_screen[i])){ // Don't render anything if it's a place holder cell.
                if (m_settings.cells->is_multy_cel(m_screen[i])){
                    c_multy_cell& c = m_settings.cells->get_multy_cell(m_screen[i]);
                    int total = m_multy_cell_count[m_screen[i].ch];
                    if ( total == -1){
                        continue;
                    } 
                    else {
                        empty_cell.bg = m_screen[i].bg;
                        empty_cell.fg = m_screen[i].fg;
                        empty_cell.style = m_screen[i].style;
                        empty_cell.flags = m_screen[i].flags;
                        if (total >= c.count){
                            m_settings.cells->set_ch(empty_cell, c.data);
                            m_multy_cell_count[m_screen[i].ch] = -1;
                        } else {
                            m_settings.cells->set_ch(empty_cell, " ");
                        }
                        if (c.cords[0] == -1){
                            m_draw(x, y, empty_cell);
                        } else {
                            m_draw(c.cords[0], c.cords[1], empty_cell);
                        }
                    }
                }
            } 
            else {
                m_draw(x, y, m_screen[i]);
            }
        } 
    }
    m_lastScreen.swap(m_screen);
    m_dirty = false;
    m_end_frame(m_draw_rect[0], m_draw_rect[1]);
}
c_render::c_render(c_settings& settings): m_settings(settings){
    logger::debug("[c_render] Exiting Constructor.");
}

