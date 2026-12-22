#include "../core_types.h"

namespace core{
    class c_event_bus{
    private:
        c_settings& m_settings;
    public:
        c_event_bus(c_settings& settings);
        ~c_event_bus();
        void distribute(c_events& events);
    };
}
