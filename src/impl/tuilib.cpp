#include "../../include/tuilib.h"
#include "../core/utils/logging.h"
#include "../drivers/d_default_input.h"
#include "../drivers/d_default_render.h"
#include <chrono>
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
TuiLib::TuiLib():m_screen(m_renderDriver), m_evetBus(m_inputDriver, m_surfaces), m_renderDriver(new drivers::d_default_render), m_inputDriver(new drivers::d_default_input), alpha(0.01){
    logger::info("[API] Starting up");
}
TuiLib::~TuiLib(){
    cleanup();
    delete m_renderDriver;
    delete m_inputDriver;
}

void TuiLib::cleanup(){
    m_inputDriver->d_clean();
}
void TuiLib::renderTick(){
    static bool isDirty;
    m_surfaces.sort();
    for (c_surface& surf: m_surfaces){// NOTE: I think this is currently doing nothing.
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
}
void TuiLib::inputTick(int waitinput_ms){
    m_evetBus.tick(waitinput_ms);
}

array<size_t, 2> TuiLib::getScreenSize(){
    return m_screen.getSize();
}

int TuiLib::charactersRendered(){
    return m_screen.charactersRenderd;
}
