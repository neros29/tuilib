#include "drivers.h"
#include <fstream>

namespace drivers {
    class d_default_render : public drivers::d_render{
        std::ofstream m_file;
        std::array<size_t, 2> m_size;
        core::c_cell m_last_cell;
        std::array<int, 2> m_last_cords;
        std::string m_buffer;

        static bool cell_style_equal(const core::c_cell& cell1, const core::c_cell& cell2){
            if (cell1.get_ibg() != cell2.get_ibg()){
                return false;
            }
            if (cell1.get_ifg() != cell2.get_ifg()){
                return false;
            }
            if (cell1.get_style() != cell2.get_style()){
                return false;
            }
            return true;
        }

        void  m_genrate(const core::c_cell& ch){
            static std::string colors[256];
            if (colors[1].empty()){
                for (int i = 0; i <= 255; i++){
                    colors[i] = std::to_string(i) + ";";
                }
            }
            m_buffer.append("\x1b[0;");

            std::array<uint8_t, 3> fg = ch.get_fg();
            if (ch.get_ifga() > 0 && !ch.is_def("fg")){
                m_buffer.append("38;2;");
				m_buffer.append(colors[fg[0]]);
				m_buffer.append(colors[fg[1]]);
				m_buffer.append(colors[fg[2]]);
            }
            std::array<uint8_t, 3> bg = ch.get_bg();
            if (ch.get_ibga() > 0 && !ch.is_def("bg")){
                m_buffer.append("48;2;");
				m_buffer.append(colors[bg[0]]);
				m_buffer.append(colors[bg[1]]);
                m_buffer.append(colors[bg[2]]);
            }
            uint16_t style = ch.get_style();
            if (style != styles::NONE){
				if (style & styles::BOLD)          m_buffer.append("1;");
				if (style & styles::DIM)           m_buffer.append("2;");
				if (style & styles::ITALIC)        m_buffer.append("3;");
				if (style & styles::UNDERLINE)     m_buffer.append("4;");
				if (style & styles::BLINKING)      m_buffer.append("5;");
				if (style & styles::INVERSE)       m_buffer.append("7;");
				if (style & styles::HIDDEN)        m_buffer.append("8;");
				if (style & styles::STRIKETHROUGH) m_buffer.append("9;");
            }
            m_buffer[m_buffer.size() - 1] = 'm'; // over write trailing semicolon to avoid parsing problems in some terminals.
            if (!ch.is_def("ch") && ch.get_ifga() > 0){
                m_buffer.append(ch.get_ch());
            } else{
                m_buffer += " ";
            }
        }
    public:
        d_default_render(){
            m_file.open("/dev/tty");
        };
        ~d_default_render() override {
            m_file.close();
        };
        void d_draw(int x, int y, const core::c_cell& cell) override {
            if (cell.get_flags() & core::flags::PLACEHOLDER){
                return;
            }
            m_buffer.clear();
            if (!(m_last_cords[0] + 1 == x && m_last_cords[1] == y)){
                m_file << "\x1b[" << y  + 1<< ";" << x + 1 << "H"; // convert to terminals 1 indexed coordinates space.
            } 
            if (cell_style_equal(cell, m_last_cell)){
                m_file << cell.get_ch();
            } else{
                m_genrate(cell);
                m_last_cell = cell; 
                m_file << m_buffer;
            }
            m_last_cords = {x, y};
        };
        void d_startFrame() override {
            m_file << "\x1b[?25l";
            m_last_cell = core::c_cell();
        }
        void d_endFrame() override {
            m_file << "\x1b[0m";
            m_file <<"\x1b[?25h";
            m_file << "\x1b[" << m_size[1] + 1 << ";" << m_size[0] + 1 << "H";
            m_file.flush();
        }
        std::array<size_t, 2> d_getWinSize() override {
            struct winsize ws = {(struct winsize){0,0,0,0}};
            ioctl(0, TIOCGWINSZ, &ws);
            if (m_size[0] != ws.ws_col || m_size[1] != ws.ws_row){
                m_size[0] = ws.ws_col;
                m_size[1] = ws.ws_row;
                return m_size;
            }
            else {
                return m_size;
            }
        }
    };
}
