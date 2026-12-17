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
void c_render_internals::genrate_ansi(c_settings& settings, const core::c_cell& cell, core::c_cell& last_cell, std::string& m_buffer, context& cont){
    bool start = false;
    std::array<uint8_t, 4> debug_color {0, 0, 0, 0};
    if (last_cell.fg != cell.fg && !settings.cells->is_space(cell)){
        if (!start){
            m_buffer.append("\x1b[");
            start = true;
        }
        if (cell.fg[3] > 0){
            m_buffer.append("38;2;");
            m_buffer.append(cont.colors[cell.fg[0]]);
            m_buffer.append(cont.colors[cell.fg[1]]);
            m_buffer.append(cont.colors[cell.fg[2]]);
            debug_color[0] = 255;
        } else {
            debug_color[0] = 255;
            m_buffer.append("39;");
        }
        last_cell.fg = cell.fg;
    }
    if (last_cell.bg != cell.bg){
        if (!start){
            m_buffer.append("\x1b[");
            start = true;
        }
        if (cell.bg[3] > 0){
            m_buffer.append("48;2;");
            m_buffer.append(cont.colors[cell.bg[0]]);
            m_buffer.append(cont.colors[cell.bg[1]]);
            m_buffer.append(cont.colors[cell.bg[2]]);
        } else {
            m_buffer.append("49;");
        }
        last_cell.bg = cell.bg;
    } 
    if (last_cell.style != cell.style){
        if (!start){
            m_buffer.append("\x1b[");
            start = true;
        }
        uint16_t negative_style = (cell.style ^ last_cell.style) & ~cell.style;
        m_buffer.append(cont.negative_styles[negative_style]);
        uint16_t style = (cell.style ^ last_cell.style) & cell.style;
        m_buffer.append(cont.styles[style]);

        last_cell.style = cell.style;
    }
    if (start){
        m_buffer[m_buffer.size() - 1] = 'm'; // over write trailing semicolon to avoid parsing problems in some terminals.
    }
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
                if (!surf.visable){
                    continue;
                }
                int r_x = x - surf.offset[0];
                int r_y = y - surf.offset[1];
                if (r_x < 0 || r_y < 0){
                    continue;
                }
                if (static_cast<size_t>(r_x) >= surf.size[0] || static_cast<size_t>(r_y) >= surf.size[1]){
                    continue;
                }
                size_t index = surf.size[0] * r_y + r_x;
                const c_cell& currentCell = surf[index];
                if ((currentCell.flags & ::flags::NO_ALPHA_BLEND) || (settings.engine_flags & ::engine_flags::NO_ALPHA_BLEND)){ 
                    if (newCell.bg[3] > 0){
                        break;
                    }
                    newCell = currentCell;
                    if (settings.cells->is_multy_cel(currentCell)){
                        c_multy_cell& c = settings.cells->get_multy_cell(currentCell);
                        c.surf_offset = surf.offset;
                    }
                    break;
                }
                if (newCell.ch == 0 && currentCell.ch != 0 && !settings.cells->is_space(currentCell)){
                    if (settings.cells->is_multy_cel(currentCell)){
                        c_multy_cell& c = settings.cells->get_multy_cell(currentCell);
                        c.surf_offset = surf.offset;
                    }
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
    if (!(m_cursor_loc[0] == x && m_cursor_loc[1] == y)){ 
        move_cursor(x, y);
    }
    if (!(cell.flags & ::flags::ZERO_WIDTH)){
        m_cursor_loc[0] += 1;
    }
    genrate_ansi(m_settings, cell, m_lastcell, m_buff, m_context);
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
            if (m_settings.cells->is_multy_cel(m_screen[i])){
                c_multy_cell& c = m_settings.cells->get_multy_cell(m_screen[i]);
                int total = m_multy_cell_count[m_screen[i].ch];
                empty_cell.clear();
                empty_cell.bg = m_screen[i].bg;
                empty_cell.fg = m_screen[i].fg;
                empty_cell.style = m_screen[i].style;
                empty_cell.flags = m_screen[i].flags;
                if ( total == -1){
                    if (m_screen[i].flags & ::flags::DRAW_OVER){
                        m_settings.cells->set_ch(empty_cell, " ");
                        empty_cell.flags &= ~::flags::ZERO_WIDTH;
                        m_draw(x, y, empty_cell);
                    }
                    continue;
                } 
                else {
                    if (total >= c.count){
                        m_settings.cells->set_ch(empty_cell, c.data);
                        m_multy_cell_count[m_screen[i].ch] = -1;
                    } 
                    else {
                        m_settings.cells->set_ch(empty_cell, " ");
                        empty_cell.flags &= ~::flags::ZERO_WIDTH;
                    }
                    if (c.cords[0] == -1){
                        m_draw(x, y, empty_cell);
                    } else {
                        m_draw(m_draw_rect[0] + c.cords[0] + c.surf_offset[0], m_draw_rect[1] +  c.cords[1] + c.surf_offset[1], empty_cell);
                    }
                    if (m_screen[i].flags & ::flags::ZERO_WIDTH){
                        m_settings.cells->set_ch(empty_cell, ' ');
                        empty_cell.flags &= ~::flags::ZERO_WIDTH;
                        m_draw(x, y, empty_cell);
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
static void genrate_colors(std::array<std::string, 256>& colors){
    for (uint16_t i = 0; i < 256; i++){
        core_utils::add_int(colors[i], i);
        colors[i].push_back(';');
    }
}
static void genrate_styles(std::array<std::string, 128>& styles){
    for (uint16_t i = 0; i < 128; i++){
        if (i & styles::BOLD)          styles[i].append("1;");
        if (i & styles::DIM)           styles[i].append("2;");
        if (i & styles::ITALIC)        styles[i].append("3;");
        if (i & styles::UNDERLINE)     styles[i].append("4;");
        if (i & styles::BLINKING)      styles[i].append("5;");
        if (i & styles::INVERSE)       styles[i].append("7;");
        if (i & styles::HIDDEN)        styles[i].append("8;");
        if (i & styles::STRIKETHROUGH) styles[i].append("9;");
    }
}
static void genrate_negative_styles(std::array<std::string, 128>& negative_styles){
    for (uint16_t i = 0; i < 128; i++){
        if (i & styles::BOLD)          negative_styles[i].append("22;");
        if (i & styles::DIM)           negative_styles[i].append("22;");
        if (i & styles::ITALIC)        negative_styles[i].append("23;");
        if (i & styles::UNDERLINE)     negative_styles[i].append("24;");
        if (i & styles::BLINKING)      negative_styles[i].append("25;");
        if (i & styles::INVERSE)       negative_styles[i].append("27;");
        if (i & styles::HIDDEN)        negative_styles[i].append("28;");
        if (i & styles::STRIKETHROUGH) negative_styles[i].append("29;");
    }
}
c_render::c_render(c_settings& settings): m_settings(settings){
    genrate_colors(m_context.colors);
    genrate_negative_styles(m_context.negative_styles);
    genrate_styles(m_context.styles);
    logger::debug("[c_render] Exiting Constructor.");
}

