#include <array>
#include <cassert>
#include <cstddef>
#include <string>
#include <sys/types.h>
#include <vector>
#include <sys/ioctl.h>
#include <math.h>

#include "../core.h"
#include "../utils/logging.h"
#include "../utils/utils.h"

using namespace std;
using namespace core;

void c_render::m_initScreen(std::array<int, 4> rect){
    std::array<int, 2> new_offset = {rect[0], rect[1]};
    std::array<size_t, 2> new_size = {static_cast<size_t>(rect[2]), static_cast<size_t>(rect[3])};
    bool size_change {false};
    if (new_offset != m_offset){
        m_offset = new_offset;
        size_change = true;
    }
    if (new_size != m_size){
        m_size = new_size;
        size_change = true;
    }
    if (size_change){
        c_cell cell;
        cell.set_ch(m_defaultCh);
        m_screen.assign((m_size[0] - m_offset[0]) * (m_size[1] - m_offset[1]), cell);
        m_lastScreen.assign((m_size[0] - m_offset[0]) * (m_size[1] - m_offset[1]), cell);
        m_dirty = true;
    }
}

void c_render::m_render(){
    for (size_t y = 0; y < m_size[1]; y ++){
        size_t y_offset = y * m_size[0];
        for (size_t x = 0; x < m_size[0]; x ++){
            size_t i = y_offset + x;
            c_cell& newCell = m_screen[i];
            newCell.clear();
            for (c_surface& surf: m_settings.surfaces){ // m_sortIndex is from highest z to lowest z
                int r_x = x - surf.r_cords[0];
                int r_y = y - surf.r_cords[1];
                if (r_x < surf.size[0] && r_y < surf.size[1]){
                    if (r_x >= 0 && r_y >= 0){
                        int index = surf.size[0] * r_y + r_x;
                        const c_cell& currentCell = surf[index];

                        if (newCell.is_def("ch") && (!currentCell.is_def("ch")  && currentCell.get_ch() != m_defaultCh)){
                            newCell.set_ch(currentCell.get_ch());
                            newCell.set_style(currentCell.get_style());
                            newCell.set_flags(currentCell.get_flags());

                            newCell.set_ifg(core_utils::c_blend_colors(newCell.get_ifg(), currentCell.get_ifg(), newCell.get_ifga()));
                            newCell.set_ifga(core_utils::c_blend_alpha(newCell.get_ifga(), currentCell.get_ifga()));
                        } 
                        newCell.set_ibg(core_utils::c_blend_colors(newCell.get_ibg(), currentCell.get_ibg(), newCell.get_ibga()));
                        newCell.set_ibga(core_utils::c_blend_alpha(newCell.get_ibga(), currentCell.get_ibga()));

                        newCell.set_ifg(core_utils::c_blend_colors(newCell.get_ifg(), currentCell.get_ibg(), newCell.get_ifga()));
                        newCell.set_ifga(core_utils::c_blend_alpha(newCell.get_ifga(), currentCell.get_ibga()));

                        if (newCell.get_ibga() >= 255){
                            break;
                        }
                    }
                }
            }
        }
    }
}


void c_render::flip(std::array<int, 4> rect){
    m_initScreen(rect);
    m_render();
    m_driver.d_startFrame();
    c_cell empty_cell;
    empty_cell.set_ch(" ");
    for (int i = 0; i < m_screen.size(); i++){
        int y = i / m_size[0];
        int x = i % m_size[0];
        if (m_screen[i] != m_lastScreen[i] || m_dirty){
            if (m_screen[i].get_flags() & core::flags::PLACEHOLDER){ // Don't render anything if it's a place holder cell. Please find a better way to do this very soon.
                int last = i - 1; 
                if (last < 0){ // Make sure that last is not negative.
                    continue;
                }
                int ly = last / m_size[0];
                int lx = last % m_size[0]; 
                empty_cell.set_ibg(m_screen[i].get_ibg());
                empty_cell.set_ifg(m_screen[i].get_ifg());
                m_driver.d_draw(x, y, empty_cell); // clear PLACEHOLDER cell. This is stupid.
                m_driver.d_draw(lx, ly, m_screen[last]); // make sure to draw the previous cell to make sure and remove any old characters blocking the unicode in the place holder cell. This is stupid but haven't thought of a better answer.
                continue;
            }
            m_driver.d_draw(x, y, m_screen[i]);
            charactersRenderd++;
        } 
    }
    m_lastScreen.swap(m_screen);
    m_dirty = false;
    m_driver.d_endFrame();
}
c_render::c_render(c_settings& settings): m_settings(settings){
    logger::info("[Screen] Starting up");
}

