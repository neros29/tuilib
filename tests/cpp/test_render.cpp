#include <array>
#include <gtest/gtest.h>
#include <string_view>
#include "../../src/core/render/c_render.h"
#include "../../src/core/utils/utils.h"
#include "../../include/tuilib_types.h"

class Render : public ::testing::Test {
private:
    drivers::driver driver;
    core::c_surfaces surfs;
    core::c_cells cells;
    void m_write(std::string_view data){
        written.clear();
        written = data;
    }
public:
    std::string written;
    core::c_settings settings;
    core::c_render* render;
    c_render_internals::context cont;

    std::unordered_map<uint32_t, int> multi_cell_count;
    std::unordered_map<uint32_t, std::array<uint8_t, 4>> multi_cell_color;
    std::array<size_t, 2> size;
    std::vector<core::c_cell> screen;

    Render(): settings{driver, surfs, cells, 0}, render(new core::c_render(settings)){
        driver.write_func = [this](std::string_view data){return m_write(data);};
        c_render_internals::generate_colors(cont.colors);
        c_render_internals::generate_negative_styles(cont.negative_styles);
        c_render_internals::generate_styles(cont.styles);
    }
    void creat_empty_screen(size_t width, size_t height){
        size = {width, height};
        core::c_cell cell;
        screen.assign(size[0] * size[1], cell);
    }
protected:
    void SetUp() override {
        cells = core::c_cells();
        settings.surfaces = core::c_surfaces();
        settings.cells = core::c_cells();
        settings.engine_flags = 0;

        written.clear();
        screen.clear();
        size = {0, 0};
        delete render;
        render = new core::c_render(settings);
        multi_cell_color.clear();
        multi_cell_count.clear();
    }
};
static void fill_ch(core::c_settings& sets, core::c_surface& surf, std::string_view chr){
    for (size_t i = 0; i < surf.surface.size(); i ++){
        sets.cells.set_ch(surf[i], chr);
    }
}
// c_render
TEST_F(Render, renderStanerderd){
    core::c_surface& surf1 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 0));
    fill_ch(settings, surf1, "#");
    settings.surfaces.sort();
    
    creat_empty_screen(4, 4);

    c_render_internals::render(settings, size, screen, multi_cell_count, multi_cell_color);
    EXPECT_EQ(settings.cells.get_ch(screen[0]), "#");
    EXPECT_EQ(settings.cells.get_ch(screen[1 * 4 + 1]), "#");
    EXPECT_EQ(settings.cells.get_ch(screen[1 * 4 + 2]), "");
    EXPECT_EQ(settings.cells.get_ch(screen[3 * 4 + 3]), "");
}
TEST_F(Render, renderLayerd){
    core::c_surface& surf1 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 0));
    fill_ch(settings, surf1, "#");
    surf1.surface[0].style = styles::BOLD;
    core::c_surface& surf2 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 1));
    fill_ch(settings, surf2, "%");
    surf2.surface[0].style = styles::UNDERLINE;
    settings.surfaces.sort();

    creat_empty_screen(4, 4);

    c_render_internals::render(settings, size, screen, multi_cell_count, multi_cell_color);
    EXPECT_EQ(settings.cells.get_ch(screen[0]), "%");
    EXPECT_TRUE(screen[0].style & styles::UNDERLINE);
    EXPECT_EQ(settings.cells.get_ch(screen[1 * 4 + 1]), "%");
}

