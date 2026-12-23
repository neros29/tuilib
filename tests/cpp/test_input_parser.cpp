#include <array>
#include <cstddef>
#include <gtest/gtest.h>
#include <string>
#include <unordered_map>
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
    EXPECT_EQ(idx, 17);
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
    EXPECT_EQ(idx, 17);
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
    EXPECT_EQ(idx, 8);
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
// Input integration
struct InputParserTestCase {
    std::vector<std::string> input;
    std::vector<Event> expected_events;
    std::array<int, 2> expected_mouse_cords;
    // You can even add a name for the test to make debugging easier
    std::string test_name;
};

class InputIntegration : public ::testing::TestWithParam<InputParserTestCase> {
private:
    drivers::driver driver;
    core::c_surfaces surfs;
    core::c_cells cells;
    core::c_settings settings;
    core::c_input_parser input_parser;
public:
    std::string to_read;
    int timed_out = -1;
    InputIntegration(): settings(driver, surfs, cells, 0), input_parser(settings){
        driver.poll_read_func = [this](int timeout_ms){timed_out = timeout_ms;return to_read;};
    }
protected:
        // This is the logic that runs for EVERY test case in your list
    void RunIntegrationTest(const InputParserTestCase& param) {
        std::vector<Event> results;
        std::array<int, 2> mouse_cords;
        std::string error_str;
        for (size_t i = 0; i < param.input.size(); i ++){
            to_read = param.input[i];
            core::c_events events = input_parser.wait_events(5);
            mouse_cords = events.mouse_cords;
            for (Event e: events.events){
                error_str.append(std::to_string(e));
                error_str.append(", ");
                results.push_back(e);
            }
        }
        EXPECT_EQ(results, param.expected_events)
            << "Results: '" << error_str << "'";
        EXPECT_EQ(mouse_cords, param.expected_mouse_cords);
}
};

