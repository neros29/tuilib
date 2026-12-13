#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <functional>
#include <deque>
#include <inttypes.h>
#include <variant>
#include "../../include/tuilib_types.h"
#include "../drivers/drivers.h"

namespace core {
    namespace flags {
        constexpr uint16_t PLACEHOLDER = 1 << 0;

        constexpr uint32_t STYLE_MASK = 0x0000FFFF; // Bits 0-15 are 1, others are 0
        constexpr uint32_t SYSTEM_MASK = 0xFFFF0000; // Bits 16-31 are 1, others are 0
        // The Shifts: used to move values into their designated slots
        constexpr int STYLE_SHIFT = 0;
        constexpr int SYSTEM_SHIFT = 16;
    }


    struct c_cell {
        uint64_t m_fg {0};
        uint64_t m_bg {0};

        uint8_t m_bg_a {0};
        uint8_t m_fg_a {0};
        std::variant<std::monostate, std::array<char, 8>, std::string*> m_ch;
        uint32_t m_flags = styles::NONE;
    public:
        c_cell(){}
        c_cell(std::array<uint8_t, 4> bg, std::array<uint8_t, 4> fg, std::string ch, uint16_t styles, uint16_t flags){
            set_bg(bg[0], bg[1], bg[2], bg[3]);
            set_fg(fg[0], fg[1], fg[2], fg[3]);
            set_ch(ch);
            set_flags(flags);
            set_style(styles);
        }
        // setFg
        void set_fg(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 255);
        void set_ifg(uint64_t value);
        // setBg
        void set_bg(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 255);
        void set_ibg(uint64_t value);

        void set_ch(std::string_view chi);
        void set_ch(char chi);

        void set_style(uint16_t flag);

        void set_ifga(uint8_t a);
        void set_ibga(uint8_t a);

        void or_style(uint16_t flag);
        uint16_t get_style() const;

        void set_flags(uint16_t flag);
        void or_flags(uint16_t flag);

        uint16_t get_flags() const;

        bool is_def(std::string_view value) const;
        //set ch
        
        std::string get_ch() const;

        std::array<uint8_t, 3> get_fg() const;
        uint64_t get_ifg() const;

        std::array<uint8_t, 3> get_bg() const;
        uint64_t get_ibg() const;

        uint8_t get_ifga() const;
        uint8_t get_ibga() const;

        void clear();

        // operators
        bool operator == (const c_cell& ch) const;
        bool operator != (const c_cell& ch) const;
    };

    class c_surface {
    public:
        int id;
        std::vector<c_cell> surface;
        std::vector<c_cell> m_old;
        std::function<bool(Event)> inputFunc {nullptr};
        int z{0};
        bool m_dirty = true;
        std::array<size_t, 2> size;
        std::array<int, 2> offset;

        std::array<int, 2> mouse_cords = {-1, -1};

        std::string defulat_ch = {" "};

        std::unordered_map<std::string, bool> events;
        std::vector<std::string> keys;

        c_surface(std::array<size_t, 2> i_size, std::string i_ch, int i_z, std::array<int, 2> i_offset, int i_id);
        c_surface(std::array<size_t, 2> i_size, std::string i_ch, int i_z, std::array<int, 2> i_offset);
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
        c_surface* add(std::array<size_t, 2> size, std::string ch, int z, std::array<int, 2> offset);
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
    
    struct c_settings {
        drivers::driver& driver;
        c_surfaces& surfaces;
        uint16_t engine_flags;
    };
}
