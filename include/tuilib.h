#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <stdexcept>
#include "tuilib_types.h"
#include "../src/core/core.h"
#if defined(__linux__) || defined(__unix__) || defined(__APPLE__)
#include "../src/drivers/unix_driver_factory.h"
#else
#error "This dose not support Windows yet."
#endif

class Cell{
    int m_index = 0;
    core::c_surface_ptr m_surf_ptr;
    std::weak_ptr<core::c_settings> m_setts;
    inline std::shared_ptr<core::c_settings> m_settings(){
        return m_setts.lock();
    }
    inline std::shared_ptr<const core::c_settings> m_settings() const{
        return m_setts.lock();
    }
    inline core::c_surface& m_surf(){
        core::c_surface& surf = m_settings()->surfaces[m_surf_ptr];
        return surf;
    }
    inline const core::c_surface& m_surface() const{
        const core::c_surface& surf = m_settings()->surfaces[m_surf_ptr];
        return surf;
    }
    inline core::c_cell& m_cell(){
        return m_surf().surface[m_index];
    }
    inline const core::c_cell& m_cell() const{
        return m_surface().surface[m_index];
    }

    inline void set_dirty(){
        core::c_surface& surf = m_settings()->surfaces[m_surf_ptr];
        surf.m_dirty = true;
    }

public:
    Cell(core::c_surface_ptr surf, std::weak_ptr<core::c_settings> settings, int index): m_index(index), m_surf_ptr(surf), m_setts(settings){}

    void set_fg(std::array<uint8_t, 4> color){
        m_cell().fg = color;
        set_dirty();
    }
    void set_internal_surf_idx(int x){
        if (x >= 0){
            if (static_cast<size_t>(x) < m_surf().surface.size()){
                m_index = x;
                return;
            }
        }
        throw std::out_of_range{"Index: " + std::to_string(x) + " Is out of bounds."};
    }
    void set_fg(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 255){
        m_cell().fg = {red, green, blue, alpha};
        set_dirty();
    }
    void set_bg(std::array<uint8_t, 4> color){
        m_cell().bg = color;
        set_dirty();
    }
    void set_bg(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 255){
        m_cell().bg = {red, green, blue, alpha};
        set_dirty();
    }
    void set_ch(std::string chi){
        m_settings()->cells.set_ch(m_cell(), chi);
        set_dirty();
    }
    void set_style(uint16_t style){
        set_dirty();
        m_cell().style = style;
    }
    void or_style(uint16_t style){
        set_dirty();
        m_cell().style |= style;
    }
    void or_flags(uint16_t flags){
        set_dirty();
        m_cell().flags |= flags;
    }
    std::string get_ch() const{
        return m_settings()->cells.get_ch(m_cell());
    }
    std::array<uint8_t, 4> get_fg() const{
        return m_cell().fg;
    }
    std::array<uint8_t, 4> get_bg() const{
        return m_cell().bg;
    }
    uint16_t get_style() const{
        return m_cell().style;
    }
};

class Surface{
private:
    std::weak_ptr<core::c_settings> m_setts;
    core::c_surface_ptr m_surf_ptr;

    Cell m_cell;

    inline std::shared_ptr<core::c_settings> m_settings(){
        if (auto sp = m_setts.lock()){
            return sp;
        }
        throw std::runtime_error{"Surface data does not exist."};
    }
    inline std::shared_ptr<const core::c_settings> m_settings() const{
        if (auto sp = m_setts.lock()){
            return sp;
        }
        throw std::runtime_error{"Surface data does not exist."};
    }
    inline core::c_surface& m_surf(){
        return m_settings()->surfaces.at(m_surf_ptr);
    };
    inline const core::c_surface& m_surf() const{
        return m_settings()->surfaces.at(m_surf_ptr);
    };
public:
    int id;
    Surface(core::c_surface_ptr surf_ptr, std::weak_ptr<core::c_settings> setts);
    ~Surface();

