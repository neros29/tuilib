#include <gtest/gtest.h>
#include "../../src/core/core_types.h"


TEST(c_cell, get_ch){
    core::c_cell cell;
    cell.ch |= 'a';
    core::c_cells cell_funcs;
    EXPECT_EQ("a", cell_funcs.get_ch(cell));
}
TEST(c_cell, set_ch){
    core::c_cell cell;
    core::c_cells cell_funcs;
    cell_funcs.set_ch(cell, "a");
    EXPECT_EQ(static_cast<uint64_t>(0 | 'a'), cell.ch);
}
TEST(c_cell, SetAndGetLongCh){
    core::c_cell cell;
    core::c_cells cell_funcs;
    cell_funcs.set_ch(cell, "123456789");
    EXPECT_EQ("123456789", cell_funcs.get_ch(cell));
}
TEST(c_cell, set_chSmall){
    core::c_cell cell;
    core::c_cells cell_funcs;
    cell_funcs.set_ch(cell, ' ');
    EXPECT_EQ(" ", cell_funcs.get_ch(cell));
}
TEST(c_cell, is_space){
    core::c_cell cell;
    core::c_cells cell_funcs;
    cell_funcs.set_ch(cell, ' ');
    EXPECT_TRUE(cell_funcs.is_space(cell));
}
TEST(c_cell, is_spaceWide){
    core::c_cell cell;
    core::c_cells cell_funcs;
    cell_funcs.set_ch(cell, "　");
    EXPECT_TRUE(cell_funcs.is_space(cell));
}
TEST(c_cell, is_spaceNewLine){
    core::c_cell cell;
    core::c_cells cell_funcs;
    cell_funcs.set_ch(cell, "\n");
    EXPECT_TRUE(!cell_funcs.is_space(cell));
}
TEST(c_cell, is_spaceTab){
    core::c_cell cell;
    core::c_cells cell_funcs;
    cell_funcs.set_ch(cell, "\t");
    EXPECT_TRUE(!cell_funcs.is_space(cell));
}
TEST(c_cell, setAndGetUnicode){
    core::c_cell cell;
    core::c_cells cell_funcs;
    cell_funcs.set_ch(cell, "そ");
    EXPECT_EQ("そ", cell_funcs.get_ch(cell));
}
TEST(c_cell, clear){
    core::c_cell cell;
    core::c_cells cell_funcs;
    cell.fg = {255, 0, 0, 50};
    cell.bg = {255, 0, 0, 50};
    cell_funcs.set_ch(cell, "c");
    cell.flags = 5;
    cell.style = 5;
    core::c_cell empty_cell;
    cell.clear();
    EXPECT_EQ(empty_cell, cell);
}
