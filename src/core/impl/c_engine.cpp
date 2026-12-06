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
c_engine::c_engine():
    m_evetBus(m_settings), 
    df(drivers::driver_contex{
        .setup_flag = drivers::setup_flags::STANDARD | drivers::setup_flags::APPLICATION | drivers::setup_flags::MOUSE_ALL_MOVEMENT,
        .input_path = "/dev/stdin",
        .ouput_path = "/dev/stdout",
    }), 
    m_render(m_settings), 
    m_inputp(m_settings), 
    m_settings {
        .driver = df.build_context(),
        .surfaces = m_surfaces,
    }
{
    logger::info("[API] Starting up");
    std::array<size_t, 2> size = m_settings.driver.get_size_func();
    m_draw_rect = {0, 0, static_cast<int>(size[0]), static_cast<int>(size[1])};
}
c_engine::~c_engine(){
    cleanup();
}

void c_engine::cleanup(){
    df.cleanup();
}
void c_engine::renderTick(){
    static bool isDirty;
    m_surfaces.sort();
    for (c_surface& surf: m_surfaces){// NOTE: I think this is currently doing nothing.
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
        m_draw_rect[2] = static_cast<int>(new_size[0]);
        m_draw_rect[3] = static_cast<int>(new_size[1]);
        results.events.push_back(Event {
                .kind = Kind::Resize,
                .text = "RESIZE", // nice to be able to see in debug screen.
                .type = Type::Global,
                });
    }
    m_evetBus.distribute(results);
}

array<size_t, 2> c_engine::getScreenSize(){
    return {static_cast<size_t>(m_draw_rect[2] - m_draw_rect[0]), static_cast<size_t>(m_draw_rect[3] - m_draw_rect[1])};
}

int c_engine::charactersRendered(){
    return m_render.charactersRenderd;
}
