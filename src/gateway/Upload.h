#pragma once
// Sends the fleet file to GitHub over HTTPS, the way the Project 1 gateway sends its results:
// join the router, get the time from the internet (NTP), one PUT through the GitHub Contents API,
// leave the router. While joined, the radio sits on the router's channel, so probes cannot hear
// BobNet for those seconds; they catch up at the next TICK.
//
// The file is written over each time on its own branch (`data`), which keeps main free of upload
// commits and does not rebuild the site. The page reads it from raw.githubusercontent.com.
//
// Secrets live in src/gateway/Secrets.h, which git ignores (the same three lines as Project 1):
//     #define GW_WIFI_SSID "network name"      (2.4 GHz)
//     #define GW_WIFI_PASS "password"
//     #define GW_GITHUB_TOKEN "github_pat_..."  (this repository only, Contents: read and write)
#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <mbedtls/base64.h>
#include <time.h>

#include <string>

#include "GithubRoots.h"   // the root certificates GitHub's HTTPS chain can end in

#if __has_include("Secrets.h")
#include "Secrets.h"
#endif
#ifndef GW_WIFI_SSID
#define GW_WIFI_SSID ""
#endif
#ifndef GW_WIFI_PASS
#define GW_WIFI_PASS ""
#endif
#ifndef GW_GITHUB_TOKEN
#define GW_GITHUB_TOKEN ""
#endif

namespace upload {

static constexpr const char* kUrl =
    "https://api.github.com/repos/kajjeb/Von-Neumann-probe-Bobiverse-/contents/data/fleet/live.json";
static constexpr const char* kBranch = "data";

inline bool configured() { return strlen(GW_WIFI_SSID) && strlen(GW_GITHUB_TOKEN); }

// The clock, in UTC seconds since 1970; 0 until the first upload has set it.
inline uint32_t now() {
    const time_t t = time(nullptr);
    return t > 1700000000 ? (uint32_t)t : 0;
}

// `timeZone` (POSIX TZ string) only sets what localtime_r() answers; now() stays UTC.
inline bool join(const char* timeZone) {
    WiFi.persistent(false);   // do not write the password to flash
    WiFi.mode(WIFI_STA);
    WiFi.begin(GW_WIFI_SSID, GW_WIFI_PASS);
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(100);
    if (WiFi.status() != WL_CONNECTED) {
        Serial.printf("[upload] WiFi join failed (status %d): check the name and password, 2.4 GHz only\n", (int)WiFi.status());
        return false;
    }
    configTzTime(timeZone, "pool.ntp.org", "time.google.com");
    t0 = millis();
    while (!now() && millis() - t0 < 10000) delay(100);
    if (!now()) Serial.println("[upload] no time from the internet (NTP)");
    return now() != 0;   // HTTPS needs the date to check GitHub's certificate
}

inline void leave() { WiFi.disconnect(false, false); }   // leave the router, keep the radio on

// One request to the file. Returns the HTTP status, or a negative HTTPClient error.
inline int request(const char* method, const String& url, const std::string& body, String& answer) {
    WiFiClientSecure client;
    client.setCACert(kGithubRoots);
    client.setTimeout(15);
    HTTPClient http;
    if (!http.begin(client, url)) return -100;
    http.setConnectTimeout(10000);
    http.setTimeout(15000);
    http.addHeader("Authorization", String("Bearer ") + GW_GITHUB_TOKEN);
    http.addHeader("Accept", "application/vnd.github+json");
    http.addHeader("User-Agent", "bobnet-gateway");   // GitHub refuses requests without one
    const int code = http.sendRequest(method, (uint8_t*)body.data(), body.size());
    answer = code > 0 ? http.getString() : HTTPClient::errorToString(code);
    http.end();
    return code;
}

// Writes the file over. Call join() first.
inline bool put(const std::string& json) {
    // Writing over a file needs the id ("sha") of the version there now.
    String answer;
    int code = request("GET", String(kUrl) + "?ref=" + kBranch, std::string(), answer);
    String sha;
    if (code == 200) {
        const int at = answer.indexOf("\"sha\":\"");
        if (at >= 0) sha = answer.substring(at + 7, answer.indexOf('"', at + 7));
    } else if (code != 404) {
        Serial.printf("[upload] GET: HTTP %d %.160s\n", code, answer.c_str());
        return false;
    }
    size_t len = 0;
    mbedtls_base64_encode(nullptr, 0, &len, (const unsigned char*)json.data(), json.size());
    std::string content(len, '\0');
    if (mbedtls_base64_encode((unsigned char*)&content[0], content.size(), &len,
                              (const unsigned char*)json.data(), json.size()) != 0)
        return false;
    content.resize(len);
    // The commit is signed "BobNet", not with the token owner's name.
    std::string body = "{\"message\":\"Fleet update\",\"branch\":\"";
    body += kBranch;
    body += "\",\"author\":{\"name\":\"BobNet\",\"email\":\"bobnet@users.noreply.github.com\"}"
            ",\"committer\":{\"name\":\"BobNet\",\"email\":\"bobnet@users.noreply.github.com\"}";
    if (sha.length()) body += std::string(",\"sha\":\"") + sha.c_str() + "\"";
    body += ",\"content\":\"" + content + "\"}";
    code = request("PUT", kUrl, body, answer);
    Serial.printf("[upload] PUT: HTTP %d, %u bytes\n", code, (unsigned)json.size());
    if (code == 200 || code == 201) return true;
    Serial.printf("[upload] %.200s\n", answer.c_str());   // 404 here: the data branch or the token's access is missing
    return false;
}

}  // namespace upload
