# Smart Loo Monitor

`smart-loo-monitor` is an embedded IoT project built using the Arduino framework (PlatformIO target). It solves a practical everyday problem: preventing energy waste caused by accidentally leaving the bathroom light turned on for extended periods. 

The device monitors ambient light levels using a digital light sensor and measures how long the light remains active. If the light stays on past a defined threshold, an automated alert notification is transmitted. At the of the day it sends a recap of the day.

In addition to serving its primary practical function, this project serves as an experimental setup for testing digital optical sensors and exploring embedded communication protocols, specifically Telegram Bot API integration and MQTT messaging.

---

## Features

- **Light Detection**: Continuously samples input from a digital light sensor connected to GPIO pin 32.
- **Timer & Threshold Monitoring**: Tracks duration while light is active (default threshold set to 15 minutes).
- **Telegram Notifications**: Automatically triggers a Telegram message to a designated user/group when the threshold is exceeded.
- **Network Management**: Integrated Wi-Fi/Network handling via `network_handler`.
- **MQTT Capabilities**: Includes built-in support for MQTT protocol publishing and subscription (commented out in the default workflow in favor of direct Telegram notifications, but fully implemented and operational).

---

## Hardware Requirements

- **Microcontroller**: ESP32 or compatible Arduino-supported board with Wi-Fi functionality.
- **Sensor**: Digital Light/Photosensitive Sensor Module (connected to Pin `32`).
- Power source and connection cables.

---

## Setup & Configuration

The project is built with PlatformIO. Telegram credentials are **not compiled into the firmware**.

### First boot and Telegram configuration

1. Flash the OTA-capable firmware once over USB.
2. On first boot, connect to the Wi-Fi setup access point. Its SSID and one-time password are printed to the serial monitor at 115200 baud.
3. Open the captive portal and configure the Wi-Fi network, Telegram Bot Token (from Telegram's `@BotFather`), and Telegram Chat ID.
4. The Telegram fields are left blank on later visits by default; leave them blank to keep the values already saved on the ESP32.
5. The bot token and chat ID are stored in the ESP32 NVS and loaded at runtime. They are not embedded in firmware binaries or GitHub Releases.

NVS storage keeps credentials on the device, but it is not encrypted at rest by default. Physical access to the ESP32/flash can still expose locally stored values unless ESP32 flash encryption and secure boot are configured.

### GitHub Actions

The firmware build no longer requires `BOT_TOKEN` or `CHAT_ID` repository secrets. The OTA release workflow runs only after the `Firmware CI` workflow succeeds on a push to `main`.

## Code Overview & Architecture

### Application Flow (`app.cpp`)

The main routine manages the state machine for timing and alert dispatching:

```cpp
#include <Arduino.h>
#include "app.h"
#include "network/network_handler.h"
#include "telegram/telegram.h"
#include "light/light_manager.h"
#include "event_handler.h"

namespace app
{
    void begin()
    {
        network_handler::begin();
        telegram::begin();
        light_manager::begin();
        Serial.print("\nApp started\n");
    }

    void loop()
    {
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
            snprintf(msg, sizeof(msg), "Yesterday light have been on for: %ld minutes", light_manager::manage_time_opened(true));
            telegram::send_message(msg);
        }

        delay(500);
    }
}
```

### Protocol Usage: Telegram vs MQTT

- **Telegram**: Used as the default primary alert delivery mechanism for direct real-time mobile notifications.
- **MQTT**: The repository includes a complete MQTT driver (`mqtt/mqtt_client.h`). While currently commented out in `main.cpp` for runtime convenience, the code is fully implemented and can be easily re-enabled for integration with home automation platforms like Home Assistant or Node-RED.

---

## License

This project is licensed under the MIT License - see the LICENSE file for details.


---

## Over-the-Air (OTA) Updates

After the OTA feature is merged into `main`, every successful firmware build published by the dedicated GitHub Actions workflow creates a GitHub Release. The ESP32 periodically checks the latest release over HTTPS (every six hours) and installs a newer firmware image without requiring a USB connection or inbound port forwarding.

The update process:
1. Downloads the release manifest from the public GitHub Releases endpoint.
2. Downloads the firmware over HTTPS, following GitHub's release-asset redirect.
3. Verifies the firmware SHA-256 digest while writing it to the inactive OTA app partition.
4. Activates the new image and restarts the ESP32 only after the digest matches.

The firmware uses the board's default OTA-capable partition table. Keep the compiled firmware smaller than the available OTA application partition.

### First installation

The OTA-capable firmware must be flashed once over USB (or by the existing physical flashing method). After that initial installation, later releases can be installed remotely whenever the device is online.

### Release and first OTA activation

After the OTA-capable firmware has been flashed once over USB and Telegram credentials have been provisioned, the ESP32 checks for a newer release every six hours. A successful push to `main` passes the existing CI workflow first; only then does the release workflow build and publish the tested commit. No inbound firewall or router port needs to be opened.
