#include <cstddef>
#include <iterator>
#include <stdexcept>
#include <algorithm>
#include <string>
#include "../core_types.h"

using namespace core;

c_surface_ptr c_surfaces::add(std::array<size_t, 2> size, std::array<int, 2> offset, int z){
    size_t idx = 0;
    if (m_empty_slots.empty()){
        m_surfaces.emplace_back(size, z, offset, m_next_id);
        idx = m_surfaces.size() - 1;
    } else {
        idx = m_empty_slots.back();
        m_empty_slots.pop_back();
        m_surfaces[idx] = c_surface(size, z, offset, m_next_id);
    }
    m_sorted_surfaces.push_back(idx);
    return c_surface_ptr{m_next_id ++, idx};
}
void c_surfaces::remove(const c_surface_ptr& ptr){
    if (!is_valid(ptr)){
        throw std::out_of_range{"[c_surfaces] Surface pointer is invalid."};
    }
    m_remove_at_index(ptr.index);
}
void c_surfaces::remove(size_t id){
    auto surf_it = std::find_if(m_surfaces.begin(), m_surfaces.end(), [&](core::c_surface& surf){return surf.id == id;});
    if (surf_it == m_surfaces.end()){
        throw std::invalid_argument{"Id: " + std::to_string(id) + " dose not exist."};
    }
    size_t index = std::distance(m_surfaces.begin(), surf_it);
    m_remove_at_index(index);
}
void c_surfaces::m_remove_at_index(size_t index){
    auto it = std::find(m_sorted_surfaces.begin(), m_sorted_surfaces.end(), index);

    m_surfaces[*it].id = 0;
    m_empty_slots.push_back(*it);
    m_sorted_surfaces.erase(it);
}
void c_surfaces::sort(){
    std::sort(m_sorted_surfaces.begin(), m_sorted_surfaces.end(), 
        [this](const size_t a, const size_t b){
            return m_surfaces[a].z > m_surfaces[b].z;
        }
    );
}
const c_surface& c_surfaces::at(const c_surface_ptr& ptr) const{
    if (is_valid(ptr)){
        return m_surfaces[ptr.index];
    }
    throw std::out_of_range{"[c_surfaces] Surface pointer is invalid."};
}
c_surface& c_surfaces::at(const c_surface_ptr& ptr){
    if (is_valid(ptr)){
        return m_surfaces[ptr.index];
    }
    throw std::out_of_range{"[c_surfaces] Surface pointer is invalid."};
}
size_t c_surfaces::size(){
    return m_surfaces.size();
}
c_surfaces::SurfaceIterator c_surfaces::begin() {
    return SurfaceIterator(&m_surfaces, m_sorted_surfaces.begin());
}

c_surfaces::SurfaceIterator c_surfaces::end() {
    return SurfaceIterator(&m_surfaces, m_sorted_surfaces.end());
}
void c_surfaces::kill(){
    m_sorted_surfaces.clear();
    m_sorted_surfaces.shrink_to_fit();
    m_surfaces.clear();
    m_surfaces.shrink_to_fit();
    m_empty_slots.clear();
    m_empty_slots.shrink_to_fit();
}
