#pragma once
#include "../src/core/core.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include "tuilib_types.h"

class Cell{
    core::c_surface& m_surf;
    core::c_cell& m_cell;
    public:

    Cell(core::c_surface& c_surface, core::c_cell& c_cell): m_surf(c_surface), m_cell(c_cell){}

    Cell(const Cell&) = delete;
    Cell& operator=(const Cell&) = delete;

    Cell(const Cell&& cell): m_surf(cell.m_surf), m_cell(cell.m_cell){}
    Cell& operator=(const Cell&& cell){
        m_cell = cell.m_cell;
        m_surf = cell.m_surf;
        return *this;
    }

    void set_fg(std::array<uint8_t, 4> color){
        m_cell.set_fg(color[0], color[1], color[2], color[3]);
        m_surf.m_dirty = true;
    }
    void set_fg(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 255){
        m_cell.set_fg(red, green, blue, alpha);
        m_surf.m_dirty = true;
    }
    void set_bg(std::array<uint8_t, 4> color){
        m_cell.set_bg(color[0], color[1], color[2], color[3]);
        m_surf.m_dirty = true;
    }
    void set_bg(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 255){
        m_cell.set_bg(red, green, blue, alpha);
        m_surf.m_dirty = true;
    }
    void set_ch(std::string chi){
        m_cell.set_ch(chi);
        m_surf.m_dirty = true;
    }
    void set_style(uint16_t style){
        m_surf.m_dirty = true;
        m_cell.set_style(style);
    }
    void or_style(uint16_t style){
        m_surf.m_dirty = true;
        m_cell.or_style(style);
    }
    void or_flags(uint16_t style){
        m_surf.m_dirty = true;
        m_cell.or_flags(style);
    }
    std::string get_ch() const{
        return m_cell.get_ch();
    }
    std::array<uint8_t, 4> get_fg() const{
        uint8_t a = m_cell.get_ifga();
        std::array<uint8_t, 3> c = m_cell.get_fg();
        return {c[0], c[1], c[2], a};
    }
    std::array<uint8_t, 4> get_bg() const{
        uint8_t a = m_cell.get_ibga();
        std::array<uint8_t, 3> c = m_cell.get_bg();
        return {c[0], c[1], c[2], a};
    }
    uint16_t get_style() const{
        return m_cell.get_style();
    }
};

class Surface{
private:
    core::c_surface* m_is;
    bool m_del = false;
public:
    int id;
    Surface(core::c_surface* is);
    Surface(std::array<size_t, 2> size, std::string ch, int z, std::array<int, 2> offset);
    ~Surface();
    Surface();
    Surface(Surface&& surf);
    Surface& operator=(Surface&&);

    Surface(const Surface& surf) = delete;
    Surface& operator=(const Surface&) = delete;
    Cell operator[](int x);
    const Cell operator[](int x) const;

    void register_func(std::function<bool(Event)>);

    void fill_bg(int r, int g, int b, int a = 255);
    void fill_fg(int r, int g, int b, int a = 255);
    void fill_style(uint32_t s);

    void set_z(int z);
    int get_z() const;

    std::array<int, 2> get_mouse_pos() const{
        return m_is->mouse_cords;
    }

    void set_offset(int x, int y);
    std::array<int, 2> get_offset() const;
    
    void extend_size(std::string direction, int amount);

    std::array<int, 2> get_size() const; 
    void drawRect(std::array<int, 2> top_l, std::array<int, 2> bottom_r, std::string_view str, std::array<int, 3> fg = {-1, -1, -1}, std::array<int, 3> bg = {-1, -1, -1}, int s = -1);
};

class TuiLib{
private:
    core::c_engine engine;
public:
    TuiLib(std::array<int, 4> draw_rect = {-1, -1, -1, -1}, std::string input_str = "/dev/stdin", std::string ouput_str = "/dev/stdout", uint16_t engine_flags = 0, uint16_t driver_flags = drivers::setup_flags::NORMAL): engine(input_str, ouput_str, draw_rect, engine_flags, driver_flags){
    }
    int amontOfSurfaces(){
        return engine.amontOfSurfaces();
    }
    int amontOfCharacters(){
        return engine.amontOfCharacters();
    }
    /**
     * @brief Clean up terminal state, must run before exiting. Is run in c_engine::~c_engine
     */
    void cleanup(){
        engine.cleanup();
    }
    /**
     * @brief Add a new surface object to the engine, returns the Surface object.
     * @return the newly created Surface object.
     */
    Surface addSurface(std::array<int, 2> size, std::array<int, 2> offset, std::string ch = " ", int z = -1){
        return Surface(engine.addSurface({static_cast<size_t>(std::max(0, size[0])), static_cast<size_t>(std::max(0, size[1]))}, offset, ch, z));
    }
    /**
     * @brief Update the screen and wait for input. Takes in the amount of milliseconds to wait for input.
     */
    void renderTick(){
        engine.renderTick();
    }
    void inputTick(int wait_input_ms = -1){
        engine.inputTick(wait_input_ms);
    }
    std::array<int, 2> getScreenSize(){
        std::array<size_t, 2> size = engine.getScreenSize();
        return {static_cast<int>(size[0]), static_cast<int>(size[1])};
    }
    int charactersRendered(){
        return engine.charactersRendered();
    }
    int skipedFrames(){
        return engine.skipedFrames;
    }
    std::array<int, 2> getCursorPos(){
        return engine.get_cursor_pos();
    }
    void setDrawRect(std::array<int, 4> draw_rect){
        engine.set_draw_rect(draw_rect);
    }
};
