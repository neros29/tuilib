#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <string>
#include <sys/types.h>
#include <vector>
#include <sys/ioctl.h>
#include <math.h>

#include "../tui.h"
#include "../utils/logging.h"
#include "../drivers.h"

using namespace std;
using namespace core;

static array<u_int8_t, 4> blendColors(const std::array<u_int8_t, 4>& src, const std::array<u_int8_t, 4>& dst) {
    if (src[3] == 0) return dst;
    if (src[3] == 255) return src;

    array<uint8_t, 4> result;
    //integer promotion
    uint32_t inv_alpha_src = 256 - src[3];
    uint32_t alpha_src = src[3];
    // Integer lerp.
    for (int i = 0; i < 3; i ++){
        result[i] = static_cast<uint8_t>((src[i] * alpha_src + dst[i] * inv_alpha_src) >> 8);
    }
    // accumulate alpha
    result[3] = static_cast<uint8_t>(((alpha_src << 8) + (dst[3] * inv_alpha_src)) >> 8);
    return result;
}


array<size_t, 2> Screen::getSize(){
    return m_size;
}

void Screen::m_initScreen(){
    c_cell cell;
    cell.set_ch(m_defaultCh);
    m_screen.assign(m_size[0] * m_size[1], cell);
    m_lastScreen.assign(m_size[0] * m_size[1], cell);
}

void Screen::m_render(c_surfaces& surfs){
    array<size_t, 2> new_size = m_driver->d_getWinSize();
    if (new_size != m_size){
        m_size = new_size;
        m_initScreen();
    }
    array<u_int8_t, 4> bg {0, 0, 0, 0}; // pre make these so we aren't allocating and destroying for every single cell. Probably not necessary.
    array<u_int8_t, 4> fg {0, 0, 0, 0};
    for (size_t y = 0; y < m_size[1]; y ++){
        size_t y_offset = y * m_size[0];
        for (size_t x = 0; x < m_size[0]; x ++){
            size_t i = y_offset + x;
            c_cell& newCell = m_screen[i];
            newCell.clear();
            for (c_surface& surf: surfs){ // m_sortIndex is from highest z to lowest z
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

                            fg = blendColors(newCell.get_fg(), currentCell.get_fg());
                            newCell.set_fg(fg[0], fg[1], fg[2], fg[3]);
                        } 
                        bg = blendColors(newCell.get_bg(), currentCell.get_bg());
                        newCell.set_bg(bg[0], bg[1], bg[2], bg[3]);

                        fg = blendColors(newCell.get_fg(), currentCell.get_bg());
                        newCell.set_fg(fg[0], fg[1], fg[2], fg[3]);

                        if (bg[3] >= 255){
                            break;
                        }
                    }
                }
            }
        }
    }
}


void Screen::flip(c_surfaces& surfs){
    m_render(surfs);
    m_driver->d_startFrame();
    c_cell empty_cell;
    empty_cell.set_ch(" ");
    for (int i = 0; i < m_screen.size(); i++){
        int y = i / m_size[0];
        int x = i % m_size[0];
        if (m_screen[i] != m_lastScreen[i]){
            if (m_screen[i].get_flags() & core::flags::PLACEHOLDER){ // Don't render anything if it's a place holder cell. Please find a better way to do this very soon.
                int last = i - 1; 
                if (last < 0){ // Make sure that last is not negative.
                    continue;
                }
                int ly = last / m_size[0];
                int lx = last % m_size[0]; 
                std::array<uint8_t, 4> bg = m_screen[i].get_bg();
                std::array<uint8_t, 4> fg = m_screen[i].get_fg();
                empty_cell.set_bg(bg[0], bg[1], bg[2]);
                empty_cell.set_fg(fg[0], fg[1], fg[2]);
                m_driver->d_draw(x, y, empty_cell); // clear PLACEHOLDER cell. This is stupid.
                m_driver->d_draw(lx, ly, m_screen[last]); // make sure to draw the previous cell to make sure and remove any old characters blocking the unicode in the place holder cell. This is stupid but haven't thought of a better answer.
                continue;
            }
            m_driver->d_draw(x, y, m_screen[i]);
            charactersRenderd++;
        } 
    }
    m_lastScreen.swap(m_screen);
    m_driver->d_endFrame();
}
Screen::Screen(drivers::d_screen* driver): m_driver(driver){
    logger::info("[Screen] Starting up");
    m_size = m_driver->d_getWinSize();
    m_initScreen();
}

