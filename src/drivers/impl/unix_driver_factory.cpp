#include <array>
#include <bitset>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <atomic>
#include <signal.h>
#include <vector>
#include <poll.h>
#include <sys/ioctl.h>
#include <term.h>
#include <fcntl.h>
#include "../unix_driver_factory.h"
#include "../../core/utils/logging.h"
#include "../../core/utils/utils.h"

using namespace drivers;
static std::atomic<bool> resize {false};

static void sig_hand( [[maybe_unused]] int sig){
    resize = true;
}

std::string unix_driver_factory::m_poll_read(int timeout_ms){
    struct pollfd pfd = {m_stdin_fd, POLLIN, 0};
    int code = poll(&pfd, 1, timeout_ms);
    if (code == -1){
        if (errno == EINTR){
            return "";
        } else {
            logger::error("[unix_driver_factory] Error: poll raised error " + std::to_string(errno) + ".");
        }
    }
    else if (code == 0){
        return "";
    }
    if (!(pfd.revents & POLLIN)){
        throw std::runtime_error{"[unix_driver_factory] Error: poll raised error " + std::to_string(errno) + "."};
    } else {
        return m_read();
    }
};

std::string unix_driver_factory::m_read(){
    char buff[1024];
    int buff_idx = read(m_stdin_fd, buff, 1024);
    if (buff_idx > 0){
        return std::string(buff, buff_idx);
    }
    return "";
}

bool unix_driver_factory::m_was_resize(){
    if (resize){
        resize = false;
        return true;
    }
    return false;
}
std::array<size_t, 2> unix_driver_factory::m_get_size(){
    struct winsize ws = {0,0,0,0};
    ioctl(m_stdin_fd, TIOCGWINSZ, &ws);
    float width = static_cast<float>(ws.ws_xpixel) / ws.ws_col;
    float height = static_cast<float>(ws.ws_ypixel) / ws.ws_row;
    logger::debug("cell_width: " + std::to_string(width));
    logger::debug("cell_height: " + std::to_string(height));
    logger::debug("cell_ratio: " + std::to_string(height / width));
    return {ws.ws_col, ws.ws_row};
}

static std::string m_getCap(const char* name){
        char* s = tigetstr(name);
        if (s == (char*)-1 || s == nullptr) return {};
        return std::string(s);
}
bool unix_driver_factory::m_cheack_cap(std::string_view seqs, std::array<char, 2> expected){
    std::vector<uint16_t> results;
    std::bitset<24> sep;
    m_write(seqs);
    m_write("\x1b[c");
    std::string buffer;
    int trys = 5;
    std::array<std::array<char, 2>, 2> values{{{'\0', '\0'}, {'\0', '\0'} }};
    size_t index = 0;
    while (trys && index < values.size()){
        buffer += m_poll_read(1);
        int csi_start = -1;
        bool esc_found = false;
        for (size_t i = 0; i < buffer.size(); i ++){
            char ch = buffer[i];
            if (ch == '\x1b'){
                esc_found = true;
            } else if (ch == '[' && esc_found){
                csi_start = i + 1;
            } else if (0x40 <= ch && ch <= 0x7E && csi_start != -1){
                int j = i + 1; // add one since substr and erase are inclusive
                values[index] = core_utils::parse_csi_data(std::string_view(buffer).substr(csi_start, j - csi_start), results, sep);
                buffer.erase(buffer.begin(), buffer.begin() + j);
                esc_found = false;
                csi_start = -1;
                index ++;
            }
        }
        trys --;
    }
    if (values[1][1] != '\0' && values[0] == expected){
        return true;
    }
    return false;
}
void unix_driver_factory::m_decied(){
    logger::debug("[unix_driver_factory] Deciding terminal capability.");
    std::vector<uint16_t> results;
    if (m_d_context.setup_flag & setup_flags::KITTY_INPUT_DECIDE){
        if (m_cheack_cap("\x1b[?u", {'?', 'u'})){
            logger::debug("[unix_driver_factory] Kitty keyboard protocol supported.");
            m_d_context.setup_flag |= setup_flags::FORCE_KITTY_INPUT_1;
        } else {
            m_d_context.setup_flag |= ~setup_flags::FORCE_KITTY_INPUT_1;
            logger::debug("[unix_driver_factory] Kitty keyboard protocol not supported.");
        }
    }
}
void unix_driver_factory::m_setup() {
    tcgetattr(m_stdin_fd, &m_old);
    if (m_d_context.setup_flag & setup_flags::APPLICATION){
        m_write("\x1b[?1049h");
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
            logger::critical("[unix_driver_factory] error in setupterm " + std::to_string(err));
            throw std::runtime_error{"[unix_driver_factory] error in setupterm " + std::to_string(err)};
        }

        std::string smkx = m_getCap("smkx");
        std::string rmkx = m_getCap("rmkx");
        if (!smkx.empty()) putp(const_cast<char*>(smkx.c_str()));
    } else {
        logger::warn("[unix_driver_factory] Not running standard terminal setup this may lead to strange behavior.");
    }
    m_decied();
    // mouse input
    if (m_d_context.setup_flag & setup_flags::MOUSE_ALL_MOVEMENT) m_write("\x1b[?1003h");
    else if (m_d_context.setup_flag & setup_flags::MOUSE_DRAG_MOVEMENT) m_write("\x1b[?1002h");
    else if (m_d_context.setup_flag & setup_flags::MOUSE_CLICKS_ONLY) m_write("\x1b[?1000h");
    if (m_d_context.setup_flag & setup_flags::MOUSE_CLICKS_ONLY || m_d_context.setup_flag & setup_flags::MOUSE_ALL_MOVEMENT || m_d_context.setup_flag & setup_flags::MOUSE_DRAG_MOVEMENT) m_write("\x1b[?1006h");

    if (m_d_context.setup_flag & setup_flags::FORCE_KITTY_INPUT_1) m_write("\x1b[>1u");
}

