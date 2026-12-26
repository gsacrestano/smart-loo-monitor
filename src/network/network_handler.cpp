#include "network_handler.h"

#include <Preferences.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <esp_system.h>

namespace
{
WiFiManager wifiManager;
Preferences preferences;

constexpr char SETTINGS_NAMESPACE[] = "smartloo";
constexpr char BOT_TOKEN_KEY[] = "tg_token";
constexpr char CHAT_ID_KEY[] = "tg_chat";
constexpr char BOT_TOKEN_CUSTOM_HTML[] = "type='password' autocomplete='new-password'";

String storedBotToken;
String storedChatId;

void load_telegram_settings()
{
    preferences.begin(SETTINGS_NAMESPACE, true);
    storedBotToken = preferences.getString(BOT_TOKEN_KEY, "");
    storedChatId = preferences.getString(CHAT_ID_KEY, "");
    preferences.end();
}

void save_telegram_settings(const char* token, const char* chatId)
{
    preferences.begin(SETTINGS_NAMESPACE, false);
    if (token != nullptr && token[0] != '\0')
    {
        preferences.putString(BOT_TOKEN_KEY, token);
        storedBotToken = token;
    }
    if (chatId != nullptr && chatId[0] != '\0')
    {
        preferences.putString(CHAT_ID_KEY, chatId);
        storedChatId = chatId;
    }
    preferences.end();
}

bool credentials_configured()
{
    return !storedBotToken.isEmpty() && !storedChatId.isEmpty();
}

String setup_ap_suffix()
{
    String suffix = WiFi.macAddress();
    suffix.replace(":", "");
    return suffix.substring(suffix.length() - 6);
}

String setup_ap_name()
{
    return "Smart-Loo-" + setup_ap_suffix();
}

String setup_ap_password()
{
    char randomPart[9] = {};
    snprintf(randomPart, sizeof(randomPart), "%08lx", static_cast<unsigned long>(esp_random()));
    return String("Loo-") + randomPart;
}
}  // namespace

namespace network_handler
{
bool begin()
{
    WiFiManagerParameter botTokenParam("tg_token", "Telegram Bot Token", "", 128,
                                       BOT_TOKEN_CUSTOM_HTML);
    WiFiManagerParameter chatIdParam("tg_chat", "Telegram Chat ID", "", 32);

    wifiManager.addParameter(&botTokenParam);
    wifiManager.addParameter(&chatIdParam);

    const String apName = setup_ap_name();
    const String apPassword = setup_ap_password();
    Serial.printf("[Setup] Wi-Fi portal: SSID %s, password %s\n", apName.c_str(),
                  apPassword.c_str());

    const bool connected = wifiManager.autoConnect(apName.c_str(), apPassword.c_str());
    if (!connected)
        return false;

    load_telegram_settings();
    save_telegram_settings(botTokenParam.getValue(), chatIdParam.getValue());

    // Existing devices have Wi-Fi settings but no NVS Telegram credentials yet.
    // Open the setup portal once so the owner can provision the bot without reflashing.
    if (!credentials_configured())
    {
        Serial.println("[Setup] Telegram credentials missing; opening setup portal");
        if (!wifiManager.startConfigPortal(apName.c_str(), apPassword.c_str()))
            return false;

        save_telegram_settings(botTokenParam.getValue(), chatIdParam.getValue());
    }

    return credentials_configured();
}

String telegram_bot_token()
{
    return storedBotToken;
}

String telegram_chat_id()
{
    return storedChatId;
}
}  // namespace network_handler
