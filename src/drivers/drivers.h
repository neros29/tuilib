#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <inttypes.h>
#include <string>
#include <fcntl.h>
#include <string_view>
#include <unistd.h>
#include <poll.h>
#include <termios.h>
#include <term.h>
#include <sys/ioctl.h>
#include <tuilib_types.h>

namespace drivers {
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

        std::string m_poll_read(int timeout_ms);
        std::string m_read();
        void m_write(std::string_view data){
            write(m_stdout_fd, data.data(), data.size());
        }
        bool m_was_resize();
        std::array<size_t, 2> m_get_size();
        bool m_cheack_cap(std::string_view seq, std::array<char, 2> result);
        void m_decied();
        void m_setup();
        void m_destory();
    public:
        ~default_driver_factory(){
            cleanup();
        }
        default_driver_factory(driver_contex d);
        void setup();
        void cleanup();
        driver& build_context();
    };
}
