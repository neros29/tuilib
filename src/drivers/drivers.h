#pragma once
#include <functional>
#include <string>
#include <string_view>
#include <inttypes.h>
#include "../../include/tuilib_types.h"

namespace drivers {
    struct driver_context {
        uint16_t setup_flag = setup_flags::NORMAL;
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
}
