#include "network_handler.h"

#include <WiFiManager.h>

namespace
{
WiFiManager wifiManager;

}

namespace network_handler
{
bool begin()
{
    return wifiManager.autoConnect();
}

}  // namespace network_handler