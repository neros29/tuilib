#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include <functional>
#include <deque>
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

    struct c_multy_cell {
        std::string data;
        std::array<int, 2> cords {0, 0};
        std::array<int, 2> surf_offset {0, 0};
        int count = 0;
        bool operator ==(const c_multy_cell& c) const{
            return data == c.data && cords == c.cords && count == c.count;
        }
        bool operator !=(const c_multy_cell& c) const{
            return !operator==(c);
        }
    };

    class c_cells{
        private:
            std::vector<std::string> m_long_strings {"Nothing is here."}; // put one element in the array since a index of 0 is a empty ch.
            std::vector<c_multy_cell> m_multy_cells {c_multy_cell()}; // put one element in the array since a index of 0 is a empty ch.
        public:
        std::string get_ch(const c_cell& cell) const;
        bool is_space(const c_cell& cell) const;
        void set_ch(c_cell& cell, std::string_view data);
        void set_ch(c_cell& cell, char ch);

        int set_multy_cell(c_cell& cell, c_multy_cell mc);
        void set_multy_cell_idx(c_cell& cell, int idx);
        c_multy_cell& get_multy_cell(const c_cell& cell);
        bool is_multy_cel(const c_cell& cell) const;
    };

    class c_surfaces;

    struct c_settings {
        drivers::driver* driver;
        c_surfaces* surfaces;
        c_cells* cells;
        uint16_t engine_flags;
        c_settings(drivers::driver& d, c_surfaces& s, c_cells& c, uint16_t ef): driver(&d), surfaces(&s), cells(&c), engine_flags(ef){}
        c_settings(const c_settings& other)
            : driver(other.driver),
            surfaces(other.surfaces),
            cells(other.cells),
            engine_flags(other.engine_flags)
        {}
        c_settings& operator=(c_settings& c){
            if (this != &c){
                driver = c.driver;
                surfaces = c.surfaces;
                cells = c.cells;
                engine_flags = c.engine_flags;
            }
            return *this;
        }
    };

    struct c_surface {
        int id;
        c_settings& settings;
        std::vector<c_cell> surface;
        std::function<bool(Event)> inputFunc {nullptr};
        int z{0};
        bool m_dirty = true;
        std::array<size_t, 2> size;
        std::array<int, 2> offset;

        std::array<int, 2> mouse_cords = {-1, -1};
        bool visable = true;
        std::string defulat_ch = {" "};

        c_surface(c_settings& i_settings, std::array<size_t, 2> i_size, std::string i_ch, int i_z, std::array<int, 2> i_offset, int i_id): id(i_id), settings(i_settings), z(i_z), size(i_size), offset(i_offset){
            defulat_ch = i_ch;
            c_cell cell;
            settings.cells->set_ch(cell, i_ch);
            surface.assign(size[0]*size[1], cell);
        }
        c_surface(const c_surface& other)
                : id(other.id),
                settings(other.settings),
                surface(other.surface),
                inputFunc(other.inputFunc),
                z(other.z),
                m_dirty(other.m_dirty),
                size(other.size),
                offset(other.offset),
                mouse_cords(other.mouse_cords),
                defulat_ch(other.defulat_ch)
            {}
        c_surface& operator=(c_surface& c){
            if (this != &c){
                id = c.id;
                settings = c.settings;
                surface = c.surface;
                inputFunc = c.inputFunc;
                z = c.z;
                m_dirty = c.m_dirty;
                size = c.size;
                offset = c.offset;
                mouse_cords = c.mouse_cords;
                defulat_ch = c.defulat_ch;
            }
            return *this;
        }
        c_cell& operator[](size_t x);
        const c_cell& operator[](size_t x) const;
        bool operator==(const c_surface& surf) const;
        bool cheakDirty();
    };

    class c_surfaces {
    private:
        std::deque<core::c_surface> m_surfaces;
        std::vector<c_surface*> m_sortedSurfaces;
        int m_nextId {0};
    public:
         class SurfaceIterator {
            public:
                using iterator_category = std::forward_iterator_tag;
                using value_type = c_surface&;
                using difference_type = std::ptrdiff_t;
                using pointer = c_surface**;
                using reference = c_surface&;

                SurfaceIterator(std::vector<c_surface*>::iterator it) : m_it(it) {}

                reference operator*() const { return *(*m_it); }
                c_surface* operator->() const { return *m_it; }

                SurfaceIterator& operator++() { ++m_it; return *this; }
                SurfaceIterator operator++(int) { SurfaceIterator tmp = *this; ++(*this); return tmp; }
                bool operator==(const SurfaceIterator& other) const { return m_it == other.m_it; }
                bool operator!=(const SurfaceIterator& other) const { return m_it != other.m_it; }

            private:
                std::vector<c_surface*>::iterator m_it;
            };
        c_surface& add(c_settings& settings, std::array<size_t, 2> size, std::string ch, int z, std::array<int, 2> offset);
        void sort();
        size_t size();
        SurfaceIterator begin();
        SurfaceIterator end();
    };

    struct c_events{
        std::array<int, 2> mouse_cords = {-1, -1};
        std::vector<Event>& events;
        std::array<int, 2> focus = {-1, -1};
    };
    
}
