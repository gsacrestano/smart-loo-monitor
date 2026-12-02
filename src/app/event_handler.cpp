#include "Arduino.h"

#include "event_handler.h"
#include "../light/light_manager.h"
#include "telegram/telegram.h"

namespace
{
    constexpr uint32_t hash(const char *s, uint32_t h = 2166136261u)
    {
        return !*s ? h : hash(s + 1, (h ^ ((*s >= 'a' && *s <= 'z') ? *s - 32 : *s)) * 16777619u);
    }

    void send_time()
    {
        char msg[256];
        snprintf(msg, sizeof(msg), "Loo light has been on for %ld min.", light_manager::manage_time_opened(false));
        telegram::send_message(msg);
    }

    void unknown_event()
    {
        telegram::send_message("Unknown command");
    }
}

namespace event_handler
{

    void handle_event(const char *event)
    {
        char log[256];

        snprintf(log, sizeof(log), "\n%s - %d\n", event, strlen(event));
        Serial.print(log);

        switch (hash(event))
        {
        case hash("/TIME"):
            send_time();
            break;
        default:
            unknown_event();
        }
    }
}