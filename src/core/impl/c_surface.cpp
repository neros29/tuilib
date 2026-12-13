#include <string>
#include <vector>
#include <sys/ioctl.h>
#include "../core_types.h"
#include <cassert>

using namespace core;

c_surface::c_surface(std::array<size_t, 2> i_size, std::string i_ch, int i_z, std::array<int, 2> i_offset, int i_id): id(i_id),  z(i_z), size(i_size),  offset(i_offset){
    defulat_ch = i_ch;
    c_cell cell;
    cell.set_ch(i_ch);
    surface.assign(size[0]*size[1], cell);
}
c_surface::c_surface(std::array<size_t, 2> i_size, std::string i_ch, int i_z, std::array<int, 2> i_offset):z(i_z), size(i_size), offset(i_offset) {
    defulat_ch = i_ch;
    c_cell cell;
    cell.set_ch(i_ch);
    surface.assign(size[0]*size[1], cell);
}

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
