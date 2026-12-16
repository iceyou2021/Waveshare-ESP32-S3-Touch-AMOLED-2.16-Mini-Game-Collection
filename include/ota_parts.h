#pragma once
#include <cstdint>
#include <string>

namespace ota {
constexpr uint32_t PartSize = 64 * 1024;
uint32_t partLength(uint32_t imageSize,uint32_t index);
std::string partUrl(const std::string &imageUrl,uint32_t index);
}  // namespace ota
