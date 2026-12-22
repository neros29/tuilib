#include <termios.h>
#include <string>
#include "drivers.h"

namespace drivers{
    class unix_driver_factory{
        struct termios m_old;

        std::string m_stdin_path;
        std::string m_stdout_path;

        int m_stdin_fd;
        int m_stdout_fd;

        driver context;
        driver_context m_d_context;

        std::string m_poll_read(int timeout_ms);
        std::string m_read();
        void m_write(std::string_view data);
        bool m_was_resize();
        std::array<size_t, 2> m_get_size();
        bool m_cheack_cap(std::string_view seq, std::array<char, 2> result);
        void m_decied();
        void m_setup();
        void m_destory();
    public:
        ~unix_driver_factory(){
            cleanup();
        }
        unix_driver_factory(driver_context d);
        void setup();
        void cleanup();
        driver& build_driver();
    };
}
