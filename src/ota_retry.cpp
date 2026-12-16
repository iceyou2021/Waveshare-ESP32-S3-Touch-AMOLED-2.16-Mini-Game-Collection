#include "ota_retry.h"
#include "ota_manifest.h"

namespace ota {
bool useManifestMirror(const std::string &url,int attempt) {
  return url==DefaultManifestUrl && (attempt==2 || attempt==4);
}
uint32_t manifestRetryDelay(int completedAttempt) {
  if(completedAttempt<0 || completedAttempt>=ManifestAttempts-1) return 0;
  return 1000u<<completedAttempt;
}
bool retryableHttpStatus(int status) {
  return status<=0 || status==408 || status==425 || status==429 || status>=500;
}
}  // namespace ota
