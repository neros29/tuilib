#include <array>
#include <fstream>
#include <ostream>
#include <string>
#include <term.h>
#include <unistd.h>
#include <unordered_map>
#include <utility>
#include <vector>
#include <deque>
#include <chrono>
#include "../src/core/utils/logging.h"
#include "../include/tuilib.h"
#include "tuilib_types.h"

using namespace std;

class Events{
    Surface surf;
    std::deque<std::array<std::string, 3>> logs;
public:
    Events(Surface s): surf(std::move(s)){
        surf.fill_bg(0, 0, 0, 100);
        surf.fill_fg(0xbf, 0xc1, 0xc8);
        surf.register_func([this](Event e) {return events(e);});
    }
    void update(){
        int y = 0;
        for (std::array<std::string, 3>& line : logs){
            std::string_view header = "EVENT: ";
            surf.drawRect({0, y}, {static_cast<int>(header.size()), y + 1}, header);

            int size = (surf.get_size()[0] - header.size()) / 3;

            for (size_t i = 0; i < line.size(); i ++){
                int start = header.size() + i * size;
                int end = start + (header.size() + (i  + 1) * size);
                surf.drawRect({start, y}, {end, y + 1}, line[i]);
            }
            y += 1;
        }
    }
    bool events(Event e){
        std::array<std::string, 3> line;
        line[0] = "Key: " + to_string(e.key);
        line[1] = "Mod: " + to_string(static_cast<uint8_t>(e.modifier));
        line[2] = "Text: '" + e.text  +  "'";
        logs.push_back(line);
        if (logs.size() > static_cast<size_t>(surf.get_size()[1])){
            logs.pop_front();
        }
        update();
        return false;
    }
    bool ToggleShown(){
        if (surf.get_offset()[0] < 0){
            surf.set_offset(surf.get_size()[0] * 2, 0);
            return true;
        } else {
            surf.set_offset(-surf.get_size()[0], -surf.get_size()[1]);
            return false;
        }
    };
};
class Debug{
    Surface surf;
    string str;
    std::vector<pair<string, array<int, 2>>> vec;
public:

    Debug(Surface s, string t): surf(std::move(s)), str(t){
        surf.fill_bg(0, 0, 0, 100);
        surf.fill_fg(0xbf, 0xc1, 0xc8);
        init_text();
    }

    int render_text(int start, string text, int length = -1){
        if (length == -1){
            length = text.size();
        }
        for (size_t i = 0; i <= static_cast<size_t>(length); i ++){
            if (i < text.size()){
                surf[i + start].set_ch(string{text[i]});
            } else {
                surf[i + start].set_ch(" ");
            }
        }
        return start + length;
    }

    pair<string, int> parse_braks(string buff){
        string name {""};
        string length {""};
        bool in_name {true};
        bool in_len {false};
        for (char ch : buff){
            if (in_len){
                if ( ch == '}'){
                    break;
                }
                length += ch;
            }
            else if (in_name){
                if (ch == '{'){
                    continue;
                }
                if (ch == ':'){
                    in_len = true;
                    in_name = false;
                    continue;
                } 
                name += ch;
            }
        }
        int len = std::stoi(length);
        return {name, len};
    };

    void init_text(){
        int start {0};
        int l {0};
        bool in_brak = false;
        string buff;
        for (char ch : str){
            if (in_brak){
                if (ch == '}'){
                    auto b = parse_braks(buff); 
                    pair<string, array<int, 2>> p {b.first, {start, b.second}};
                    vec.push_back(p);
                    start += b.second;
                    buff.clear();
                    in_brak = false;
                }
                buff += ch;
                continue;
            }
            if (ch == '\n'){
                start = render_text(start, buff);
                l += 1;
                start = l * surf.get_size()[0];
                buff.clear();
                continue;
            }
            if (ch == '{'){
                in_brak = true;
                start = render_text(start, buff);
                buff.clear();
                continue;
            }
            buff += ch; 
        }
        if (!buff.empty()){
            render_text(start, buff);
        }
    };
    void render_valus(unordered_map<string, string>& values){
        for (pair<string, array<int, 2>>& p : vec){
            render_text(p.second[0], values[p.first], p.second[1]);
        }
    }
    bool ToggleShown(){
        if (surf.get_offset()[0] < 0){
            surf.set_offset(0, 0);
            return true;
        } else {
            surf.set_offset(-surf.get_size()[0], -surf.get_size()[1]);
            return false;
        }
    };
    void draw(unordered_map<string, string>& values){
        if (surf.get_offset()[0] < 0){
            return;
        } else {
            render_valus(values);
        }
    }
};

class Clock {
private:
    using clock = std::chrono::high_resolution_clock;
    using duration = std::chrono::duration<double>;

