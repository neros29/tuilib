#pragma once
#include "../core/utils/logging.h"
#include <array>
#include <cstddef>
#include <functional>
#include <inttypes.h>
#include <string>
#include <fcntl.h>
#include <unistd.h>
#include <poll.h>
#include <termios.h>
#include <term.h>
#include <stdexcept>
#include <csignal>
#include <atomic>
#include <sys/ioctl.h>

namespace drivers {
    inline std::atomic<bool> resize {false};
    namespace setup_flags {
        constexpr uint16_t ALL = 0xffff;
        constexpr uint16_t APPLICATION = 1 << 0;
        constexpr uint16_t STANDARD = 0x1 << 1 ;
        constexpr uint16_t MOUSE_CLICKS_ONLY = 0x1 << 2 ;
        constexpr uint16_t MOUSE_ALL_MOVEMENT = 0x1 << 3 ;
        constexpr uint16_t KITTY_INPUT_1 = 0x1 << 4 ;
    }
    struct driver_contex {
        uint16_t setup_flag = setup_flags::STANDARD | setup_flags::APPLICATION;
        std::string input_path = "/dev/stdin";
        std::string ouput_path = "/dev/stdout";
    };

    enum class color_types : uint8_t {
        FULL = 0
    };
    struct driver_options {
        color_types color_type;
    };
    struct driver {
        std::function<std::string(void)> read_func;
        std::function<std::string(int timeout_ms)> poll_read_func;
        std::function<void(std::string_view)> write_func;
        std::function<bool(void)> was_resize_func;
        std::function<std::array<size_t, 2>(void)> get_size_func;
        driver_options driver_opts;
    };
    class default_driver_factory{
        struct termios m_old;

        std::string m_stdin_path;
        std::string m_stdout_path;

        int m_stdin_fd;
        int m_stdout_fd;

        driver context;
        driver_contex m_d_context;

        std::string m_poll_read(int timeout_ms){
            struct pollfd pfd = {m_stdin_fd, POLLIN, 0};
            int code = poll(&pfd, 1, timeout_ms);
            if (code == -1){
                if (errno == EINTR){
                    return "";
                } else {
                    logger::warn("Error: poll raised error " + std::to_string(errno) + ".");
                }
            }
            else if (code == 0){
                return "";
            }
            if (!(pfd.revents & POLLIN)){
                throw std::invalid_argument{"Error: poll raised error " + std::to_string(errno) + "."};
            } else {
                return m_read();
            }
        };

        std::string m_read(){
            char buff[1024];
            int buff_idx = read(m_stdin_fd, buff, 1024);
            if (buff_idx > 0){
                return std::string(buff, buff_idx);
            }
            return "";
        }
        static void sig_hand(int sig){
            drivers::resize = true;
        }
        void m_write(std::string_view data){
            write(m_stdout_fd, data.data(), data.size());
        }
        bool m_was_resize(){
            if (drivers::resize){
                drivers::resize = false;
                return true;
            }
            return false;
        }
        std::array<size_t, 2> m_get_size(){
            struct winsize ws = {(struct winsize){0,0,0,0}};
            ioctl(m_stdin_fd, TIOCGWINSZ, &ws);
            logger::debug("Size changed: " + std::to_string(ws.ws_col) + ", " + std::to_string(ws.ws_row));
            return {ws.ws_col, ws.ws_row};
        }


        static std::string m_getCap(const char* name){
                char* s = tigetstr(name);
                if (s == (char*)-1 || s == nullptr) return {};
                return std::string(s);
        }