TEST_F(Render, renderInvisable){
    core::c_surface& surf1 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 0));
    fill_ch(settings, surf1, "#");
    surf1.surface[0].style = styles::BOLD;
    core::c_surface& surf2 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 1));
    fill_ch(settings, surf2, "%");
    surf2.surface[0].style = styles::UNDERLINE;
    surf2.visable = false;
    settings.surfaces.sort();

    creat_empty_screen(4, 4);

    c_render_internals::render(settings, size, screen, multi_cell_count, multi_cell_color);
    EXPECT_EQ(settings.cells.get_ch(screen[0]), "#");
    EXPECT_TRUE(screen[0].style & styles::BOLD);
    EXPECT_EQ(settings.cells.get_ch(screen[1 * 4 + 1]), "#");
}
TEST_F(Render, renderBgAlpha){
    core::c_surface& surf1 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 0));
    fill_ch(settings, surf1, "#");
    surf1.surface[0].bg = {255, 0, 0, 50};
    core::c_surface& surf2 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 1));
    fill_ch(settings, surf2, "%");
    surf2.surface[0].bg = {0, 255, 0, 100};
    settings.surfaces.sort();

    creat_empty_screen(4, 4);

    c_render_internals::render(settings, size, screen, multi_cell_count, multi_cell_color);
    EXPECT_EQ(screen[0].bg, core_utils::c_blend_colors(surf2.surface[0].bg, surf1.surface[0].bg));
}
TEST_F(Render, renderFgAlpha){
    core::c_surface& surf1 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 0));
    fill_ch(settings, surf1, "#");
    surf1.surface[0].bg = {255, 0, 0, 50};
    core::c_surface& surf2 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 1));
    fill_ch(settings, surf2, "%");
    surf2.surface[0].fg = {0, 255, 0, 100};
    surf2.surface[0].bg = {0, 255, 0, 0};
    settings.surfaces.sort();

    creat_empty_screen(4, 4);

    c_render_internals::render(settings, size, screen, multi_cell_count, multi_cell_color);
    EXPECT_EQ(screen[0].fg, core_utils::c_blend_colors(surf2.surface[0].fg, surf1.surface[0].bg));
}
TEST_F(Render, renderChAlpha){
    core::c_surface& surf1 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 0));
    fill_ch(settings, surf1, "#");
    surf1.surface[0].bg = {255, 0, 0, 50};
    core::c_surface& surf2 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 1));
    fill_ch(settings, surf2, " ");
    surf2.surface[0].fg = {0, 255, 0, 100};
    surf2.surface[0].bg = {0, 255, 0, 0};
    settings.surfaces.sort();

    creat_empty_screen(4, 4);

    c_render_internals::render(settings, size, screen, multi_cell_count, multi_cell_color);
    EXPECT_EQ(screen[0].fg, core_utils::c_blend_colors(surf1.surface[0].fg, surf1.surface[0].bg));
    EXPECT_EQ(settings.cells.get_ch(screen[0]), "#");
}
TEST_F(Render, renderAlphaWithNO_ALPHA_BLENDING){
    settings.engine_flags |= engine_flags::NO_ALPHA_BLEND;
    core::c_surface& surf1 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 0));
    fill_ch(settings, surf1, "#");
    surf1.surface[0].bg = {255, 0, 0, 50};
    core::c_surface& surf2 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 1));
    fill_ch(settings, surf2, "%");
    surf2.surface[0].fg = {0, 255, 0, 100};
    surf2.surface[0].bg = {0, 255, 0, 0};
    settings.surfaces.sort();

    creat_empty_screen(4, 4);

    c_render_internals::render(settings, size, screen, multi_cell_count, multi_cell_color);
    EXPECT_EQ(screen[0].fg, surf2.surface[0].fg);
    EXPECT_EQ(screen[0].bg, surf2.surface[0].bg);
}
TEST_F(Render, renderInvsiable){
    core::c_surface& surf1 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 0));
    fill_ch(settings, surf1, "#");
    surf1.surface[0].bg = {255, 0, 0, 50};
    core::c_surface& surf2 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 1));
    fill_ch(settings, surf2, "%");
    surf2.surface[0].fg = {0, 255, 0, 100};
    surf2.surface[0].bg = {0, 255, 0, 0};
    settings.surfaces.sort();

    creat_empty_screen(4, 4);

    c_render_internals::render(settings, size, screen, multi_cell_count, multi_cell_color);
    EXPECT_EQ(screen[0].fg, core_utils::c_blend_colors(surf2.surface[0].fg, surf1.surface[0].bg));
}
TEST_F(Render, rendermultiCellStanderd){
    core::c_surface& surf1 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 0));
    fill_ch(settings, surf1, "#");
    core::c_multi_cell mc{"そ", {-1, -1}, {-1, -1}, 2};
    int idx = settings.cells.set_multi_cell(surf1[0], mc);
    settings.cells.set_multi_cell_idx(surf1[1], idx);

    settings.surfaces.sort();

    creat_empty_screen(4, 4);

    c_render_internals::render(settings, size, screen, multi_cell_count, multi_cell_color);

    EXPECT_EQ(settings.cells.get_multi_cell(screen[0]), mc);
    EXPECT_EQ(settings.cells.get_multi_cell(screen[1]), mc);
    EXPECT_EQ(multi_cell_count[idx], 2);
}

