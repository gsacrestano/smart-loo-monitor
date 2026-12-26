/**
 * @file network_handler.h
 * @brief Automatic Wi-Fi connection and configuration management.
 */

#pragma once

#include <Arduino.h>

namespace network_handler
{
/**
 * @brief Connects to Wi-Fi and provisions Telegram credentials through the setup portal.
 * @return True when Wi-Fi and Telegram credentials are configured.
 */
bool begin();

/** @brief Returns the Telegram bot token loaded from NVS. */
String telegram_bot_token();

/** @brief Returns the Telegram destination chat ID loaded from NVS. */
String telegram_chat_id();
}  // namespace network_handler