    clock::time_point last_frame_time;
    double smoothed_fps = 0.0;
    double alpha; 
    duration target_delta;
    bool first_frame = true;

public:
    Clock(double target_fps, double smoothing_alpha) : last_frame_time(clock::now()), alpha(smoothing_alpha), target_delta(1.0 / target_fps){}
    void tick(function<void(int)> sleep_func) {
        auto now = clock::now();
        duration delta = now - last_frame_time;

        duration time_left = target_delta - delta;
        int sleep_ms = std::chrono::duration_cast<std::chrono::milliseconds>(time_left).count();

        sleep_func(std::max(sleep_ms, 0));

        now = clock::now();
        delta = now - last_frame_time;
        double current_fps = 1.0 / delta.count();

        last_frame_time = now;
        if (first_frame) {
            smoothed_fps = current_fps;
            first_frame = false;
        } else {
            smoothed_fps = (alpha * current_fps) + ((1.0 - alpha) * smoothed_fps);
        }
    }
    double get_fps() const {
        return smoothed_fps;
    }
};

class Main{
    TuiLib tui;
    Surface event;
    bool running {true};
    double fps {60.0};
    
    string debug_format_str = 
R"(Debug Screen:
Tuilib v2.x Demo

Run Time: {RUN_TIME:7}s 

FPS: {FPS:7}
Target FPS: {TFPS:7}

Total Frames Rendered: {FRAMES_RENDERED:5}
Characters drawn per frame: {CHARACTERS_DRAWN:5}
Frames Skipped: {FRAMES_SKIPPED:5}

Total Surfaces: {SURFACES:3}

Terminal Width: {TWIDTH:4}
Terminal Height: {THEIGHT:3}
Total Cells: {TOTAL_CELLS:5}

Clicked at: x:{MOUSE_X:3} y: {MOUSE_Y:3}
)";
    Debug debug_surf;
    Events scroll;
    bool debug_is_shown {false};
    unordered_map<string, string> values;

    Surface surf1;
    string surf1_text = "Unicode test.\nそれん\nソレン";

    array<int, 2> surf2_offset = {20, 12};
    array<int, 2> clicked = {-1, -1};
    Surface surf2;
    Clock clock;
    string surf2_text = "Terminal User Interface Library\nbuilt by Soren Mile";

    bool draging = {false};
    std::array<int, 2> dragging_offset;

    bool events(Event e){
        unordered_map<std::string, array<int, 2>> text_dirs {
            {"k", {0, -1}},
            {"j",  {0, 1}},
            {"h", {-2, 0}},
            {"l",  {2, 0}},
        };
        unordered_map<Key, array<int, 2>> key_dirs {
            {Key::UP, {0, -1}},
            {Key::DOWN,  {0, 1}},
            {Key::LEFT, {-2, 0}},
            {Key::RIGHT,  {2, 0}},
            {Key::MOUSE_WHEEL_LEFT, {-2, 0}},
            {Key::MOUSE_WHEEL_RIGHT,  {2, 0}},
            {Key::MOUSE_WHEEL_DOWN, {0, 1}},
            {Key::MOUSE_WHEEL_UP, {0, -1}},
        };
        bool results = false;
        if (e.key == Key::K_D){
            debug_is_shown = debug_surf.ToggleShown();
            scroll.ToggleShown();
            results = true;
        }
        if (e.key == Key::K_Q){
            running = false;
            results = true;
        }
        if (e.key == Key::MOUSE_LEFT && e.state == KeyState::Release){
            clicked = e.mouse_cords;
        }
        if (draging){
            surf2_offset = {e.mouse_cords[0] - dragging_offset[0], e.mouse_cords[1] - dragging_offset[1]};
        }
        if (e.key == Key::MOUSE_RIGHT && e.state == KeyState::Release){
            draging = false;
        }
        if (e.key == Key::MOUSE_RIGHT && e.state == KeyState::Press){
            if (e.mouse_cords[0] >= surf2.get_offset()[0] && e.mouse_cords[0] <= surf2.get_offset()[0] + surf2.get_size()[0]){
                if (e.mouse_cords[1] >= surf2.get_offset()[1] && e.mouse_cords[1] <= surf2.get_offset()[1] + surf2.get_size()[1]){
                    dragging_offset = {e.mouse_cords[0] - surf2.get_offset()[0], e.mouse_cords[1] - surf2.get_offset()[1]};
                    draging = true;
                }
            }
        }
        if (e.kind == Kind::Text){
            if (e.text == "c"){
                if (e.modifier & KeyModifiers::CTRL){
                    running = false;
                    results = true;
                }
            }
            auto itr = text_dirs.find(e.text);
            if (itr != text_dirs.end()){
                surf2_offset[0] += text_dirs[e.text][0];
                surf2_offset[1] += text_dirs[e.text][1];
                results = true;
            }
        }
        if (e.kind == Kind::Key){
            auto itr = key_dirs.find(e.key);
            if (itr != key_dirs.end()){
                surf2_offset[0] += key_dirs[e.key][0];
                surf2_offset[1] += key_dirs[e.key][1];
                results = true;
            }
        }
        surf2.set_offset(surf2_offset[0], surf2_offset[1]);
        return results;
    }
    void draw(){
        if (debug_is_shown){
            debug_surf.draw(values);
        }
        tui.renderTick();
        clock.tick([this](int x){tui.inputTick(x);});
    }
