#include "../../include/tuilib.h"
#include "../core/utils/logging.h"
#include "../drivers/d_default_input.h"
#include "../drivers/d_default_render.h"
#include <thread>
#include <cstddef>

using namespace std;
using namespace core;
Surface TuiLib::addSurface(array<size_t, 2> size,  array<int, 2> offset, string ch, int z){
    
    if (z == -1){
        z = m_index;
    }
    c_surface* surf = m_surfaces.add(size, ch, z, offset);
    m_index ++;
    return Surface(surf);
}
TuiLib::TuiLib():m_screen(m_renderDriver), m_evetBus(m_inputDriver, m_surfaces), m_renderDriver(new drivers::d_default_render), m_inputDriver(new drivers::d_default_input){
    logger::info("[API] Starting up");
}
TuiLib::~TuiLib(){
    delete m_renderDriver;
    delete m_inputDriver;
}

void TuiLib::cleanup(){
    m_inputDriver->d_clean();
}
void TuiLib::update(int waitinput_ms){
    static bool isDirty;
    m_surfaces.sort();
    // isDirty = true;
    for (c_surface& surf: m_surfaces){
        if (surf.cheakDirty()){
            isDirty = true;
        }
    }
    if (isDirty){
        m_screen.flip(m_surfaces);
    }
    else{
        skipedFrames += 1;
    }
    m_evetBus.tick(waitinput_ms);
}

array<size_t, 2> TuiLib::getScreenSize(){
    return m_screen.getSize();
}

int TuiLib::charactersRendered(){
    return m_screen.charactersRenderd;
}
void TuiLib::Clock::tick() {
        auto now = clock::now();
        duration delta = now - last_frame_time;
        if (delta < target_delta) {
            std::this_thread::sleep_for(target_delta - delta * 1000);
        } 
        now = clock::now();
        delta = now - last_frame_time;
        double current_fps = 1.0 / delta.count();

        last_frame_time = now;
        if (first_frame) {
            smoothed_fps = current_fps;
            first_frame = false;
        } else {
            // The EWMA Magic
            smoothed_fps = (alpha * current_fps) + ((1.0 - alpha) * smoothed_fps);
        }
}
double TuiLib::Clock::get_fps() const {
    return smoothed_fps;
}
TuiLib::Clock::Clock(double target_fps, double smoothing_alpha) : last_frame_time(clock::now()), target_delta(1 / target_fps), alpha(smoothing_alpha){}