TEST_F(Render, rendermultiCellPartialCoverd){
    core::c_surface& surf1 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 0));
    fill_ch(settings, surf1, "#");
    core::c_multi_cell mc{"そ", {-1, -1}, {-1, -1}, 2};
    int idx = settings.cells.set_multi_cell(surf1[0], mc);
    settings.cells.set_multi_cell_idx(surf1[1], idx);

    core::c_surface& surf2 = settings.surfaces.at(settings.surfaces.add({2, 2}, {1, 0}, 1));
    fill_ch(settings, surf2, "%");
    settings.surfaces.sort();

    creat_empty_screen(4, 4);

    c_render_internals::render(settings, size, screen, multi_cell_count, multi_cell_color);

    EXPECT_EQ(settings.cells.get_multi_cell(screen[0]), mc);
    EXPECT_FALSE(settings.cells.is_multi_cel(screen[1]));
    EXPECT_EQ(settings.cells.get_ch(screen[1]), "%");
    EXPECT_EQ(multi_cell_count[idx], 1);
}

TEST_F(Render, rendermultiCellOnEdge){
    core::c_surface& surf1 = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 0));
    fill_ch(settings, surf1, "#");
    core::c_multi_cell mc{"そ", {-1, -1}, {-1, -1}, 2};
    int idx = settings.cells.set_multi_cell(surf1[0], mc);
    surf1.surface[0].bg = {255, 0, 0, 255};
    settings.cells.set_multi_cell_idx(surf1[1], idx);

    core::c_surface& surf2 = settings.surfaces.at(settings.surfaces.add({2, 2}, {1, 0}, 1));
    fill_ch(settings, surf2, " ");
    settings.surfaces.sort();

    creat_empty_screen(4, 4);

    c_render_internals::render(settings, size, screen, multi_cell_count, multi_cell_color);

    EXPECT_EQ(settings.cells.get_multi_cell(screen[0]), mc);
    EXPECT_TRUE(settings.cells.is_multi_cel(screen[1]));
    EXPECT_EQ(multi_cell_count[idx], 1);
}

// generate_ansi
TEST_F(Render, generate_ansiStandard){
    core::c_cell cell;
    core::c_cell last_cell;
    settings.cells.set_ch(cell, "s");
    cell.fg = {255, 255, 255, 255};
    cell.bg = {255, 0, 0, 255};
    std::string buff {""};
    c_render_internals::generate_ansi(settings, cell, last_cell, buff, cont);
    EXPECT_EQ(buff, "\x1b[38;2;255;255;255;48;2;255;0;0ms");
}
TEST_F(Render, generate_ansiStyle){
    core::c_cell cell;
    core::c_cell last_cell;
    settings.cells.set_ch(cell, "s");
    cell.bg = {255, 0, 0, 255};
    cell.fg = {255, 255, 255, 255};
    cell.style = styles::BOLD;
    std::string buff {""};
    c_render_internals::generate_ansi(settings, cell, last_cell, buff, cont);
    EXPECT_EQ(buff, "\x1b[38;2;255;255;255;48;2;255;0;0;1ms");
}
TEST_F(Render, generate_ansiDefaultBg){
    core::c_cell cell;
    core::c_cell last_cell;
    settings.cells.set_ch(cell, "s");
    cell.bg = {255, 0, 0, 0};
    cell.fg = {255, 255, 255, 255};
    std::string buff {""};
    c_render_internals::generate_ansi(settings, cell, last_cell, buff, cont);
    EXPECT_EQ(buff, "\x1b[38;2;255;255;255;49ms");
}
TEST_F(Render, generate_ansiDefaultFg){
    core::c_cell cell;
    core::c_cell last_cell;
    settings.cells.set_ch(cell, "s");
    cell.bg = {255, 0, 0, 255};
    cell.fg = {255, 255, 255, 0};
    std::string buff {""};
    c_render_internals::generate_ansi(settings, cell, last_cell, buff, cont);
    EXPECT_EQ(buff, "\x1b[39;48;2;255;0;0ms");
}
TEST_F(Render, generate_ansiNoCh){
    core::c_cell cell;
    core::c_cell last_cell;
    std::string buff {""};
    c_render_internals::generate_ansi(settings, cell, last_cell, buff, cont);
    EXPECT_EQ(buff, " ");
}
TEST_F(Render, generate_ansiSkipBg){
    core::c_cell cell;
    core::c_cell last_cell;
    settings.cells.set_ch(cell, "s");
    cell.bg = {255, 0, 0, 255};
    cell.fg = {255, 255, 255, 255};
    last_cell.bg = {255, 0, 0, 255};
    std::string buff {""};
    c_render_internals::generate_ansi(settings, cell, last_cell, buff, cont);
    EXPECT_EQ(buff, "\x1b[38;2;255;255;255ms");
}
TEST_F(Render, generate_ansiSkipFg){
    core::c_cell cell;
    core::c_cell last_cell;
    settings.cells.set_ch(cell, "s");
    cell.bg = {255, 0, 0, 255};
    cell.fg = {255, 255, 255, 255};
    last_cell.fg = {255, 255, 255, 255};
    std::string buff {""};
    c_render_internals::generate_ansi(settings, cell, last_cell, buff, cont);
    EXPECT_EQ(buff, "\x1b[48;2;255;0;0ms");
}
TEST_F(Render, generate_ansiSkipFgIsSpace){
    core::c_cell cell;
    core::c_cell last_cell;
    settings.cells.set_ch(cell, " ");
    cell.bg = {255, 0, 0, 255};
    cell.fg = {255, 255, 255, 255};
    std::string buff {""};
    c_render_internals::generate_ansi(settings, cell, last_cell, buff, cont);
    EXPECT_EQ(buff, "\x1b[48;2;255;0;0m ");
}
// Render Uitls
TEST(RenderUtils, generate_colorsStanderd){
    std::array<std::string, 256> colors;
    c_render_internals::generate_colors(colors);
    EXPECT_EQ(colors[255], "255;");
    EXPECT_EQ(colors[0], "0;");
    EXPECT_EQ(colors[120], "120;");
}
TEST(RenderUtils, generate_stylesStanderd){
    std::array<std::string, 128> styles;
    c_render_internals::generate_styles(styles);
    EXPECT_EQ(styles[styles::BOLD], "1;");
    EXPECT_EQ(styles[styles::BOLD | styles::ITALIC], "1;3;");
}
TEST(RenderUtils, generate_negative_stylesStanderd){
    std::array<std::string, 128> styles;
    c_render_internals::generate_negative_styles(styles);
    EXPECT_EQ(styles[styles::BOLD], "22;");
    EXPECT_EQ(styles[styles::BOLD | styles::ITALIC], "22;23;");
}