void unix_driver_factory::m_destory() {
    tcsetattr(m_stdin_fd, TCSANOW, &m_old);
    // reset from application cursor mode.
    const std::string rmkx = m_getCap("rmkx");
    if (!rmkx.empty()) putp(rmkx.c_str());

    // mouse input
    if (m_d_context.setup_flag & setup_flags::MOUSE_ALL_MOVEMENT) m_write("\x1b[?1003l");
    else if (m_d_context.setup_flag & setup_flags::MOUSE_DRAG_MOVEMENT) m_write("\x1b[?1002l");
    else if (m_d_context.setup_flag & setup_flags::MOUSE_CLICKS_ONLY) m_write("\x1b[?1000l");
    if (m_d_context.setup_flag & setup_flags::MOUSE_CLICKS_ONLY || m_d_context.setup_flag & setup_flags::MOUSE_ALL_MOVEMENT) m_write("\x1b[?1006l"); 

    if (m_d_context.setup_flag & setup_flags::FORCE_KITTY_INPUT_1) m_write("\x1b[<u"); // remove kitty input 
    if (m_d_context.setup_flag & setup_flags::APPLICATION) m_write("\x1b[?1049l"); // Exit application mode
}

void unix_driver_factory::setup(){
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
void unix_driver_factory::m_write(std::string_view data){
    size_t written = 0;
    while (written < data.size()){
        ssize_t results = write(m_stdout_fd, data.data() + written, data.size() - written);
        if (results < 0){
            if (errno == EINTR){
                continue;
            }
            return;
        }
        if (results == 0){
            return;
        }
        written += static_cast<size_t>(results);
    }

}
void unix_driver_factory::cleanup(){
    m_destory();
    close(m_stdin_fd);
    close(m_stdout_fd);
}
driver& unix_driver_factory::build_driver(){
    context.driver_opts.color_type = color_types::FULL;
    return context;
}
unix_driver_factory::unix_driver_factory(driver_context d): 
    m_stdin_path(d.input_path), 
    m_stdout_path(d.ouput_path),
    context{
        [this](){return m_read();},
        [this](int x){return m_poll_read(x);},
        [this](std::string_view x){return m_write(x);},
        [this](){return m_was_resize();},
        [this](){return m_get_size();},
        {color_types::FULL}
    }, 
    m_d_context(d)
{
    setup();
    logger::debug("[unix_driver_factory] Exiting Constructor.");
}

