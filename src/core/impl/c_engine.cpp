#include <array>
#include <cstddef>
#include <vector>
#include <bitset>
#include "../core.h"
#include "../core_types.h"
#include "../utils/logging.h"
#include "../utils/utils.h"
#include "../../drivers/drivers.h"
#include "../../../include/tuilib_types.h"

using namespace std;
using namespace core;
core::c_surface_ptr c_engine::add_surface(std::array<size_t, 2> size, std::array<int, 2> offset, int z){
    if (z == -1){
        z = m_index;
    }
    c_surface_ptr surf = m_surfaces.add(size, offset, z);
    m_index ++;
    return surf;
}

void c_engine::cleanup(){
    m_render.clear();
    df.cleanup();
    logger::debug("[c_engine] Clean up completed.");
}
void c_engine::set_rect(std::array<size_t, 2> size){
    std::array<int, 4> rect {0, 0, static_cast<int>(size[0]), static_cast<int>(size[1])};
    for (size_t i = 0; i < m_draw_rect.size(); i ++){
        if (m_rect_offset[i] < 0){
            m_draw_rect[i] = rect[i];
        } else {
            if (i < 2){
                m_draw_rect[i] = std::max(rect[i] + m_rect_offset[i], 0);
            } else {
                m_draw_rect[i] = std::min(rect[i] - (m_rect_offset[i] + m_rect_offset[i % 2]), rect[i]);
            }
        }
    }
}
void c_engine::render_tick(){
    bool isDirty = false;
    m_surfaces.sort();
    for (c_surface& surf: m_surfaces){
        if (surf.cheakDirty()){
            isDirty = true;
        }
    }
    if (isDirty){
        m_render.flip(m_draw_rect);
    }
    else{
        skipedFrames += 1;
    }
}
void c_engine::input_tick(int waitinput_ms){
    c_events results = m_inputp.wait_events(waitinput_ms);
    if (m_settings.driver.was_resize_func()){
        std::array<size_t, 2> new_size = m_settings.driver.get_size_func();
        set_rect(new_size);
        Event e;
        e.kind = Kind::Resize;
        e.text = "RESIZE";
        e.type = Type::Global;
        results.events.push_back(e);
    }
    m_evetBus.distribute(results);
}

array<size_t, 2> c_engine::get_screen_size(){
    return {static_cast<size_t>(m_draw_rect[2] - m_draw_rect[0]), static_cast<size_t>(m_draw_rect[3] - m_draw_rect[1])};
}

int c_engine::characters_rendered(){
    return m_render.charactersRenderd;
}
std::array<int, 2> c_engine::get_cursor_pos(){
    m_settings.driver.write_func("\x1b[6n");
    std::string response = m_settings.driver.poll_read_func(50);
    std::vector<uint16_t> values;
    std::bitset<24> seps;
    bool esc_found = false;
    int csi_start = -1;
    for (size_t i = 0; i < response.size(); i ++){
        char ch = response[i];
            if (ch == '\x1b'){
                esc_found = true;
            } else if (ch == '[' && esc_found){
                csi_start = i + 1;
            } else if (0x40 <= ch && ch <= 0x7E && csi_start != -1){
                int j = i + 1; // add one since substr and erase are inclusive
                std::array<char, 2> c_values = core_utils::parse_csi_data(std::string_view(response).substr(csi_start, j - csi_start), values, seps);
                if (c_values[1] == 'R' && values.size() == 2){
                    return {values[0], values[1]};
                }
                break;
            }
    }
    return {-1, -1};
}
void c_engine::set_draw_rect(std::array<int, 4> rect){
    std::array<size_t, 2> size = m_settings.driver.get_size_func();
    m_rect_offset = rect;
    set_rect(size);
}
c_engine::c_engine(std::string input_str, std::string ouput_str, std::array<int, 4> draw_rect, uint16_t engine_flags, uint16_t driver_flags):
    df(drivers::driver_contex{driver_flags, input_str, ouput_str}), 
    m_cells(),
    m_settings{df.build_context(),  m_surfaces, m_cells,  engine_flags},
    m_extern_settings(new c_settings{df.build_context(),  m_surfaces, m_cells,  engine_flags}),
    m_render(m_settings), 
    m_inputp(m_settings), 
    m_evetBus(m_settings), 
    m_rect_offset(draw_rect)
{
    std::array<size_t, 2> size = m_settings.driver.get_size_func();
    set_rect(size);
    logger::debug("[c_engine] Exiting Constructor.");
}
c_engine::~c_engine(){
    cleanup();
}
