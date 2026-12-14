#pragma once
#include <cstddef>
#include <string>
#include <array>
#include <inttypes.h>
#include <sys/ioctl.h>
#include "core_types.h"
#include "../drivers/drivers.h"
#include "input_parser/c_input_parser.h"
#include "render/c_render.h"

namespace core{
    class c_event_bus{
    private:
        c_settings& m_settings;
    public:
        c_event_bus(c_settings& settings);
        ~c_event_bus();
        void distribute(c_events& events);
    };

    class c_engine{
    private:
        core::c_surfaces m_surfaces;
        drivers::default_driver_factory df;
        core::c_cells m_cells;

        c_settings m_settings;
        bool m_isSurfaceSorted;
        void m_sortSurfaces();

        int m_index = 0;
        core::c_render m_render;
        core::c_input_parser m_inputp;
        core::c_event_bus m_evetBus;

        std::array<int, 4> m_draw_rect;
        std::array<int, 4> m_rect_offset;
        void set_rect(std::array<size_t, 2> size);

    public:
        int skipedFrames = 0;
        c_engine(std::string input_str, std::string ouput_str, std::array<int, 4> draw_rect, uint16_t engine_flags, uint16_t driver_flags);
        ~c_engine();

        int amontOfSurfaces(){
            return m_surfaces.size();
        }
        int amontOfCharacters(){
            return (m_draw_rect[2] - m_draw_rect[0]) * (m_draw_rect[3] - m_draw_rect[1]);
        }
        std::array<int, 2> get_cursor_pos();
        void set_draw_rect(std::array<int, 4> rect);
        void cleanup();
        c_surface& addSurface(std::array<size_t, 2> size, std::array<int, 2> offset, std::string ch = " ", int z = -1);
        void renderTick();
        void inputTick(int wait_input_ms = -1);
        std::array<size_t, 2> getScreenSize();
        int charactersRendered();
    };
}
