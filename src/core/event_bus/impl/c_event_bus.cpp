#include "../../../../include/tuilib_types.h"
#include "../c_event_bus.h"

using namespace std;
using namespace core;

c_event_bus::c_event_bus(c_settings& settings): m_settings(settings){}
c_event_bus::~c_event_bus(){}

// BUG: Since inputFunc is called with in the same loop that changes mouse cords, getting a different surfaces cords with in a callback input function can lead to wired behavior
void c_event_bus::distribute(c_events& events){
    for (Event e: events.events){
        bool ate = false;
        for (c_surface& surf : m_settings.surfaces){
            surf.mouse_cords = {events.mouse_cords[0] - surf.offset[0], events.mouse_cords[1] - surf.offset[1]};
            e.mouse_cords = surf.mouse_cords;
            if (!ate && surf.inputFunc != nullptr){ 
                if (surf.inputFunc(e) && e.type != Type::Global){ 
                    // set ate to true rather then break so that mouse cords are still distributed to all surfaces.
                    ate = true;
                }
            }
        }
    }
}