public:
    Main(): 
        tui({-1, -1, -1, -1}, "/dev/stdin", "/dev/tty", 0, drivers::setup_flags::NORMAL | drivers::setup_flags::APPLICATION | drivers::setup_flags::MOUSE_DRAG_MOVEMENT),
        event(tui.addSurface({tui.getScreenSize()[0], tui.getScreenSize()[1]}, {0, 0}, " ", 1000)),
        debug_surf(tui.addSurface({(tui.getScreenSize()[0] / 3) * 2, tui.getScreenSize()[1]}, {-tui.getScreenSize()[0],-tui.getScreenSize()[1]}, " ", 100), debug_format_str),
        scroll(tui.addSurface({tui.getScreenSize()[0] / 3, tui.getScreenSize()[1]},{-tui.getScreenSize()[0], -tui.getScreenSize()[1]}, " ", 100000)),
        surf1(tui.addSurface({40, 10}, {20, 22}, " ", 70)),
        surf2(tui.addSurface({40, 10}, surf2_offset, " ", 80)),
        clock(fps, 0.02)
    {
        // tui.setDrawRect({-1, tui.getCursorPos()[0] - 1, -1, -1});
        event.register_func([this](Event e){
                return events(e);
                });
        surf1.fill_fg(0xbf, 0xc1, 0xc8, 200);
        surf1.fill_bg(0x57, 0xA4, 0x90, 200);
        surf1.drawRect({5, 2}, surf1.get_size(), surf1_text);
        surf2.fill_fg(0xbf, 0xc1, 0xc8);
        surf2.fill_bg(0x10,0x50, 0x10, 200);
        surf2.fill_style(styles::UNDERLINE | styles::BOLD);
        surf2.drawRect({5, 2}, surf2.get_size(), surf2_text);
        logger::info("[Main] starting up.");
    }
    ~Main(){
    }
    void run(){
        double alpha = 0.05;
        auto start = chrono::high_resolution_clock::now(); 
        unsigned long frame_count {0};
        double cpf = 0.0;
        while (running){
            if (debug_is_shown){
                auto frame_start = chrono::high_resolution_clock::now(); 
                if (frame_count > 0){
                    double t = tui.charactersRendered() / static_cast<double>(frame_count);
                    cpf = (alpha * t) + ((1.0 - alpha) * cpf);
                    values["CHARACTERS_DRAWN"] = to_string(cpf);
                }
                values["FPS"] = to_string(clock.get_fps());
                values["TFPS"] = to_string(fps);
                values["RUN_TIME"] = to_string(chrono::duration_cast<chrono::milliseconds>(frame_start - start).count() / 1000.0);
                values["FRAMES_RENDERED"] = to_string(frame_count);
                values["FRAMES_SKIPPED"] = to_string(tui.skipedFrames());
                values["SURFACES"] = to_string(tui.amontOfSurfaces());
                values["THEIGHT"] = to_string(tui.getScreenSize()[1]);
                values["TWIDTH"] = to_string(tui.getScreenSize()[0]);
                values["TOTAL_CELLS"] = to_string(tui.getScreenSize()[0] * tui.getScreenSize()[1]);
                values["MOUSE_X"] = to_string(clicked[0]);
                values["MOUSE_Y"] = to_string(clicked[1]);

            }
            draw();
            frame_count += 1;
        }
    }
};
static void log(int level, const std::string& msg) {
    std::string level_str;
    ofstream log("logs/debug.log", ios::app);
    switch (level) {
        case LogLevel::INFO:     level_str = "INFO";     break;
        case LogLevel::WARNING:  level_str = "WARNING";  break;
        case LogLevel::ERROR:    level_str = "ERROR";    break;
        case LogLevel::CRITICAL: level_str = "CRITICAL"; break;
        case LogLevel::DEBUG:    level_str = "DEBUG";    break;
        default:                 level_str = "UNKNOWN";  break;
    }
    log << "[" << level_str << "] " << "'" <<msg << "'" <<endl;
    log.flush();
    log.close();
}

int main(){
    Logger::set_callback(log);
    logger::info("================================= PROGRAM STARTING =================================");
    {
        Main main;
        main.run();
    }
    logger::info("Program Ending");
}
