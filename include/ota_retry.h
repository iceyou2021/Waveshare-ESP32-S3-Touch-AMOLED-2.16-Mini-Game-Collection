#pragma once
#include <cstdint>
#include <string>

namespace ota {
constexpr int ManifestAttempts=5;
constexpr const char *DefaultManifestMirror="https://cdn.jsdelivr.net/gh/iceyou2021/Waveshare-ESP32-S3-Touch-AMOLED-2.16-Mini-Game-Collection@main/ota/manifest.txt";
// Only the built-in public repository may use the public CDN mirror.
bool useManifestMirror(const std::string &url,int attempt);
uint32_t manifestRetryDelay(int completedAttempt);
bool retryableHttpStatus(int status);
}  // namespace ota
