#include <stdexcept>
#include <string>
#include <vector>
#include <sys/ioctl.h>
#include "../core_types.h"
#include <cassert>

using namespace std;
using namespace core;

c_surface::c_surface(array<size_t, 2> size, string ch, int z, array<int, 2> offset, int id): id(id),  z(z), size{size[0], size[1]},  offset{offset[0], offset[1]}{
    defulat_ch = ch;
    c_cell chr;
    chr.set_ch(ch);
    surface.assign(size[0]*size[1], chr);
}
c_surface::c_surface(array<size_t, 2> size, string ch, int z, array<int, 2> offset):z(z), size{size[0], size[1]}, offset{offset[0], offset[1]} {
    defulat_ch = ch;
    c_cell chr;
    chr.set_ch(ch);
    surface.assign(size[0]*size[1], chr);
}

bool c_surface::cheakDirty(){
    if (m_dirty){
        m_dirty = false;
        return true;
    }
    return false;
}

c_cell& c_surface::operator[](size_t x){
    // return surface.at(x); //TODO Make this back to normal [] operator for better performance
    return surface[x];
}
const c_cell& c_surface::operator[](size_t x) const{
    // return surface.at(x); //TODO Make this back to normal [] operator for better performance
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
