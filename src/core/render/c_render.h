#include <vector>
#include <string>
#include "../core_types.h"

namespace c_render_internals {
    bool cell_style_equal(const core::c_cell& cell1, const core::c_cell& cell2);
    void genrate_ansi(core::c_settings& settings, const core::c_cell& cell, std::string& m_buffer);
    void render(core::c_settings& settings, std::array<size_t, 2> size, std::vector<core::c_cell>& screen, std::unordered_map<uint32_t, int>& multy_cell_count, std::unordered_map<uint32_t, std::array<uint8_t, 4>>& multy_cell_color);
}
namespace core {
    class c_render {
    private:
        c_settings& m_settings;
        std::vector<c_cell> m_screen;
        std::vector<c_cell> m_lastScreen;
        std::unordered_map<uint32_t, int> m_multy_cell_count;
        std::unordered_map<uint32_t, std::array<uint8_t, 4>> m_multy_cell_color;
        std::array<int, 4> m_draw_rect;
        std::array<size_t, 2> m_size;
        std::string m_defaultCh {" "};
        std::string m_buff;

        c_cell m_lastcell;
        bool m_dirty {true};

        std::array<int, 2> m_cursor_loc = {-2, -2};

        void m_initScreen(std::array<int, 4> rect);
        void m_draw(int x, int y, const core::c_cell& cell);
        void m_setup_frame();
        void m_end_frame(int x, int y);

    public:
        bool curser_on {true};
        int charactersRenderd = 0;
        c_render(c_settings& settings);
        void flip(std::array<int, 4> rect);
        void clear();
        void move_cursor(int x, int y);
    };
}
