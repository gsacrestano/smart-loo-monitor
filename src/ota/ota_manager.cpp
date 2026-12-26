#include "ota_manager.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Update.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <mbedtls/sha256.h>

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <strings.h>

#ifndef FIRMWARE_VERSION
#define FIRMWARE_VERSION "0.0.0"
#endif

namespace
{
constexpr char MANIFEST_URL[] =
    "https://github.com/gsacrestano/smart-loo-monitor/releases/latest/download/manifest.json";
constexpr unsigned long CHECK_INTERVAL_MS = 6UL * 60UL * 60UL * 1000UL;
constexpr size_t BUFFER_SIZE = 1024;

const char ROOT_CA[] PROGMEM = R"PEM(
-----BEGIN CERTIFICATE-----
MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH
MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG
9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI
2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx
1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ
q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz
tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ
vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP
BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV
5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY
1Yl9PMWLSn/pvtsrF9+wX3N3KjITOYFnQoQj8kVnNeyIv/iPsGEMNKSuIEyExtv4
NeF22d+mQrvHRAiGfzZ0JFrabA0UWTW98kndth/Jsw1HKj2ZL7tcu7XUIOGZX1NG
Fdtom/DzMNU+MeKNhJ7jitralj41E6Vf8PlwUHBHQRFXGU7Aj64GxJUTFy8bJZ91
8rGOmaFvE7FBcf6IKshPECBV1/MUReXgRPTqh5Uykw7+U0b6LJ3/iyK5S9kJRaTe
pLiaWN0bfVKfjllDiIGknibVb63dDcY3fe0Dkhvld1927jyNxF1WW6LZZm6zNTfl
MrY=
-----END CERTIFICATE-----
)PEM";

bool is_sha256(const String& value);

bool download_manifest(String& version, String& firmwareUrl, String& expectedSha)
{
    WiFiClientSecure tls;
    tls.setCACert(ROOT_CA);
    HTTPClient http;
    http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
    http.setTimeout(15000);

    if (!http.begin(tls, MANIFEST_URL))
        return false;

    const int status = http.GET();
    if (status != HTTP_CODE_OK)
    {
        Serial.printf("[OTA] Manifest request failed: HTTP %d\n", status);
        http.end();
        return false;
    }

    JsonDocument document;
    const DeserializationError error = deserializeJson(document, http.getStream());
    http.end();
    if (error)
    {
        Serial.printf("[OTA] Invalid manifest: %s\n", error.c_str());
        return false;
    }

    version = document["version"] | "";
    firmwareUrl = document["firmware_url"] | "";
    expectedSha = document["sha256"] | "";
    if (version.isEmpty() || firmwareUrl.isEmpty() || !is_sha256(expectedSha) ||
        !firmwareUrl.startsWith(
            "https://github.com/gsacrestano/smart-loo-monitor/releases/download/"))
        return false;

    return true;
}

bool is_sha256(const String& value)
{
    if (value.length() != 64)
        return false;

    for (size_t i = 0; i < value.length(); ++i)
    {
        if (!isxdigit(static_cast<unsigned char>(value[i])))
            return false;
    }
    return true;
}

bool parse_version(const char* version, uint32_t (&parts)[3])
{
    if (version == nullptr || *version == '\0')
        return false;

    const char* cursor = version;
    for (size_t i = 0; i < 3; ++i)
    {
        if (!isdigit(static_cast<unsigned char>(*cursor)))
            return false;

        const char* start = cursor;
        uint32_t value = 0;
        while (isdigit(static_cast<unsigned char>(*cursor)))
        {
            const uint32_t digit = static_cast<uint32_t>(*cursor - '0');
            if (value > (UINT32_MAX - digit) / 10)
                return false;
            value = value * 10 + digit;
            ++cursor;
        }

        if (cursor - start > 1 && *start == '0')
            return false;
        parts[i] = value;

        if (i < 2)
        {
            if (*cursor != '.')
                return false;
            ++cursor;
        }
        else if (*cursor != '\0')
        {
            return false;
        }
    }
    return true;
}

bool is_newer_version(const String& candidate, const char* current)
{
    uint32_t candidateParts[3];
    uint32_t currentParts[3];
    if (!parse_version(candidate.c_str(), candidateParts) || !parse_version(current, currentParts))
        return false;

    for (size_t i = 0; i < 3; ++i)
    {
        if (candidateParts[i] != currentParts[i])
            return candidateParts[i] > currentParts[i];
    }
    return false;
}

