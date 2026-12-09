#include <bitset>
#include <array>
#include <vector>
#include <gtest/gtest.h>
#include "../../src/core/utils/utils.h"
struct ParserTestCase {
    std::string input;
    std::vector<uint16_t> expected_results;
    std::array<char, 2> expected_chars;
    std::bitset<24> expected_seps;
    // You can even add a name for the test to make debugging easier
    std::string test_name;
};
class prase_csi_dataParmTest : public ::testing::TestWithParam<ParserTestCase> {
protected:
    // This is the logic that runs for EVERY test case in your list
    void RunParserTest(const ParserTestCase& param) {
        std::vector<uint16_t> results;
        std::bitset<24> seps;
        std::array<char, 2> ch_results = core_utils::parse_csi_data(param.input, results, seps);
        if (ch_results[1] != '\0'){
            EXPECT_EQ(results, param.expected_results); // this is undefined since the parser is supposed to fail.
        }
        EXPECT_EQ(ch_results, param.expected_chars);
        if (ch_results[1] != '\0'){ // this is undefined since the parser is supposed to fail.
            EXPECT_EQ(seps, param.expected_seps);
        }
    }
};
struct NameGenerator {
    template <typename T>
    std::string operator()(const T& info) const {
        return info.param.test_name; // Returns the string you defined in your struct!
    }
};
std::vector<ParserTestCase> test_cases = {
    {"A",                    {},           {'\0', 'A'},  std::bitset<24>("0"),              "OnlyEndChar"},
    {"6:5;5:6~",             {6, 5, 5, 6}, {'\0', '~'},  std::bitset<24>("101"),            "Separators"},
    {"<4~",                  {4},          {'<', '~'},   std::bitset<24>("0"),              "PrivateMarker"},
    {";~",                   {0, 0},       {'\0', '~'},  std::bitset<24>("0"),              "NullParameters"},
    {";0",                   {},           {'\0', '\0'}, std::bitset<24>("0"),              "InvaliedSequence"}, // should fail
    {"1;5B",                 {1, 5},       {'\0', 'B'},  std::bitset<24>("0"),              "ModifiedArrow"},
    {"999999999999999m",     {},           {'\0', '\0'}, std::bitset<24>("0"),              "Overflow"}, // should fail
    {"0;4:3m",               {0, 4, 3},    {'\0', 'm'},  std::bitset<24>("0").set(1, 1),    "GhosttyBitsetExample"},
};
// In your instantiation:
INSTANTIATE_TEST_SUITE_P(
    Uitls,
    prase_csi_dataParmTest,
    ::testing::ValuesIn(test_cases),
    NameGenerator()                       // The magic that applies the name
);
TEST_P(prase_csi_dataParmTest, Executes_parse_csi_data) {
    RunParserTest(GetParam());
}

TEST(Uitls, add_intStandard){
    std::string data = "";
    core_utils::add_int(data, 5);
    EXPECT_EQ(data, "5");
}
TEST(Uitls, add_intTwoDigits){
    std::string data = "";
    core_utils::add_int(data, 56);
    EXPECT_EQ(data, "56");
}
TEST(Uitls, c_blend_colorsOpaque){
    uint64_t c1 = 0xff;
    uint8_t a1 = 255;
    uint64_t c2 = 0x00;
    uint64_t c3 = core_utils::c_blend_colors(c1, c2, a1);
    EXPECT_EQ(254, c3); // do to the way the math works you don't get quite perfect 255.
}
