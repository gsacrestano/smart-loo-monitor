#include "ota_manager.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Update.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <mbedtls/sha256.h>
#include <strings.h>

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>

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
MIICjzCCAhWgAwIBAgIQXIuZxVqUxdJxVt7NiYDMJjAKBggqhkjOPQQDAzCBiDEL
MAkGA1UEBhMCVVMxEzARBgNVBAgTCk5ldyBKZXJzZXkxFDASBgNVBAcTC0plcnNl
eSBDaXR5MR4wHAYDVQQKExVUaGUgVVNFUlRSVVNUIE5ldHdvcmsxLjAsBgNVBAMT
JVVTRVJUcnVzdCBFQ0MgQ2VydGlmaWNhdGlvbiBBdXRob3JpdHkwHhcNMTAwMjAx
MDAwMDAwWhcNMzgwMTE4MjM1OTU5WjCBiDELMAkGA1UEBhMCVVMxEzARBgNVBAgT
Ck5ldyBKZXJzZXkxFDASBgNVBAcTC0plcnNleSBDaXR5MR4wHAYDVQQKExVUaGUg
VVNFUlRSVVNUIE5ldHdvcmsxLjAsBgNVBAMTJVVTRVJUcnVzdCBFQ0MgQ2VydGlm
aWNhdGlvbiBBdXRob3JpdHkwdjAQBgcqhkjOPQIBBgUrgQQAIgNiAAQarFRaqflo
I+d61SRvU8Za2EurxtW20eZzca7dnNYMYf3boIkDuAUU7FfO7l0/4iGzzvfUinng
o4N+LZfQYcTxmdwlkWOrfzCjtHDix6EznPO/LlxTsV+zfTJ/ijTjeXmjQjBAMB0G
A1UdDgQWBBQ64QmG1M8ZwpZ2dEl23OA1xmNjmjAOBgNVHQ8BAf8EBAMCAQYwDwYD
VR0TAQH/BAUwAwEB/zAKBggqhkjOPQQDAwNoADBlAjA2Z6EWCNzklwBBHU6+4WMB
zzuqQhFkoJ2UOQIReVx7Hfpkue4WQrO/isIJxOzksU0CMQDpKmFHjFJKS04YcPbW
RNZu9YO6bVi9JNlWSOrvxKJGgYhqOkbRqZtNyWHa0V1Xahg=
-----END CERTIFICATE-----
-----BEGIN CERTIFICATE-----
MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw
TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh
cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4
WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJu
ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBY
MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHP0FDfzm54rVygc
h77ct984kIxuPOZXoHj3dcKi/vVqbvYATyjb3miGbESTtrFj/RQSa78f0uoxmyF+
0TM8ukj13Xnfs7j/EvEhmkvBioZxaUpmZmyPfjxwv60pIgbz5MDmgK7iS4+3mX6U
A5/TR5d8mUgjU+g4rk8Kb4Mu0UlXjIB0ttov0DiNewNwIRt18jA8+o+u3dpjq+sW
T8KOEUt+zwvo/7V3LvSye0rgTBIlDHCNAymg4VMk7BPZ7hm/ELNKjD+Jo2FR3qyH
B5T0Y3HsLuJvW5iB4YlcNHlsdu87kGJ55tukmi8mxdAQ4Q7e2RCOFvu396j3x+UC
B5iPNgiV5+I3lg02dZ77DnKxHZu8A/lJBdiB3QW0KtZB6awBdpUKD9jf1b0SHzUv
KBds0pjBqAlkd25HN7rOrFleaJ1/ctaJxQZBKT5ZPt0m9STJEadao0xAH0ahmbWn
OlFuhjuefXKnEgV4We0+UXgVCwOPjdAvBbI+e0ocS3MFEvzG6uBQE3xDk3SzynTn
jh8BCNAw1FtxNrQHusEwMFxIt4I7mKZ9YIqioymCzLq9gwQbooMDQaHWBfEbwrbw
qHyGO0aoSCqI3Haadr8faqU9GY/rOPNk3sgrDQoo//fb4hVC1CLQJ13hef4Y53CI
rU7m2Ys6xt0nUW7/vGT1M0NPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNV
HRMBAf8EBTADAQH/MB0GA1UdDgQWBBR5tFnme7bl5AFzgAiIyBpY9umbbjANBgkq
hkiG9w0BAQsFAAOCAgEAVR9YqbyyqFDQDLHYGmkgJykIrGF1XIpu+ILlaS/V9lZL
ubhzEFnTIZd+50xx+7LSYK05qAvqFyFWhfFQDlnrzuBZ6brJFe+GnY+EgPbk6ZGQ
3BebYhtF8GaV0nxvwuo77x/Py9auJ/GpsMiu/X1+mvoiBOv/2X/qkSsisRcOj/KK
NFtY2PwByVS5uCbMiogziUwthDyC3+6WVwW6LLv3xLfHTjuCvjHIInNzktHCgKQ5
ORAzI4JMPJ+GslWYHb4phowim57iaztXOoJwTdwJx4nLCgdNbOhdjsnvzqvHu7Ur
TkXWStAmzOVyyghqpZXjFaH3pO3JLF+l+/+sKAIuvtd7u+Nxe5AW0wdeRlN8NwdC
jNPElpzVmbUq4JUagEiuTDkHzsxHpFKVK7q4+63SM1N95R1NbdWhscdCb+ZAJzVc
oyi3B43njTOQ5yOf+1CceWxG1bQVs5ZufpsMljq4Ui0/1lvh+wjChP4kqKOJ2qxq
4RgqsahDYVvTH9w7jXbyLeiNdd8XM2w9U/t7y0Ff/9yi0GE44Za4rF2LN9d11TPA
mRGunUHBcnWEvgJBQl9nJEiU0Zsnvgc/ubhPgXRR4Xq37Z0j4r7g1SgEEzwxA57d
emyPxgcYxn/eR44/KJ4EBs+lVDR3veyJm+kXQ99b21/+jh5Xos1AnX5iItreGCc=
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
        Serial.printf("[OTA] Current %s; latest %s\n", currentVersion, version.c_str());
        return;
    }

    Serial.printf("[OTA] Updating %s -> %s\n", currentVersion, version.c_str());
    install_firmware(firmwareUrl, expectedSha);
}
}  // namespace ota
