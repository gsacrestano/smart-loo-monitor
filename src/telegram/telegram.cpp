#include "telegram.h"

#include <memory>

#include <UniversalTelegramBot.h>
#include <WiFiClientSecure.h>

#include "../network/network_handler.h"
#include "../utils/date.h"

#define INTERVAL 0.5 * 6UL * 1000UL

namespace
{
WiFiClientSecure client;
std::unique_ptr<UniversalTelegramBot> bot;
unsigned long last_notify = 0;
}  // namespace

namespace telegram
{
bool begin()
{
    const String token = network_handler::telegram_bot_token();
    const String chatId = network_handler::telegram_chat_id();
    if (token.isEmpty() || chatId.isEmpty())
    {
        Serial.println("[Telegram] Credentials are not configured");
        return false;
    }

    if (!date::begin())
        return false;

    client.setCACert(TELEGRAM_CERTIFICATE_ROOT);
    bot = std::make_unique<UniversalTelegramBot>(token, client);
    return true;
}

bool send_message(const char* str)
{
    const String chatId = network_handler::telegram_chat_id();
    if (str != nullptr && bot != nullptr && !chatId.isEmpty())
        return bot->sendMessage(chatId, str);
    return false;
}

bool should_check_messages()
{
    const unsigned long now = millis();
    if (now - last_notify > INTERVAL)
    {
        last_notify = now;
        return true;
    }
    return false;
}

stream_message get_last_message()
{
    stream_message msg;
    if (bot == nullptr)
        return msg;

    const int last_msg = bot->getUpdates(bot->last_message_received + 1);
    if (last_msg <= 0)
        return msg;

    msg.message = bot->messages[last_msg - 1].text;
    msg.sender = bot->messages[last_msg - 1].from_name;
    msg.valid = true;
    return msg;
}
}  // namespace telegram
