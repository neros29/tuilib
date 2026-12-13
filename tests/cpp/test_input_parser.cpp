#include <array>
#include <cstddef>
#include <gtest/gtest.h>
#include <vector>
#include "../../src/core/input_parser/c_input_parser.h"
#include "../../include/tuilib_types.h"


using namespace c_input_parser_internals;


class InputParser : public ::testing::Test {
protected:
    // This runs BEFORE every single TEST_F
    void SetUp() override {
        events.clear();
        state = State::Ground;
        data.clear();
        // Initialize the map with standard keys so we don't repeat this in every test
        context.csi_map = {
            {make_key(1, 'A'), Key::UP},
            {make_key(1, 'B'), Key::DOWN},
            {make_key(2, '~'), Key::INSERT},
        };
        context.ss3_map = {
            {'A', Key::UP},
            {'B', Key::DOWN},
            {'~', Key::INSERT},
        };
        context.ctrl_map = {
            {'\x1', {Key::K_A, static_cast<int>(KeyModifiers::CTRL)}}
        };
    }
    InputParser(): data(events){}

    Context context;
    State state;
    std::vector<Event> events;
    Data data;
};

// Testing csi
TEST_F(InputParser, csiStandard){
    size_t idx = csi("[A", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 2);
    Event c{
        .kind = Kind::Key,
        .modifier = KeyModifiers::NONE,
        .text = "",
        .key = Key::UP
    };
    EXPECT_EQ(data.event, c);
}
TEST_F(InputParser, csiModifer){
    size_t idx = csi("[1;5A", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 5);
    Event c{
        .kind = Kind::Key,
        .modifier = KeyModifiers::CTRL,
        .text = "",
        .key = Key::UP
    };
    EXPECT_EQ(data.event, c);
}
TEST_F(InputParser, csiInsert){
    size_t idx = csi("[2~", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 3);
    Event c{
        .kind = Kind::Key, 
        .modifier = KeyModifiers::NONE, 
        .text = "", 
        .key = Key::INSERT
    };
    EXPECT_EQ(data.event, c);
}
TEST_F(InputParser, csiUnknown){
    size_t idx = csi("[181818181~", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 11);
    Event c{
        .kind = Kind::Text, 
        .modifier = KeyModifiers::NONE, 
        .text = "", 
        .key = Key::NONE
    };
    EXPECT_EQ(data.event, c);
}
TEST_F(InputParser, csiIndex){
    size_t idx = csi("[2~A", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 3);
    Event c{
        .kind = Kind::Key, 
        .modifier = KeyModifiers::NONE, 
        .text = "", 
        .key = Key::INSERT
    };
    EXPECT_EQ(data.event, c);
}
TEST_F(InputParser, csiPart){
    state = State::Csi;
    size_t idx = csi("[2", state, data, context, 0);
    EXPECT_EQ(state, State::Csi);
    EXPECT_EQ(idx, 0);
    EXPECT_TRUE(data.exit);
}
TEST_F(InputParser, csiPaste){
    size_t idx = csi("[200~", state, data, context, 0);
    EXPECT_EQ(state, State::Paste);
    EXPECT_EQ(idx, 5);
}
// csi mouse input
TEST_F(InputParser, csiMouseStanerd){
    state = State::Csi;
    size_t idx = csi("[<0;5;10m", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 9);
    Event c{
        .kind = Kind::Key, 
        .text = "", 
        .key = Key::MOUSE_LEFT, 
        .type = Type::Local, 
        .mouse_cords = {-1, -1}, 
        .state = KeyState::Release
    };
    EXPECT_EQ(data.event, c);
    std::array<int, 2> expected {5, 10};
    EXPECT_EQ(data.mouse_cords, expected);
}

