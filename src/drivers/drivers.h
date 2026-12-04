#pragma once
#include "../core/core.h"
#include <array>
#include <cstddef>
#include <functional>
#include <inttypes.h>
#include <string>
#include <fcntl.h>
#include <unistd.h>
#include <poll.h>
#include <termios.h>
#include <stdexcept>
#include <csignal>
#include <atomic>
#include <sys/ioctl.h>

namespace drivers {
    inline std::atomic<bool> resize {true};
    class d_render{
    public:
        virtual ~d_render(){};
        virtual void d_draw(int x, int y, const core::c_cell& cell) = 0;
        virtual void d_startFrame() = 0;
        virtual void d_endFrame() = 0;
        virtual std::array<size_t, 2> d_getWinSize() = 0;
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
        std::string m_stdin_path;
        std::string m_stdout_path;
        int m_stdin_fd;
        int m_stdout_fd;
        driver d_context;

        std::string m_poll_read(int timeout_ms){
            struct pollfd pfd = {m_stdin_fd, POLLIN, 0};
            int code = poll(&pfd, 1, timeout_ms);
            if (code == -1){
                throw std::invalid_argument{"Error: poll raised error " + std::to_string(errno) + "."};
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
            write(m_stdout_fd, data.data(), sizeof(data.data()));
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
            return {ws.ws_col, ws.ws_row};
        }

    public:
        ~default_driver_factory(){
            close(m_stdin_fd);
            close(m_stdout_fd);
        }
        default_driver_factory(std::string stdin_path = "/dev/stdin", std::string stdout_path = "/dev/stdout"): m_stdin_path(stdin_path), m_stdout_path(stdout_path),
            d_context{
                .read_func = [this](){return m_read();},
                .poll_read_func = [this](int x){return m_poll_read(x);},
                .write_func = [this](std::string_view x){return m_write(x);},
                .was_resize_func = [this](){return m_was_resize();},
                .get_size_func = [this](){return m_get_size();},
        }
        {
            m_stdin_fd = open(m_stdin_path.c_str(), O_RDONLY);
            m_stdout_fd = open(m_stdout_path.c_str(), O_WRONLY);

            struct sigaction sa;
            sa.sa_handler = sig_hand;
            sigemptyset(&sa.sa_mask);
            sa.sa_flags = SA_RESTART;

            if (sigaction(SIGWINCH, &sa, nullptr) == -1) {
                throw std::runtime_error("something went wrong with signal handling.");
            }
        }

        driver& build_context(){
            d_context.driver_opts.color_type = color_types::FULL;
            return d_context;
        }

    };
}
