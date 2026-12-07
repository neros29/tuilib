#include "../core.h"
#include "../utils/logging.h"
#include "../../drivers/drivers.h"
#include "tuilib_types.h"
#include <array>
#include <cstddef>
#include <vector>

using namespace std;
using namespace core;
c_surface* c_engine::addSurface(array<size_t, 2> size,  array<int, 2> offset, string ch, int z){
    
    if (z == -1){
        z = m_index;
    }
    c_surface* surf = m_surfaces.add(size, ch, z, offset);
    m_index ++;
    return surf;
}
c_engine::c_engine(std::string input_str, std::string ouput_str, std::array<int, 4> draw_rect, uint16_t engine_flags, uint16_t driver_flags):
    df(drivers::driver_contex{driver_flags, input_str, ouput_str}), 
    m_settings {df.build_context(), m_surfaces, engine_flags},
    m_render(m_settings), 
    m_inputp(m_settings), 
    m_evetBus(m_settings), 
    m_rect_offset(draw_rect)
{
    logger::info("[ENGINE] Starting up");
    std::array<size_t, 2> size = m_settings.driver.get_size_func();
    set_rect(size);
}
c_engine::~c_engine(){
    cleanup();
}

void c_engine::cleanup(){
    df.cleanup();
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
void c_engine::renderTick(){
    bool isDirty;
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
void c_engine::inputTick(int waitinput_ms){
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

array<size_t, 2> c_engine::getScreenSize(){
    return {static_cast<size_t>(m_draw_rect[2] - m_draw_rect[0]), static_cast<size_t>(m_draw_rect[3] - m_draw_rect[1])};
}

int c_engine::charactersRendered(){
    return m_render.charactersRenderd;
}
