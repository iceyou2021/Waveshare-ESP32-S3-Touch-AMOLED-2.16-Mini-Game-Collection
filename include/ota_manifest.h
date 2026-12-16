#pragma once
#include <cstdint>
#include <string>

namespace ota {
constexpr uint32_t FirmwareVersion = 4;
constexpr uint32_t MaxImageSize = 0x640000;
constexpr const char *Board = "waveshare-216";
constexpr const char *DefaultManifestUrl = "https://raw.githubusercontent.com/iceyou2021/Waveshare-ESP32-S3-Touch-AMOLED-2.16-Mini-Game-Collection/main/ota/manifest.txt";

struct Manifest {
  uint32_t version = 0;
  uint32_t size = 0;
  std::string url;
  std::string sha256;
};

bool httpsUrl(const std::string &url);
bool parseManifest(const std::string &body, Manifest &out);
}  // namespace ota
