#include <array>
#include <cassert>
#include <cstddef>
#include <string>
#include <sys/types.h>
#include <vector>
#include <sys/ioctl.h>
#include <math.h>

#include "../c_render.h"
#include "../../utils/logging.h"
#include "../../utils/utils.h"

using namespace std;
using namespace core;
using namespace c_render_internals;

bool c_render_internals::cell_style_equal(const core::c_cell& cell1, const core::c_cell& cell2){
    if (cell1.get_ibg() != cell2.get_ibg()){
        return false;
    }
    if (cell1.get_ibga() != cell2.get_ibga()){
        return false;
    }
    if (cell1.get_ifg() != cell2.get_ifg()){
        return false;
    }
    if (cell1.get_ifga() != cell2.get_ifga()){
        return false;
    }
    if (cell1.get_style() != cell2.get_style()){
        return false;
    }
    return true;
}

void c_render_internals::genrate_ansi(const core::c_cell& ch, std::string& m_buffer){
    static std::string colors[256];
    if (colors[1].empty()){
        for (uint16_t i = 0; i <= 255; i++){
            core_utils::add_int(colors[i], i);
            colors[i].push_back(';');
        }
    }
    m_buffer.append("\x1b[0;");

    std::array<uint8_t, 3> fg = ch.get_fg();
    if (ch.get_ifga() > 0 && ch.get_ch() != " "){
        m_buffer.append("38;2;");
        m_buffer.append(colors[fg[0]]);
        m_buffer.append(colors[fg[1]]);
        m_buffer.append(colors[fg[2]]);
    }
    std::array<uint8_t, 3> bg = ch.get_bg();
    if (ch.get_ibga() > 0){
        m_buffer.append("48;2;");
        m_buffer.append(colors[bg[0]]);
        m_buffer.append(colors[bg[1]]);
        m_buffer.append(colors[bg[2]]);
    }
    uint16_t style = ch.get_style();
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
    if (!ch.is_def("ch") && ch.get_ifga() > 0){
        m_buffer.append(ch.get_ch());
    } else{
        m_buffer += " ";
    }
}
void c_render_internals::render(c_surfaces& surfs, std::array<size_t, 2> size, std::vector<c_cell>& screen){
    for (size_t y = 0; y < size[1]; y ++){
        size_t y_offset = y * size[0];
        for (size_t x = 0; x < size[0]; x ++){
            size_t i = y_offset + x;
            c_cell& newCell = screen[i];
            newCell.clear();
            for (c_surface& surf: surfs){ // surfs is sorted from highest z to lowest z
                int r_x = x - surf.offset[0];
                int r_y = y - surf.offset[1];
                if (r_x >= 0 && r_y >= 0){
                    if (static_cast<size_t>(r_x) < surf.size[0] && static_cast<size_t>(r_y) < surf.size[1]){
                        size_t index = surf.size[0] * r_y + r_x;
                        const c_cell& currentCell = surf[index];

                        if (newCell.is_def("ch") && (!currentCell.is_def("ch")  && currentCell.get_ch() != " ")){
                            newCell.set_ch(currentCell.get_ch());
                            newCell.set_style(currentCell.get_style());
                            newCell.set_flags(currentCell.get_flags());
                            if (!newCell.is_def("fg")){
                                newCell.set_ifg(core_utils::c_blend_colors(newCell.get_ifg(), currentCell.get_ifg(), newCell.get_ifga())); 
                                newCell.set_ifga(core_utils::c_blend_alpha(newCell.get_ifga(), currentCell.get_ifga()));
                            } else {
                                newCell.set_ifg(currentCell.get_ifg());
                                newCell.set_ifga(currentCell.get_ifga());
                            }
                        } 
                        if (!newCell.is_def("bg")){
                            newCell.set_ibg(core_utils::c_blend_colors(newCell.get_ibg(), currentCell.get_ibg(), newCell.get_ibga()));
                            newCell.set_ibga(core_utils::c_blend_alpha(newCell.get_ibga(), currentCell.get_ibga()));
                        } else {
                            newCell.set_ibg(currentCell.get_ibg());
                            newCell.set_ibga(currentCell.get_ibga());
                        }

                        if (!newCell.is_def("fg")){
                            newCell.set_ifg(core_utils::c_blend_colors(newCell.get_ifg(), currentCell.get_ibg(), newCell.get_ifga()));
                            newCell.set_ifga(core_utils::c_blend_alpha(newCell.get_ifga(), currentCell.get_ibga()));
                        } else {
                            newCell.set_ifg(currentCell.get_ibg());
                            newCell.set_ifga(currentCell.get_ibga());
                        }

                        if (newCell.get_ibga() >= 255){
                            break;
                        }
                    }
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
    m_settings.driver.write_func(m_buff);
}

void c_render::m_draw(int x, int y, const core::c_cell& cell){
        if (cell.get_flags() & core::flags::PLACEHOLDER){
            return;
        }
        if (!(m_cursor_loc[0] + 1 == x && m_cursor_loc[1] == y)){ 
            // this optimization only works for one extra character since it is never updating were the cursor is after a move. I however think there is a bug 
            // were when i do increment by one for each character drawn it leaves characters behind somehow.
            move_cursor(x, y);
        } 
        if (cell_style_equal(cell, m_lastcell)){
            m_buff.append(cell.get_ch());
        } else{
            genrate_ansi(cell, m_buff);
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
        cell.set_ch(m_defaultCh);
        m_draw_rect = rect;
        m_size = {new_size[0] - new_offset[0], new_size[1] - new_offset[1]};
        m_screen.assign(m_size[0] * m_size[1], cell);
        m_lastScreen.assign(m_size[0] * m_size[1], cell);
        m_dirty = true;
    }
}
void c_render::clear(){
    c_cell cell;
    cell.set_ch(' ');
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
    render(m_settings.surfaces, m_size, m_screen);
    m_setup_frame();
    c_cell empty_cell;
    empty_cell.set_ch(" ");
    for (size_t i = 0; i < m_screen.size(); i++){
        int y = i / m_size[0] + m_draw_rect[1];
        int x = i % m_size[0] + m_draw_rect[0];
        if (m_screen[i] != m_lastScreen[i] || m_dirty){
            if (m_screen[i].get_flags() & core::flags::PLACEHOLDER){ // Don't render anything if it's a place holder cell.
                int last = i - 1; 
                if (last < 0){ // Make sure that last is not negative.
                    continue;
                }
                int ly = last / m_size[0] + m_draw_rect[1];
                int lx = last % m_size[0] + m_draw_rect[0]; 
                empty_cell.set_ibg(m_screen[i].get_ibg());
                empty_cell.set_ibga(m_screen[i].get_ibga());
                empty_cell.set_ifg(m_screen[i].get_ifg());
                empty_cell.set_ifga(m_screen[i].get_ifga());
                m_draw(x, y, empty_cell); // clear PLACEHOLDER cell.
                m_draw(lx, ly, m_screen[last]); // make sure to draw the previous cell to make sure and remove any old characters blocking the unicode in the place holder cell.
                continue;
            }
            m_draw(x, y, m_screen[i]);
        } 
    }
    m_lastScreen.swap(m_screen);
    m_dirty = false;
    m_end_frame(m_draw_rect[0], m_draw_rect[1]);
}
c_render::c_render(c_settings& settings): m_settings(settings){
    logger::debug("[c_render] Exiting Constructor.");
}