bool install_firmware(const String& firmwareUrl, const String& expectedSha)
{
    WiFiClientSecure tls;
    tls.setCACert(ROOT_CA);
    HTTPClient http;
    http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
    http.setTimeout(30000);

    if (!http.begin(tls, firmwareUrl))
        return false;

    const int status = http.GET();
    const int length = http.getSize();
    if (status != HTTP_CODE_OK || length <= 0)
    {
        Serial.printf("[OTA] Firmware request failed: HTTP %d, size %d\n", status, length);
        http.end();
        return false;
    }

    if (!Update.begin(static_cast<size_t>(length), U_FLASH))
    {
        Serial.printf("[OTA] Not enough OTA space: %s\n", Update.errorString());
        http.end();
        return false;
    }

    mbedtls_sha256_context sha;
    mbedtls_sha256_init(&sha);
    if (mbedtls_sha256_starts_ret(&sha, 0) != 0)
    {
        mbedtls_sha256_free(&sha);
        Update.abort();
        http.end();
        return false;
    }

    WiFiClient* stream = http.getStreamPtr();
    uint8_t buffer[BUFFER_SIZE];
    size_t written = 0;
    bool ok = true;
    unsigned long lastDataAt = millis();

    while (http.connected() && written < static_cast<size_t>(length))
    {
        const size_t available = stream->available();
        if (available == 0)
        {
            if (millis() - lastDataAt > 30000UL)
            {
                ok = false;
                break;
            }
            delay(1);
            continue;
        }

        const size_t toRead = available < sizeof(buffer) ? available : sizeof(buffer);
        const int received = stream->readBytes(buffer, toRead);
        if (received <= 0)
        {
            ok = false;
            break;
        }

        if (mbedtls_sha256_update_ret(&sha, buffer, static_cast<size_t>(received)) != 0 ||
            Update.write(buffer, static_cast<size_t>(received)) != static_cast<size_t>(received))
        {
            ok = false;
            break;
        }
        written += static_cast<size_t>(received);
        lastDataAt = millis();
    }

    unsigned char digest[32] = {};
    if (mbedtls_sha256_finish_ret(&sha, digest) != 0)
        ok = false;
    mbedtls_sha256_free(&sha);
    http.end();

    char actualSha[65] = {};
    for (size_t i = 0; i < sizeof(digest); ++i)
    {
        snprintf(actualSha + (i * 2), 3, "%02x", digest[i]);
    }

    if (!ok || written != static_cast<size_t>(length) ||
        strcasecmp(actualSha, expectedSha.c_str()) != 0)
    {
        Serial.println("[OTA] Download or SHA-256 verification failed");
        Update.abort();
        return false;
    }

    if (!Update.end(true))
    {
        Serial.printf("[OTA] Finalization failed: %s\n", Update.errorString());
        return false;
    }

    Serial.println("[OTA] Firmware verified and installed; restarting");
    delay(500);
    ESP.restart();
    return true;
}

unsigned long lastCheck = 0;
}  // namespace

namespace ota
{
void begin()
{
    lastCheck = millis() - CHECK_INTERVAL_MS;
}

void loop()
{
    if (WiFi.status() != WL_CONNECTED)
        return;

    const unsigned long now = millis();
    if (now - lastCheck < CHECK_INTERVAL_MS)
        return;
    lastCheck = now;

    String version;
    String firmwareUrl;
    String expectedSha;
    if (!download_manifest(version, firmwareUrl, expectedSha))
    {
        Serial.println("[OTA] No valid release manifest available");
        return;
    }

    const char* currentVersion = FIRMWARE_VERSION[0] == '\0' ? "0.0.0" : FIRMWARE_VERSION;
    if (!is_newer_version(version, currentVersion))
    {
        Serial.printf("[OTA] No newer firmware available (running %s, latest %s)\n",
                      currentVersion, version.c_str());
        return;
    }

    Serial.printf("[OTA] Updating %s -> %s\n", currentVersion, version.c_str());
    install_firmware(firmwareUrl, expectedSha);
}
}  // namespace ota
