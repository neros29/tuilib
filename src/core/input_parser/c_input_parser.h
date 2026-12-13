#pragma once
#include <unordered_map>
#include <vector>
#include <bitset>
#include <array>
#include "../../../include/tuilib_types.h"
#include "../core_types.h"

namespace c_input_parser_internals {
    enum State : uint8_t {
      Ground = 0,
      Utf8 = 1,
      Esc = 2,
      Csi = 3,
      Ss3 = 4,
      String = 5,
      Paste = 6,
    };

    struct Context {
      std::unordered_map<char, std::pair<Key, int>> ctrl_map{};
      std::unordered_map<char, Key> ss3_map{};
      std::unordered_map<long long, Key> csi_map{};
    };
    struct Data {
      bool exit{false};

      Event event{Kind::Text, KeyModifiers::NONE, "", Key::NONE};

      std::vector<Event> &events;
      std::array<int, 2> mouse_cords = {-1, -1};

      Data(std::vector<Event> &i_events) : events(i_events) {}
      void clear() { event = Event{Kind::Text, KeyModifiers::NONE, "", Key::NONE}; }
      bool has_data() {
        return (event.kind == Kind::Text && event.text.size() > 0) ||
               (event.kind == Kind::Key && event.key != Key::NONE) ||
               (event.kind == Kind::Paste && event.text.size() > 0);
      }
      void push() {
        events.push_back(event);
        clear();
      }
    };
    long long make_key(int i, char c);
    void sgr_mouse(Data& data, std::vector<uint16_t>& results, std::bitset<24>& seps, std::array<char, 2> chars);
    size_t csi(std::string_view m_buff, State &state, Data &data, Context &cont, size_t index);
    size_t paste(std::string_view m_buff, State &state, Data &data, Context &cont, size_t index);
    size_t ss3(std::string_view m_buff, State &state, Data &data, Context &cont, size_t index);
    size_t utf8(std::string_view m_buff, State &state, Data &data, Context &cont, size_t index);
    size_t ground(std::string_view m_buff, State &state, Data &data, Context &cont, size_t index);

} 

namespace core {
    class c_input_parser {
    private:
      c_settings &m_settings;
      std::vector<Event> m_events;
      std::string m_buff;
      c_input_parser_internals::Context m_cont;
      c_input_parser_internals::Data m_data;
      c_input_parser_internals::State m_state = c_input_parser_internals::State::Ground;

    public:
      c_input_parser(c_settings &settings);
      c_events wait_events(int wait_ms);
      void m_fill_context();
    };
} 
