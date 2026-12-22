#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include <functional>
#include <deque>
#include <memory>
#include <inttypes.h>
#include "../../include/tuilib_types.h"
#include "../drivers/drivers.h"

namespace core {
    namespace flags {
        constexpr uint16_t LONG_STR = 1 << 0;
    }

    struct c_cell { // keep c_cell at 16 bytes so it's a factor of 64.
        std::array<uint8_t, 4> fg{0, 0, 0, 0};
        std::array<uint8_t, 4> bg{0, 0, 0, 0};

        uint32_t ch {0};
        uint16_t flags {0};
        uint16_t style {0};

        void clear();
        bool operator ==(const c_cell& chi) const;
        bool operator !=(const c_cell& chi) const;
    };

    struct c_multi_cell {
        std::string data;
        std::array<int, 2> cords {0, 0};
        std::array<int, 2> surf_offset {0, 0};
        int count = 0;
        bool operator ==(const c_multi_cell& c) const{
            return data == c.data && cords == c.cords && count == c.count;
        }
        bool operator !=(const c_multi_cell& c) const{
            return !operator==(c);
        }
    };

    class c_cells{
        private:
            std::vector<std::string> m_long_strings {"Nothing is here."}; // put one element in the array since a index of 0 is a empty ch.
            std::vector<c_multi_cell> m_multi_cells {c_multi_cell()}; // put one element in the array since a index of 0 is a empty ch.
        public:
        std::string get_ch(const c_cell& cell) const;
        bool is_space(const c_cell& cell) const;
        void set_ch(c_cell& cell, std::string_view data);
        void set_ch(c_cell& cell, char ch);

        int set_multi_cell(c_cell& cell, c_multi_cell mc);
        void set_multi_cell_idx(c_cell& cell, int idx);
        c_multi_cell& get_multi_cell(const c_cell& cell);
        bool is_multi_cel(const c_cell& cell) const;
        void kill();
    };

    struct c_surface {
        size_t id;
        std::array<size_t, 2> size;
        std::array<int, 2> offset;
        int z{0};
        std::vector<c_cell> surface;

        std::function<bool(Event)> inputFunc {nullptr};

        bool m_dirty = true;

        std::array<int, 2> mouse_cords = {-1, -1};
        bool visable = true;

        c_surface(std::array<size_t, 2> i_size, size_t i_z, std::array<int, 2> i_offset, int i_id): id(i_id), size(i_size), offset(i_offset), z(i_z) {
            c_cell cell;
            surface.assign(size[0]*size[1], cell);
        }
        c_cell& operator[](size_t x);
        const c_cell& operator[](size_t x) const;
        bool operator==(const c_surface& surf) const;
        bool cheakDirty();
    };
    struct c_surface_ptr {
        size_t id;
        size_t index;
    };

    class c_surfaces {
    private:
        std::deque<core::c_surface> m_surfaces;
        std::vector<size_t> m_sorted_surfaces;
        std::vector<size_t> m_empty_slots;
        size_t m_next_id {1}; // initialize to 1 so that a deleted surface has a id of zero.
        void m_remove_at_index(size_t index);
    public:
        class SurfaceIterator {
            public:
                using iterator_category = std::forward_iterator_tag;
                using value_type =        c_surface;
                using difference_type =   std::ptrdiff_t;
                using pointer =           c_surface*;
                using reference =         c_surface&;

                SurfaceIterator(std::deque<core::c_surface>* data, std::vector<size_t>::iterator it) : m_it(it), m_data(data){}

                reference operator*() const { return (*m_data)[*m_it]; }
                pointer operator->() const { return &((*m_data)[*m_it]); }

                SurfaceIterator& operator++() { ++m_it; return *this; }
                SurfaceIterator operator++(int) { SurfaceIterator tmp = *this; ++(*this); return tmp; }
                bool operator==(const SurfaceIterator& other) const { return m_it == other.m_it; }
                bool operator!=(const SurfaceIterator& other) const { return m_it != other.m_it; }

            private:
                std::vector<size_t>::iterator m_it;
                std::deque<core::c_surface>* m_data;
        };
        core::c_surface& operator[] (const c_surface_ptr& ptr){
            return m_surfaces[ptr.index];
        }
        const core::c_surface& operator[] (const c_surface_ptr& ptr) const{
            return m_surfaces[ptr.index];
        }
        c_surface& at(const c_surface_ptr& ptr);
        const c_surface& at(const c_surface_ptr& ptr) const;
        bool is_valid(const c_surface_ptr& ptr) const{
            if (ptr.index < m_surfaces.size() && m_surfaces[ptr.index].id == ptr.id){
                return true;
            }
            return false;
        }
        void remove(const c_surface_ptr& ptr);
        void remove(size_t id);
        c_surface_ptr add(std::array<size_t, 2> size, std::array<int, 2> offset, int z);
        void sort();
        size_t size();
        void kill();
        SurfaceIterator begin();
        SurfaceIterator end();
    };
    struct c_settings {
        drivers::driver& driver;
        c_surfaces& surfaces;
        c_cells& cells;
        uint16_t engine_flags;
        c_settings(drivers::driver& d, c_surfaces& s, c_cells& c, uint16_t ef): driver(d), surfaces(s), cells(c), engine_flags(ef){}
    };
    struct c_surface_context {
        private:
            c_surface_ptr m_ptr;
            std::shared_ptr<c_surfaces> m_surfaces;
            std::shared_ptr<c_cells> m_cells;
        public:
            c_surface_context(c_surface_ptr ptr, std::shared_ptr<c_surfaces> surfaces, std::shared_ptr<c_cells> cells): m_ptr(ptr), m_surfaces(surfaces), m_cells(cells){
            }
            const c_cells& get_cells() const{
                return *m_cells;
            }
            c_cells& get_cells(){
                return *m_cells;
            }
            bool is_valid() const{
                return m_surfaces->is_valid(m_ptr);
            }
            const c_surface& get_surfs_safe() const {
                return m_surfaces->at(m_ptr);
            }
            c_surface& get_surfs_safe() {
                return m_surfaces->at(m_ptr);
            }
            void remove_self(){
                m_surfaces->remove(m_ptr);
            }
            const c_surface& get_surfs_direct() const{
                return (*m_surfaces)[m_ptr];
            }
            c_surface& get_surfs_direct(){
                return (*m_surfaces)[m_ptr];
            }
            const c_surface& operator*() const{
                return m_surfaces->at(m_ptr);
            }
            c_surface& operator*(){
                return m_surfaces->at(m_ptr);
            }
            const c_surface* operator->() const{
                return &m_surfaces->at(m_ptr);
            }
            c_surface* operator->(){
                return &m_surfaces->at(m_ptr);
            }
    };
    struct c_events{
        std::array<int, 2> mouse_cords = {-1, -1};
        std::vector<Event>& events;
        std::array<int, 2> focus = {-1, -1};
    };
    
}