        void m_setup() {
            tcgetattr(m_stdin_fd, &m_old);
            if (m_d_context.setup_flag & setup_flags::APPLICATION){
                m_write("\x1b[?1049h");
            }

            if (m_d_context.setup_flag & setup_flags::MOUSE_ALL_MOVEMENT) {
                m_write("\x1b[?1003h");
            }
            else if (m_d_context.setup_flag & setup_flags::MOUSE_CLICKS_ONLY){
                m_write("\x1b[?1000h");
            } 
            if (m_d_context.setup_flag & setup_flags::MOUSE_CLICKS_ONLY || m_d_context.setup_flag & setup_flags::MOUSE_ALL_MOVEMENT){
                m_write("\x1b[?1006h");
            }
            if (m_d_context.setup_flag & setup_flags::KITTY_INPUT_1){
                m_write("\x1b[>1u");
            }
            if (m_d_context.setup_flag & setup_flags::STANDARD){
                termios t = m_old;
                t.c_lflag &= ~(ICANON | ECHO | ISIG | IEXTEN );
                t.c_iflag &= ~(ICRNL | INLCR | IGNCR | IXON | ISTRIP | BRKINT | PARMRK | IGNBRK);
                t.c_cc[VMIN] = 1;
                t.c_cc[VTIME] = 0;
                tcsetattr(m_stdin_fd, TCSANOW, &t);
                // set to application cursor mode.
                int err = 0;
                if (setupterm(nullptr, m_stdout_fd, &err) != 0) {
                    logger::critical("[Input] error in setupterm " + std::to_string(err));
                    throw std::invalid_argument{"[Input] error in setupterm " + std::to_string(err)};
                }

                std::string smkx = m_getCap("smkx");
                std::string rmkx = m_getCap("rmkx");
                if (!smkx.empty()) putp(const_cast<char*>(smkx.c_str()));
            } else {
                logger::warn("Not running standard terminal setup this may lead to strange behavior.");
            }
        }
        void m_destory() {
            tcsetattr(m_stdin_fd, TCSANOW, &m_old);
            // reset from application cursor mode.
            const std::string rmkx = m_getCap("rmkx");
            if (!rmkx.empty()) putp(rmkx.c_str());

            if (m_d_context.setup_flag & setup_flags::APPLICATION){
                m_write("\x1b[?1049l");
            }
            if (m_d_context.setup_flag & setup_flags::MOUSE_ALL_MOVEMENT) {
                m_write("\x1b[?1003l");
            }
            else if (m_d_context.setup_flag & setup_flags::MOUSE_CLICKS_ONLY){
                m_write("\x1b[?1000l");
            } 
            if (m_d_context.setup_flag & setup_flags::MOUSE_CLICKS_ONLY || m_d_context.setup_flag & setup_flags::MOUSE_ALL_MOVEMENT){
                m_write("\x1b[?1006l");
            }
            if (m_d_context.setup_flag & setup_flags::KITTY_INPUT_1){
                m_write("\x1b[<u");
            }
        }
    public:
        ~default_driver_factory(){
            cleanup();
        }
        default_driver_factory(driver_contex d): 
            m_stdin_path(d.input_path), 
            m_stdout_path(d.ouput_path),
            context{
                .read_func = [this](){return m_read();},
                .poll_read_func = [this](int x){return m_poll_read(x);},
                .write_func = [this](std::string_view x){return m_write(x);},
                .was_resize_func = [this](){return m_was_resize();},
                .get_size_func = [this](){return m_get_size();},
            }, 
            m_d_context(d)
        {
            setup();
        }
        void setup(){
            m_stdin_fd = open(m_stdin_path.c_str(), O_RDONLY);
            m_stdout_fd = open(m_stdout_path.c_str(), O_WRONLY);

            struct sigaction sa;
            sa.sa_handler = sig_hand;
            sigemptyset(&sa.sa_mask);
            sa.sa_flags = SA_RESTART;

            if (sigaction(SIGWINCH, &sa, nullptr) == -1) {
                throw std::runtime_error("something went wrong with signal handling.");
            }

            m_setup();
        }
        void cleanup(){
            m_destory();
            close(m_stdin_fd);
            close(m_stdout_fd);
        }
        driver& build_context(){
            context.driver_opts.color_type = color_types::FULL;
            return context;
        }

    };
}
