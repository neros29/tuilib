#include <gtest/gtest.h>
#include "../../src/core/core_types.h"
#include "../../src/core/render/c_render.h"
#include "../../src/core/utils/utils.h"
#include "../../include/tuilib_types.h"

// TEST(Render, renderStanerderd){
//     core::c_surfaces surfs;
//     surfs.add({2, 2}, "#", 0, {0, 0});
//     surfs.sort();
//
//     std::array<size_t, 2> size {4, 4};
//
//     std::vector<core::c_cell> screen;
//     core::c_cell cell;
//     cell.set_ch(" ");
//     screen.assign(size[0] * size[1], cell);
//
//     c_render_internals::render(surfs, size, screen);
//     EXPECT_EQ(screen[0].get_ch(), "#");
//     EXPECT_EQ(screen[1 * 4 + 1].get_ch(), "#");
//     EXPECT_EQ(screen[1 * 4 + 2].get_ch(), " ");
//     EXPECT_EQ(screen[3 * 4 + 3].get_ch(), " ");
// }
// TEST(Render, renderLayerd){
//     core::c_surfaces surfs;
//     core::c_surface* surf1 = surfs.add({2, 2}, "#", 0, {0, 0});
//     surf1->surface[0].set_style(styles::BOLD);
//     core::c_surface* surf2 = surfs.add({2, 2}, "%", 1, {0, 0});
//     surf2->surface[0].set_style(styles::UNDERLINE);
//     surfs.sort();
//
//     std::array<size_t, 2> size {4, 4};
//
//     std::vector<core::c_cell> screen;
//     core::c_cell cell;
//     cell.set_ch(" ");
//     screen.assign(size[0] * size[1], cell);
//
//     c_render_internals::render(surfs, size, screen);
//     EXPECT_EQ(screen[0].get_ch(), "%");
//     EXPECT_EQ(screen[0].get_style(), styles::UNDERLINE);
//     EXPECT_EQ(screen[1 * 4 + 1].get_ch(), "%");
// }
// TEST(Render, renderBgAlpha){
//     core::c_surfaces surfs;
//     core::c_surface* surf1 = surfs.add({2, 2}, "#", 0, {0, 0});
//     surf1->surface[0].set_bg(255, 0, 0, 50);
//     core::c_surface* surf2 = surfs.add({2, 2}, "%", 1, {0, 0});
//     surf2->surface[0].set_bg(0, 255, 0, 100);
//     surfs.sort();
//
//     std::array<size_t, 2> size {4, 4};
//
//     std::vector<core::c_cell> screen;
//     core::c_cell cell;
//     cell.set_ch(" ");
//     screen.assign(size[0] * size[1], cell);
//     c_render_internals::render(surfs, size, screen);
//     EXPECT_EQ(screen[0].get_ibg(), core_utils::c_blend_colors(surf2->surface[0].get_ibg(), surf1->surface[0].get_ibg(), surf2->surface[0].get_ibga()));
// }
// TEST(Render, renderFgAlpha){
//     core::c_surfaces surfs;
//     core::c_surface* surf1 = surfs.add({2, 2}, "#", 0, {0, 0});
//     surf1->surface[0].set_bg(255, 0, 0, 50);
//     core::c_surface* surf2 = surfs.add({2, 2}, "%", 1, {0, 0});
//     surf1->surface[0].set_bg(0, 255, 0, 0);
//     surf2->surface[0].set_fg(0, 255, 0, 100);
//     surfs.sort();
//
//     std::array<size_t, 2> size {4, 4};
//
//     std::vector<core::c_cell> screen;
//     core::c_cell cell;
//     cell.set_ch(" ");
//     screen.assign(size[0] * size[1], cell);
//     c_render_internals::render(surfs, size, screen);
//     EXPECT_EQ(screen[0].get_ifg(), core_utils::c_blend_colors(surf2->surface[0].get_ifg(), surf1->surface[0].get_ibg(), surf2->surface[0].get_ifga()));
// }


// TEST(Render, genrate_ansiStandard){
//     core::c_cell c{{255, 0, 0, 255}, {255, 255, 255, 255}, "s", 0, 0};
//     std::string buff {""};
//     c_render_internals::genrate_ansi(c, buff);
//     EXPECT_EQ(buff, "\x1b[0;38;2;255;255;255;48;2;255;0;0ms");
// }
// TEST(Render, genrate_ansiStyle){
//     core::c_cell c{{255, 0, 0, 255}, {255, 255, 255, 255}, "s", styles::BOLD, 0};
//     std::string buff {""};
//     c_render_internals::genrate_ansi(c, buff);
//     EXPECT_EQ(buff, "\x1b[0;38;2;255;255;255;48;2;255;0;0;1ms");
// }
// TEST(Render, genrate_ansiNBg){
//     core::c_cell c{{255, 0, 0, 0}, {255, 255, 255, 255}, "s", 0, 0};
//     std::string buff {""};
//     c_render_internals::genrate_ansi(c, buff);
//     EXPECT_EQ(buff, "\x1b[0;38;2;255;255;255ms");
// }
