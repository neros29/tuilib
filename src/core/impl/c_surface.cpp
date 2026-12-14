#include <vector>
#include <sys/ioctl.h>
#include "../core_types.h"
#include <cassert>

using namespace core;

bool c_surface::cheakDirty(){
    if (m_dirty){
        m_dirty = false;
        return true;
    }
    return false;
}
c_cell& c_surface::operator[](size_t x){
    return surface[x];
}
const c_cell& c_surface::operator[](size_t x) const{
    return surface[x];
}
bool c_surface::operator==(const c_surface& surf) const{
    bool result = true;
    if (z != surf.z){
        result = false;
    }
    if (surface != surf.surface){
        result = false;
    }
    if (offset != surf.offset){
        result = false;
    }
    if (size != surf.size){
        result = false;
    }
    return result;
}

