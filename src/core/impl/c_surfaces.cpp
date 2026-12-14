#include <string>
#include <algorithm>
#include "../core_types.h"

using namespace core;

c_surface& c_surfaces::add(c_settings& settings, std::array<size_t, 2> size, std::string ch, int z, std::array<int, 2> offset){
    m_surfaces.emplace_back(settings, size, ch, z, offset, m_nextId);
    m_nextId ++;
    c_surface* new_surf = &m_surfaces[m_surfaces.size()-1];
    m_sortedSurfaces.push_back(new_surf);
    return *new_surf;
}
void c_surfaces::sort(){
    std::sort(m_sortedSurfaces.begin(), m_sortedSurfaces.end(), 
        [](const c_surface* a, const c_surface* b){
        
            return a->z > b->z;
        }
    );
}
size_t c_surfaces::size(){
    return m_surfaces.size();
}
c_surfaces::SurfaceIterator c_surfaces::begin() {
    return m_sortedSurfaces.begin();
}

c_surfaces::SurfaceIterator c_surfaces::end() {
    return m_sortedSurfaces.end();
}