struct NameGenerator {
    template <typename T>
    std::string operator()(const T& info) {
        static std::unordered_map<std::string, int> names;
        auto it = names.find(info.param.test_name);
        if (it == names.end()){
            names[info.param.test_name] = 0;
            return info.param.test_name;
        }
        names[info.param.test_name] += 1;
        return info.param.test_name + "_" + std::to_string(names[info.param.test_name]);
    }
};
static Event make_event(Kind kind, std::string text, Key k = Key::NONE, KeyModifiers mod = KeyModifiers::NONE){
    return Event{kind, mod, text, k, Type::Local, {-1, -1}, KeyState::Press};
}
static Event make_event(Kind kind, Key k, KeyModifiers mod = KeyModifiers::NONE){
    return Event{kind, mod, "", k, Type::Local, {-1, -1}, KeyState::Press};
}
static std::vector<InputParserTestCase> test_cases {
    {{"a"}, {make_event(Kind::Text, "a", Key::K_A)}, {-1, -1}, "LowerCaseASCII"},
    {{"A"}, {make_event(Kind::Text, "A", Key::K_A)}, {-1, -1}, "UpperCaseASCII"},
    {{"ab"}, {make_event(Kind::Text, "a", Key::K_A), make_event(Kind::Text, "b", Key::K_B)}, {{-1, -1}}, "MultipleASCII"},
    {{"ø"}, {make_event(Kind::Text, "ø")}, {{-1, -1}}, "Unicode"},
    {{"e\u0301"}, {make_event(Kind::Text, "e\u0301", Key::K_E)}, {{-1, -1}}, "ZeroWidthModifer"},
    {{"👍"}, {make_event(Kind::Text, "👍")}, {{-1, -1}}, "UnicodeEmoji"},
    {{"\x80 "},{make_event(Kind::Text, " ", Key::SPACE)}, {{-1, -1}}, "UnknownSeq"},
    {{"\xff "},{make_event(Kind::Text, " ", Key::SPACE)}, {{-1, -1}}, "UnknownSeq"},
    {{"\r"}, {make_event(Kind::Key, Key::ENTER)}, {{-1, -1}}, "ENTER"},
    {{"\t"}, {make_event(Kind::Key, Key::TAB)}, {{-1, -1}}, "TAB"},
    //
    {{"\x08"}, {make_event(Kind::Key, Key::BACKSPACE)}, {{-1, -1}}, "BACKSPACE"},
    {{"\x7f"}, {make_event(Kind::Key, Key::BACKSPACE)}, {{-1, -1}}, "BACKSPACE"},

    // events.append((["\x00"}, {make_event(Kind::Key, Key::SPACE, KeyModifiers::ctrl)}, {{-1, -1}}, "Test"},
    {{"\x01"}, {make_event(Kind::Key, Key::K_A, KeyModifiers::CTRL)}, {{-1, -1}}, "CTRL_A"},

    {{"0", "1", "9"}, {make_event(Kind::Text, "0", Key::K_0), make_event(Kind::Text, "1", Key::K_1),  make_event(Kind::Text, "9", Key::K_9)}, {{-1, -1}}, "Numbers"},

    // events.append((["\x1b"}, {make_event(Kind::Key, Key::Escape)}, {{-1, -1}}, "Test"},
    {{"\x1b", "a"}, {make_event(Kind::Key, Key::K_A, KeyModifiers::ALT)}, {{-1, -1}}, "ALT_A"},
    {{"\x1bx"}, {make_event(Kind::Key, Key::K_X, KeyModifiers::ALT)}, {{-1, -1}}, "ALT_X"},
    {{"\x1b\x1bOA"}, {make_event(Kind::Key, Key::UP, KeyModifiers::ALT)}, {{-1, -1}}, "ALT_UP"},
    {{"\x1b\x7f"}, {make_event(Kind::Key, Key::BACKSPACE, KeyModifiers::ALT)}, {{-1, -1}}, "ALT_BACKSPACE"},
    {{"\x1b\r"}, {make_event(Kind::Key, Key::ENTER, KeyModifiers::ALT)}, {{-1, -1}}, "ALT_ENTER"},
    {{"\x1bOA"}, {make_event(Kind::Key, Key::UP)}, {{-1, -1}}, "UP"},
    {{"\x1b[A"}, {make_event(Kind::Key, Key::UP)}, {{-1, -1}}, "UP"},

    {{"\x1b[A\x1b[A"}, {make_event(Kind::Key, Key::UP), make_event(Kind::Key, Key::UP)}, {{-1, -1}}, "MultipleUP"},
    {{"\x1b[", "A"}, {make_event(Kind::Key, Key::UP)}, {{-1, -1}}, "SplitUP"},
    {{"\x1b", "[", "A"}, {make_event(Kind::Key, Key::UP)}, {{-1, -1}}, "SplitUP"},

    {{"\x1b[7~"}, {make_event(Kind::Key, Key::HOME)}, {{-1, -1}}, "HOME"},
    {{"\x1b[1~"}, {make_event(Kind::Key, Key::HOME)}, {{-1, -1}}, "HOME"},
    {{"\x1bOH"}, {make_event(Kind::Key, Key::HOME)}, {{-1, -1}}, "HOME"},
    {{"\x1b[H"}, {make_event(Kind::Key, Key::HOME)}, {{-1, -1}}, "HOME"},

    {{"\x1b[8~"}, {make_event(Kind::Key, Key::END)}, {{-1, -1}}, "END"},
    {{"\x1b[4~"}, {make_event(Kind::Key, Key::END)}, {{-1, -1}}, "END"},
    {{"\x1bOF"}, {make_event(Kind::Key, Key::END)}, {{-1, -1}}, "END"},
    {{"\x1b[F"}, {make_event(Kind::Key, Key::END)}, {{-1, -1}}, "END"},

    {{"\x1b[6~"}, {make_event(Kind::Key, Key::PAGE_DOWN)}, {{-1, -1}}, "PAGE_DOWN"},
    {{"\x1b[5~"}, {make_event(Kind::Key, Key::PAGE_UP)}, {{-1, -1}}, "PAGE_UP"},
    {{"\x1b[3~"}, {make_event(Kind::Key, Key::DELETE)}, {{-1, -1}}, "DELETE"},
    {{"\x1b[2~"}, {make_event(Kind::Key, Key::INSERT)}, {{-1, -1}}, "INSERT"},

    {{"\x1b[15~"}, {make_event(Kind::Key, Key::F5)}, {{-1, -1}}, "F5"},
    {{"\x1bOS"}, {make_event(Kind::Key, Key::F4)}, {{-1, -1}}, "F4"},
    {{"\x1b[1;5C"},{make_event(Kind::Key, Key::RIGHT, KeyModifiers::CTRL)}, {{-1, -1}}, "CTRL_RIGHT"},
    {{"\x1b[1;2A"},{make_event(Kind::Key, Key::UP, KeyModifiers::SHIFT)}, {{-1, -1}}, "SHIFT_UP"},
    {{"\x1b[1;3D"},{make_event(Kind::Key, Key::LEFT, KeyModifiers::ALT)}, {{-1, -1}}, "ALT_LEFT"},
    {{"\x1b[1;10A"},{make_event(Kind::Key, Key::UP, KeyModifiers::SHIFT | KeyModifiers::SUPER)}, {{-1, -1}}, "SHIFT_SUPER_UP"},
    {{"\x1b[3;5~"},{make_event(Kind::Key, Key::DELETE, KeyModifiers::CTRL)}, {{-1, -1}}, "CTRL_DELETE"},
    {{"\x1b[15;2~"},{make_event(Kind::Key, Key::F5, KeyModifiers::SHIFT)}, {{-1, -1}}, "SHIFT_F5"},
    {{"\x1b[Z"}, {make_event(Kind::Key, Key::TAB, KeyModifiers::SHIFT)}, {{-1, -1}}, "SHIFT_TAB"},

    {{"\x1b[Z", "xyz"}, {make_event(Kind::Key, Key::TAB, KeyModifiers::SHIFT), make_event(Kind::Text, "x", Key::K_X), make_event(Kind::Text, "y", Key::K_Y), make_event(Kind::Text, "z", Key::K_Z)}, {{-1, -1}}, "SHIFT_TAB_ASCII"},
    {{"\x1b[99z", "a"}, {make_event(Kind::Text, "a", Key::K_A)}, {{-1, -1}}, "UnknownSeq"},
    {{std::string{'\x0'}, "a"}, {make_event(Kind::Key, Key::SPACE, KeyModifiers::CTRL), make_event(Kind::Text, "a", Key::K_A)}, {{-1, -1}}, "CTRL_SPACE"},
    //
    // events.append((["\x1b[I"} / "\x1b[O" , Focus in / Focus out },
    {{"\x1b[<0;10;5M", "\x1b[<0;10;5m"}, {make_event(Kind::Key, Key::MOUSE_LEFT), make_event(Kind::Key, Key::MOUSE_LEFT)}, {10, 5}, "MouseInput"},
    {{"\x1b[200~hi\x1b[201~"} , {make_event(Kind::Paste, "hi")}, {{-1, -1}}, "Paste"},
    {{"\x1b[200~a\x1b[Ab\x1b[201~"} , {make_event(Kind::Paste, "a\x1b[Ab")}, {{-1, -1}}, "PasteWithEsc"},
    // events.append((["\x1b[12;40R"} , Cursor position report row 12, col 40 (not a key) },
    // events.append((["\x1b}0;title\x07"} , skipped (not a key); following input still works },
    // events.append((["\x1b}0;title\x1b\\"} , skipped (ST-terminated) },
    {{"\x1b[99999999999za"} ,{make_event(Kind::Text, "a", Key::K_A)}, {{-1, -1}}, "InvalidCsi"},
    // {{"\xF0z"} ,{make_event(Kind::Text, "z", Key::K_Z)}, {{-1, -1}}, "InvalidSeq"},
    // {{"\xE2\xA2z", "a"} ,{make_event(Kind::Text, "z", Key::K_Z)}, {{-1, -1}}, "InvalidSeq"},
    // {{"\x1bO", "P", "z"} ,{make_event(Kind::Text, "z", Key::K_Z)}, {{-1, -1}}, "InvalidSeq"},
    // {{"\x1b\xC3\xB8z"} ,{make_event(Kind::Text, "z", Key::K_Z)}, {{-1, -1}}, "InvalidSeq"},
    // events.append((["\x1b[1;5P"}, {make_event(Kind::Key, Key::F1, "modifer": pytui.modifers.ctrl)}, {{-1, -1}}, "Test"},
    // events.append((["\x1b["} + 300 digits , abandoned after the length cap },
    // events.append((["\x1b["} then silence 300 ms , pending sequence discarded },
    // events.append((["\x1bOp"} (keypad 0) , ignored or mapped, but not a jam },
    {{"\n"}, {make_event(Kind::Key, Key::K_J, KeyModifiers::CTRL)}, {{-1, -1}}, "CTRL_J"},
};
// In your instantiation:
INSTANTIATE_TEST_SUITE_P(
    InputParser,
    InputIntegration,
    ::testing::ValuesIn(test_cases),
    NameGenerator()                       // The magic that applies the name
);
TEST_P(InputIntegration, Executes_inputIntegration) {
    RunIntegrationTest(GetParam());
}
