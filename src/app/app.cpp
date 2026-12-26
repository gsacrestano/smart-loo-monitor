#include "app.h"

#include <Arduino.h>

#include "event_handler.h"
#include "light/light_manager.h"
#include "network/network_handler.h"
#include "ota/ota_manager.h"
#include "telegram/telegram.h"
#include "utils/date.h"

namespace
{
constexpr unsigned long SERVICE_RETRY_INTERVAL_MS = 60000UL;

bool timeReady = false;
bool telegramReady = false;
unsigned long lastServiceAttempt = 0;

void initialize_services()
{
    lastServiceAttempt = millis();

    if (!timeReady)
        timeReady = date::begin();

    if (timeReady && !telegramReady)
        telegramReady = telegram::begin();
}
}  // namespace

namespace app
{
void begin()
{
    if (!network_handler::begin())
        Serial.println("[App] Network or Telegram setup is incomplete");

    ota::begin();
    light_manager::begin();
    initialize_services();
    Serial.print("\nApp started\n");
}

void loop()
{
    if ((!timeReady || !telegramReady) &&
        millis() - lastServiceAttempt >= SERVICE_RETRY_INTERVAL_MS)
        initialize_services();

    if (timeReady)
        ota::loop();

    if (telegramReady)
    {
        if (telegram::should_check_messages())
        {
            stream_message msg = telegram::get_last_message();
            if (msg.valid)
                event_handler::handle_event(msg.message.c_str());
        }

        if (light_manager::should_send_alert())
            telegram::send_message("Light is open from too long!");

        if (light_manager::should_send_daily_recap())
        {
            char msg[256];
            snprintf(msg, sizeof(msg), "Yesterday light have been on for: %lu minutes",
                     light_manager::manage_time_opened(true));
            telegram::send_message(msg);
        }
    }

    delay(500);
}
}  // namespace app
