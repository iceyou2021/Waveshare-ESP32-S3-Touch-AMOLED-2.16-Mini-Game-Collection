#include "ota_parts.h"
#include "ota_manifest.h"
#include <algorithm>
#include <cstdio>

namespace ota {
uint32_t partLength(uint32_t size,uint32_t index) {
  if(!size || size>MaxImageSize || index>(size-1)/PartSize) return 0;
  return std::min(PartSize,size-index*PartSize);
}
std::string partUrl(const std::string &url,uint32_t index) {
  if(!httpsUrl(url) || index>=(MaxImageSize+PartSize-1)/PartSize) return {};
  char suffix[32]; std::snprintf(suffix,sizeof(suffix),".parts/%03lu.bin",(unsigned long)index);
  size_t query=url.find('?');
  std::string result=url.substr(0,query)+suffix+(query==std::string::npos?"":url.substr(query));
  return httpsUrl(result)?result:std::string{};
}
}  // namespace ota
