#include "ota_manifest.h"
#include <algorithm>
#include <cctype>
#include <limits>

namespace ota {
bool httpsUrl(const std::string &url) {
  if (url.size() < 10 || url.size() > 768 || url.compare(0, 8, "https://") != 0) return false;
  size_t end = url.find_first_of("/?#", 8);
  if (end == std::string::npos) end = url.size();
  if (end == 8) return false;
  for (size_t i = 0; i < url.size(); ++i) {
    unsigned char c = url[i];
    if (c <= 32 || c >= 127 || c == '#' || c == '\\') return false;
    if (i >= 8 && i < end && c == '@') return false;
  }
  return true;
}

static bool number(const std::string &s, uint32_t &n) {
  if (s.empty()) return false;
  uint32_t v = 0;
  for (char c : s) {
    if (c < '0' || c > '9' || v > (std::numeric_limits<uint32_t>::max() - (c-'0'))/10) return false;
    v = v*10 + (c-'0');
  }
  n = v;
  return true;
}

bool parseManifest(const std::string &body, Manifest &out) {
  if (body.empty() || body.size() > 2048) return false;
  const char *keys[] = {"format", "board", "version", "url", "size", "sha256"};
  std::string values[6];
  unsigned seen = 0;
  size_t pos = 0;
  while (pos < body.size()) {
    size_t end = body.find('\n', pos);
    if (end == std::string::npos) end = body.size();
    std::string line = body.substr(pos, end-pos);
    if (!line.empty() && line.back() == '\r') line.pop_back();
    pos = end + 1;
    if (line.empty()) continue;
    size_t eq = line.find('=');
    if (eq == std::string::npos) return false;
    int k = 0;
    while (k < 6 && line.substr(0,eq) != keys[k]) ++k;
    if (k == 6 || (seen & (1u << k))) return false;
    seen |= 1u << k;
    values[k] = line.substr(eq+1);
  }
  Manifest m;
  if (seen != 63 || values[0] != "1" || values[1] != Board ||
      !number(values[2],m.version) || !m.version || !httpsUrl(values[3]) ||
      !number(values[4],m.size) || !m.size || m.size > MaxImageSize || values[5].size() != 64) return false;
  for (unsigned char c : values[5]) if (!std::isxdigit(c)) return false;
  std::transform(values[5].begin(), values[5].end(), values[5].begin(), [](unsigned char c){ return std::tolower(c); });
  m.url = values[3]; m.sha256 = values[5];
  out = m;
  return true;
}
}  // namespace ota
