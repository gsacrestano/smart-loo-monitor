#include "app.h"

#include <Arduino.h>

#include "event_handler.h"
#include "light/light_manager.h"
#include "network/network_handler.h"
#include "ota/ota_manager.h"
#include "telegram/telegram.h"

namespace app
{
void begin()
{
    network_handler::begin();
    ota::begin();
    telegram::begin();
    light_manager::begin();
    Serial.print("\nApp started\n");
}

void loop()
{
    ota::loop();

    // mqtt_client::loop();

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

    delay(500);
}
}  // namespace app