TEST_F(InputParser, csiMousePresesed){
    state = State::Csi;
    size_t idx = csi("[<0;5;10M", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 9);
    Event c{.kind = Kind::Key,
        .modifier = KeyModifiers::NONE,
        .text = "",
        .key = Key::MOUSE_LEFT,
        .type =Type::Local,
        .mouse_cords = {-1, -1},
        .state = KeyState::Press
    };
    EXPECT_EQ(data.event, c);
    std::array<int, 2> expected {5, 10};
    EXPECT_EQ(data.mouse_cords, expected);
}
TEST_F(InputParser, csiMouseReleased){
    state = State::Csi;
    size_t idx = csi("[<0;5;10m", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 9);
    Event c{.kind = Kind::Key,
        .modifier = KeyModifiers::NONE,
        .text = "",
        .key = Key::MOUSE_LEFT,
        .type =Type::Local,
        .mouse_cords = {-1, -1},
        .state = KeyState::Release
    };
    EXPECT_EQ(data.event, c);
    std::array<int, 2> expected {5, 10};
    EXPECT_EQ(data.mouse_cords, expected);
}
TEST_F(InputParser, csiMouseModifed){
    state = State::Csi;
    size_t idx = csi("[<20;5;10m", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 10);
    Event c{.kind = Kind::Key,
        .modifier = KeyModifiers::SHIFT | KeyModifiers::CTRL,
        .text = "",
        .key = Key::MOUSE_LEFT,
        .type =Type::Local,
        .mouse_cords = {-1, -1},
        .state = KeyState::Release
    };
    EXPECT_EQ(data.event, c);
    std::array<int, 2> expected {5, 10};
    EXPECT_EQ(data.mouse_cords, expected);
}

// Testing paste
TEST_F(InputParser, pasteStandard){
    size_t idx = paste("Hello world\x1b[201~", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 16);
    Event c{
        .kind = Kind::Paste,
        .modifier = KeyModifiers::NONE,
        .text = "Hello world",
        .key = Key::NONE
    };
    EXPECT_EQ(data.event, c);
}
TEST_F(InputParser, pasteContainsEsc){
    size_t idx = paste("Hello\x1bworld\x1b[201~", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 16);
    Event c{
        .kind = Kind::Paste,
        .modifier = KeyModifiers::NONE,
        .text = "Hello\x1bworld",
        .key = Key::NONE
    };
    EXPECT_EQ(data.event, c);
}
TEST_F(InputParser, pastePart){
    state = State::Paste;
    size_t idx = paste("Hello\x1bworld", state, data, context, 0);
    EXPECT_EQ(state, State::Paste);
    EXPECT_EQ(idx, 0);
    EXPECT_TRUE(data.exit);
}
TEST_F(InputParser, pasteShort){
    state = State::Paste;
    size_t idx = paste("hi\x1b[201~", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 7);
    Event c{
        .kind = Kind::Paste,
        .modifier = KeyModifiers::NONE,
        .text = "hi",
        .key = Key::NONE
    };
    EXPECT_EQ(data.event, c);
}

// Testing ss3
TEST_F(InputParser, ss3Standerd){
    size_t idx = ss3("OA", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 2);
    Event c{
        .kind = Kind::Key,
        .modifier = KeyModifiers::NONE,
        .text = "",
        .key = Key::UP
    };
    EXPECT_EQ(data.event, c);
}
TEST_F(InputParser, ss3Unknown){
    size_t idx = ss3("OC", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 2);
    Event c{
        .kind = Kind::Text,
        .modifier = KeyModifiers::NONE,
        .text = "",
        .key = Key::NONE
    };
    EXPECT_EQ(data.event, c);
}
TEST_F(InputParser, ss3Exit){
    state = State::Ss3;
    size_t idx = ss3("O", state, data, context, 0);
    EXPECT_EQ(state, State::Ss3);
    EXPECT_EQ(idx, 0);
    EXPECT_TRUE(data.exit);
}
// Testing uf8
TEST_F(InputParser, utf8Standard){
    size_t idx = utf8("そ", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 3);
    Event c{
        .kind = Kind::Text,
        .modifier = KeyModifiers::NONE,
        .text = "そ",
        .key = Key::NONE
    };
    EXPECT_EQ(data.event, c);
}
TEST_F(InputParser, utf8Exit){
    state = State::Utf8;
    size_t idx = utf8("\xC3", state, data, context, 0);
    EXPECT_EQ(state, State::Utf8);
    EXPECT_EQ(idx, 0);
    EXPECT_TRUE(data.exit);
}
TEST_F(InputParser, utf8Zerowidth){
    data.event.text = "e";
    size_t idx = utf8("\u0301", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 2);
    Event c{
        .kind = Kind::Text,
        .modifier = KeyModifiers::NONE,
        .text = "e\u0301",
        .key = Key::NONE
    };
    EXPECT_EQ(data.event, c);
}

