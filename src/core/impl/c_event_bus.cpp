#include "../core.h"
#include "../../drivers/drivers.h"
#include <vector>

using namespace std;
using namespace core;

c_event_bus::c_event_bus(drivers::d_input* driver, c_surfaces& surfs): m_inputDriver(driver), m_surfs(surfs){}
c_event_bus::~c_event_bus(){}


void c_event_bus::tick(int timeout_ms){
    std::vector<Event> events = m_inputDriver->d_getEvents(timeout_ms);
    for (Event e: events){
        for (c_surface& surf : m_surfs){
            if (surf.inputFunc == nullptr){
                continue;
            }
            if (surf.inputFunc(e)){
                break;
            }
        }
    }
}
