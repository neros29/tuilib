#include "../core.h"
#include <vector>

using namespace std;
using namespace core;

c_event_bus::c_event_bus(c_settings& settings): m_settings(settings){}
c_event_bus::~c_event_bus(){}


void c_event_bus::distribute(std::vector<Event>& events){
    for (Event e: events){
        for (c_surface& surf : m_settings.surfaces){
            if (surf.inputFunc == nullptr){
                continue;
            }
            if (surf.inputFunc(e) && e.kind != Kind::Resize){
                break;
            }
        }
    }
}