// Testing ground
TEST_F(InputParser, groundStandardASCII){
    size_t idx = ground("a", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 1);
    Event c{
        .kind = Kind::Text,
        .modifier = KeyModifiers::NONE,
        .text = "a",
        .key = Key::K_A
    };
    EXPECT_EQ(data.event, c);
}
TEST_F(InputParser, groundModifiedASCII){
    data.event.modifier = KeyModifiers::ALT;
    size_t idx = ground("a", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 1);
    Event c{
        .kind = Kind::Key,
        .modifier = KeyModifiers::ALT,
        .text = "",
        .key = Key::K_A
    };
    EXPECT_EQ(data.event, c);
}
TEST_F(InputParser, groundUpperASCII){
    size_t idx = ground("A", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 1);
    Event c{
        .kind = Kind::Text,
        .modifier = KeyModifiers::NONE,
        .text = "A",
        .key = Key::K_A
    };
    EXPECT_EQ(data.event, c);
}
TEST_F(InputParser, groundPushFromASCII){
    Event r{
        .kind = Kind::Text,
        .modifier = KeyModifiers::NONE,
        .text = "a",
        .key = Key::K_A
    };
    data.event = r;
    size_t idx = ground("A", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 1);
    Event c{
        .kind = Kind::Text,
        .modifier = KeyModifiers::NONE,
        .text = "A",
        .key = Key::K_A
    };
    EXPECT_EQ(data.event, c);
    EXPECT_EQ(events[0], r);
}
TEST_F(InputParser, groundStanderdESC){
    size_t idx = ground("\x1b", state, data, context, 0);
    EXPECT_EQ(state, State::Esc);
    EXPECT_EQ(idx, 0);
}
TEST_F(InputParser, groundPushFromESC){
    Event r{
        .kind = Kind::Text,
        .modifier = KeyModifiers::NONE,
        .text = "a",
        .key = Key::K_A
    };
    data.event = r;
    size_t idx = ground("\x1b", state, data, context, 0);
    EXPECT_EQ(state, State::Esc);
    EXPECT_EQ(idx, 0);
    EXPECT_EQ(events[0], r);
}
TEST_F(InputParser, groundStandardCtrl){
    size_t idx = ground("\x1", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 1);
    Event c{
        .kind = Kind::Key,
        .modifier = KeyModifiers::CTRL,
        .text = "",
        .key = Key::K_A
    };
    EXPECT_EQ(data.event, c);
}
TEST_F(InputParser, groundAltCtrl){
    data.event.modifier = KeyModifiers::ALT;
    size_t idx = ground("\x1", state, data, context, 0);
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 1);
    Event c{
        .kind = Kind::Key,
        .modifier = KeyModifiers::CTRL | KeyModifiers::ALT,
        .text = "",
        .key = Key::K_A
    };
    EXPECT_EQ(data.event, c);
}
TEST_F(InputParser, groundUtf8){
    size_t idx = ground("\xC3", state, data, context, 0);
    EXPECT_EQ(state, State::Utf8);
    EXPECT_EQ(idx, 0);
}
TEST_F(InputParser, groundUnknown){
    size_t idx = ground("\x2", state, data, context, 0); // \x2 is a ctrl key that is not mapped in this test environment.
    EXPECT_EQ(state, State::Ground);
    EXPECT_EQ(idx, 1);
    Event c{
        .kind = Kind::Text,
        .modifier = KeyModifiers::NONE,
        .text = "",
        .key = Key::NONE
    };
    EXPECT_EQ(data.event, c);
}