// Full Integration
TEST_F(Render, IntegrationStanderd){
    core::c_surface& surf = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 0));
    fill_ch(settings, surf, "#");
    render->flip({0, 0, 2, 2});
    EXPECT_EQ(written, "\x1B[?25l\x1B[1;1H##\x1B[2;1H##\x1B[0m\x1B[?25h\x1B[1;1H");
    render->flip({0, 0, 2, 2});
    EXPECT_EQ(written, "\x1B[?25l\x1B[0m\x1B[?25h\x1B[1;1H");
};
TEST_F(Render, IntegrationmultiCell){
    core::c_surface&  surf = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 0));
    fill_ch(settings, surf, "#");
    core::c_multi_cell mc {"そ", {-1, -1}, {-1, -1}, 2};
    int idx = settings.cells.set_multi_cell(surf.surface[0], mc);
    settings.cells.set_multi_cell_idx(surf.surface[1], idx);
    render->flip({0, 0, 2, 2});
    EXPECT_EQ(written, "\x1B[?25l\x1B[1;1Hそ\x1B[2;1H##\x1B[0m\x1B[?25h\x1B[1;1H");
};
TEST_F(Render, IntegrationmultiCellPartal){
    core::c_surface&  surf = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 0));
    fill_ch(settings, surf, "#");
    core::c_multi_cell mc {"そ", {-1, -1}, {-1, -1}, 2};
    int idx = settings.cells.set_multi_cell(surf.surface[0], mc);
    settings.cells.set_multi_cell_idx(surf.surface[1], idx);

    core::c_surface& surf2 = settings.surfaces.at(settings.surfaces.add({2, 2}, {1, 0}, 1));
    fill_ch(settings, surf2, "%");
    settings.surfaces.sort();

    render->flip({0, 0, 2, 2});
    EXPECT_EQ(written, "\x1B[?25l\x1B[1;1H %\x1B[2;1H#%\x1B[0m\x1B[?25h\x1B[1;1H");
};
TEST_F(Render, IntegrationmultiCellZeroWidth){
    core::c_surface&  surf = settings.surfaces.at(settings.surfaces.add({2, 2}, {0, 0}, 0));
    fill_ch(settings, surf, "#");
    core::c_multi_cell mc {"zerowidthstuff", {-1, -1}, {-1, -1}, 2};
    int idx = settings.cells.set_multi_cell(surf.surface[0], mc);
    surf.surface[0].flags |= flags::ZERO_WIDTH | flags::DRAW_OVER;
    settings.cells.set_multi_cell_idx(surf.surface[1], idx);
    surf.surface[1].flags |= flags::ZERO_WIDTH | flags::DRAW_OVER;

    settings.surfaces.sort();

    render->flip({0, 0, 2, 2});
    EXPECT_EQ(written, "\x1B[?25l\x1B[1;1Hzerowidthstuff  \x1B[2;1H##\x1B[0m\x1B[?25h\x1B[1;1H");
};
