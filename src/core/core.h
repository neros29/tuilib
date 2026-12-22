#pragma once
#include <inttypes.h>
#include <sys/ioctl.h>
#include <memory>
#include <type_traits>
#include "core_types.h"
#include "render/c_render.h"
#include "input_parser/c_input_parser.h"
#include "event_bus/c_event_bus.h"
#include "utils/logging.h"
#include "utils/utils.h"

template<typename T, typename = void>
struct is_valid_driver_factory: std::false_type{};

template<typename T>
struct is_valid_driver_factory<T, std::void_t<
        decltype(std::declval<T>().build_driver()),
        decltype(std::declval<T>().cleanup())
    >> 
    : std::conjunction<
        std::is_same<decltype(std::declval<T>().build_driver()), drivers::driver&>,
        std::is_constructible<T, drivers::driver_context>
    > {};

namespace core{
    template <typename DRIVER_FACTORY>
    class c_engine{
        static_assert(is_valid_driver_factory<DRIVER_FACTORY>::value, "Error: incompatible driver factory. Driver factory must define function"
                "build_driver -> drivers::driver reference, cleanup -> void, and take a drivers::context in the constructor.");
    private:
        DRIVER_FACTORY df;
        std::shared_ptr<core::c_surfaces> m_surfaces;
        std::shared_ptr<core::c_cells> m_cells;

        std::shared_ptr<c_settings> m_settings;

        int m_index = 0;
        core::c_render m_render;
        core::c_input_parser m_inputp;
        core::c_event_bus m_event_bus;

        std::array<int, 4> m_draw_rect;
        std::array<int, 4> m_rect_offset;

        void set_rect(std::array<size_t, 2> size){
            std::array<int, 4> rect {0, 0, static_cast<int>(size[0]), static_cast<int>(size[1])};
            for (size_t i = 0; i < m_draw_rect.size(); i ++){
                if (m_rect_offset[i] < 0){
                    m_draw_rect[i] = rect[i];
                } else {
                    if (i < 2){
                        m_draw_rect[i] = std::max(rect[i] + m_rect_offset[i], 0);
                    } else {
                        m_draw_rect[i] = std::min(rect[i] - (m_rect_offset[i] + m_rect_offset[i % 2]), rect[i]);
                    }
                }
            }
        }

    public:
        int skipedFrames = 0;

        c_engine(std::string input_str, std::string ouput_str, std::array<int, 4> draw_rect, uint16_t engine_flags, uint16_t driver_flags):
            df(drivers::driver_context{driver_flags, input_str, ouput_str}), 
            m_surfaces(std::make_shared<c_surfaces>()),
            m_cells(std::make_shared<c_cells>()),
            m_settings(std::make_shared<c_settings>(df.build_driver(),  *m_surfaces, *m_cells,  engine_flags)),
            m_render(*m_settings), 
            m_inputp(*m_settings), 
            m_event_bus(*m_settings), 
            m_rect_offset(draw_rect)
        {
            std::array<size_t, 2> size = m_settings->driver.get_size_func();
            set_rect(size);
            logger::debug("[c_engine] Exiting Constructor.");
        }

        ~c_engine(){
            cleanup();
        }

        int amont_of_surfaces(){
            return m_surfaces->size();
        }
        int amont_of_characters(){
            return (m_draw_rect[2] - m_draw_rect[0]) * (m_draw_rect[3] - m_draw_rect[1]);
        }
        std::weak_ptr<c_settings> get_settings(){
            return m_settings;
        };
        std::array<int, 2> get_cursor_pos(){
            m_settings->driver.write_func("\x1b[6n");
            std::string response = m_settings->driver.poll_read_func(50);
            std::vector<uint16_t> values;
            std::bitset<24> seps;
            bool esc_found = false;
            int csi_start = -1;
            for (size_t i = 0; i < response.size(); i ++){
                char ch = response[i];
                    if (ch == '\x1b'){
                        esc_found = true;
                    } else if (ch == '[' && esc_found){
                        csi_start = i + 1;
                    } else if (0x40 <= ch && ch <= 0x7E && csi_start != -1){
                        int j = i + 1; // add one since substr and erase are inclusive
                        std::array<char, 2> c_values = core_utils::parse_csi_data(std::string_view(response).substr(csi_start, j - csi_start), values, seps);
                        if (c_values[1] == 'R' && values.size() == 2){
                            return {values[0], values[1]};
                        }
                        break;
                    }
            }
            return {-1, -1};
        }
        void set_draw_rect(std::array<int, 4> rect){
            std::array<size_t, 2> size = m_settings->driver.get_size_func();
            m_rect_offset = rect;
            set_rect(size);
        }
        void cleanup(){
            m_render.clear();
            m_surfaces->kill();
            m_cells->kill();
            df.cleanup();
        }
        core::c_surface_context add_surface(std::array<size_t, 2> size, std::array<int, 2> offset, int z = -1){
            if (z == -1){
                z = m_index;
            }
            c_surface_ptr surf = m_surfaces->add(size, offset, z);
            m_index ++;
            return core::c_surface_context{surf, m_surfaces, m_cells};
        }
        void render_tick(){
            bool isDirty = false;
            m_surfaces->sort();
            for (c_surface& surf: *m_surfaces){
                if (surf.cheakDirty()){
                    isDirty = true;
                }
            }
            if (isDirty){
                m_render.flip(m_draw_rect);
            }
            else{
                skipedFrames += 1;
            }
        }
        void input_tick(int wait_input_ms){
            c_events results = m_inputp.wait_events(wait_input_ms);
            if (m_settings->driver.was_resize_func()){
                std::array<size_t, 2> new_size = m_settings->driver.get_size_func();
                set_rect(new_size);
                Event e;
                e.kind = Kind::Resize;
                e.text = "RESIZE";
                e.type = Type::Global;
                results.events.push_back(e);
            }
            m_event_bus.distribute(results);
        }
        std::array<size_t, 2> get_screen_size(){
            return {static_cast<size_t>(m_draw_rect[2] - m_draw_rect[0]), static_cast<size_t>(m_draw_rect[3] - m_draw_rect[1])};
        }
        int characters_rendered(){
            return m_render.charactersRenderd;
        }
    };
}

