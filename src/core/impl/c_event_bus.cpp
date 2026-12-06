#include "../core.h"
#include "../../../include/tuilib_types.h"

using namespace std;
using namespace core;

c_event_bus::c_event_bus(c_settings& settings): m_settings(settings){}
c_event_bus::~c_event_bus(){}


void c_event_bus::distribute(c_events& events){
    for (Event e: events.events){
        for (c_surface& surf : m_settings.surfaces){
            e.mouse_cords = {events.mouse_cords[0] - surf.offset[0], events.mouse_cords[1] - surf.offset[1]};
            surf.mouse_cords = {events.mouse_cords[0] - surf.offset[0], events.mouse_cords[1] - surf.offset[1]};
            if (surf.inputFunc == nullptr){
                continue;
            }
            if (surf.inputFunc(e) && e.type != Type::Global){
                break;
            }
        }
    }
}