    Cell& operator[](int x);

    void register_func(std::function<bool(Event)>);

    void fill_bg(int r, int g, int b, int a = 255);
    void fill_fg(int r, int g, int b, int a = 255);
    void fill_ch(std::string_view str);
    void fill_style(uint32_t s);
    void set_visible(bool v){
        m_surf().visable = v;
    }
    bool get_visible(){
        return m_surf().visable;
    }

    void set_z(int z);
    int get_z() const;

    std::array<int, 2> get_mouse_pos() const{
        return m_surf().mouse_cords;
    }

    void set_offset(int x, int y);
    std::array<int, 2> get_offset() const;
    
    void extend_size(std::string direction, int amount);

    void remove_self(){
        m_settings()->surfaces.remove(m_surf_ptr);
    }

    std::array<int, 2> get_size() const; 
    void draw_rect(std::array<int, 2> top_l, std::array<int, 2> bottom_r, std::string_view str, std::array<int, 3> fg = {-1, -1, -1}, std::array<int, 3> bg = {-1, -1, -1}, int s = -1);
    void draw_multi_cell(std::array<int, 2> top_l, std::array<int, 2> bottom_r, std::string_view str, int amount, std::array<int, 2> cords = {-1, -1}, uint16_t flags = ::flags::NONE);
};

template <typename DRIVER_FACTORY>
class T_TuiLib{
private:
    core::c_engine<DRIVER_FACTORY> m_engine;
    std::weak_ptr<core::c_settings> m_sets;
    inline std::shared_ptr<core::c_settings> m_settings(){
        if (auto sp = m_sets.lock()){
            return sp;
        }
        throw std::runtime_error{"Surface data does not exist."};
    }
public:
    T_TuiLib(std::array<int, 4> draw_rect = {-1, -1, -1, -1}, std::string input_str = "/dev/stdin", std::string ouput_str = "/dev/stdout", uint16_t engine_flags = engine_flags::NONE, uint16_t driver_flags = drivers::setup_flags::NORMAL):
        m_engine(input_str, ouput_str, draw_rect, engine_flags, driver_flags)
    {
        m_sets = m_engine.get_settings();
    }
    int amount_of_Surfaces(){
        return m_engine.amont_of_surfaces();
    }
    int amount_of_characters(){
        return m_engine.amont_of_characters();
    }
    /**
     * @brief Clean up terminal state, must run before exiting. Is run in c_engine::~c_engine
     */
    void cleanup(){
        m_engine.cleanup();
    }
    /**
     * @brief Add a new surface object to the engine, returns the Surface object.
     * @return the newly created Surface object.
     */
    Surface add_surface(std::array<int, 2> size, std::array<int, 2> offset, int z = -1){
        return Surface(m_engine.add_surface({static_cast<size_t>(std::max(0, size[0])), static_cast<size_t>(std::max(0, size[1]))}, offset, z), m_sets);
    }
    void remove_surface(int id){
        m_settings()->surfaces.remove(id);
    }
    /**
     * @brief Update the screen and wait for input. Takes in the amount of milliseconds to wait for input.
     */
    void render_tick(){
        m_engine.render_tick();
    }
    void input_tick(int wait_input_ms = -1){
        m_engine.input_tick(wait_input_ms);
    }
    std::array<int, 2> get_screen_size(){
        std::array<size_t, 2> size = m_engine.get_screen_size();
        return {static_cast<int>(size[0]), static_cast<int>(size[1])};
    }
    int characters_rendered(){
        return m_engine.characters_rendered();
    }
    int frames_skipped(){
        return m_engine.skipedFrames;
    }
    std::array<int, 2> get_cursor_pos(){
        return m_engine.get_cursor_pos();
    }
    void set_draw_rect(std::array<int, 4> draw_rect){
        m_engine.set_draw_rect(draw_rect);
    }
};
using TuiLib = T_TuiLib<drivers::unix_driver_factory>;
