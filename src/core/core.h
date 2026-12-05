#pragma once
#include "../../include/tuilib_types.h"
#include "core_types.h"
#include "../drivers/d_default_render.h"
#include "drivers/drivers.h"
#include "input_parser/c_input_parser.h"
#include <cstddef>
#include <string>
#include <vector>
#include <array>
#include <inttypes.h>
#include <sys/ioctl.h>

namespace core{

    class c_render {
    private:
        drivers::d_default_render m_driver;
        c_settings& m_settings;
        std::vector<c_cell> m_screen;
        std::vector<c_cell> m_lastScreen;
        std::array<int, 4> m_draw_rect;
        std::array<size_t, 2> m_size;
        std::string m_defaultCh {" "};
        bool m_dirty {true};

        void m_initScreen(std::array<int, 4> rect);
        void m_render();

    public:
        int charactersRenderd = 0;
        c_render(c_settings& settings);
        void flip(std::array<int, 4> rect);
    };

    class c_event_bus{
    private:
        c_settings& m_settings;
    public:
        c_event_bus(c_settings& settings);
        ~c_event_bus();
        void distribute(std::vector<Event>& events);
    };

    class c_engine{
    private:
        core::c_surfaces m_surfaces;
        drivers::default_driver_factory df;

        c_settings m_settings;


        bool m_isSurfaceSorted;
        void m_sortSurfaces();

        int m_index = 0;
        core::c_render m_render;
        core::c_input_parser m_inputp;
        core::c_event_bus m_evetBus;

        std::array<int, 4> m_draw_rect;

    public:
        int skipedFrames = 0;
        c_engine();
        ~c_engine();

        int amontOfSurfaces(){
            return m_surfaces.size();
        }
        int amontOfCharacters(){
            return (m_draw_rect[2] - m_draw_rect[0]) * (m_draw_rect[3] - m_draw_rect[1]);
        }
        void cleanup();
        c_surface* addSurface(std::array<size_t, 2> size, std::array<int, 2> offset, std::string ch = " ", int z = -1);
        void renderTick();
        void inputTick(int wait_input_ms = -1);
        std::array<size_t, 2> getScreenSize();
        int charactersRendered();
    };
}
