#include "ota_retry.h"
#include "ota_manifest.h"
#include <cassert>
#include <cstdio>

int main() {
  using namespace ota;
  assert(ManifestAttempts==5);
  for(int i=0;i<ManifestAttempts;i++) {
    bool mirror=useManifestMirror(DefaultManifestUrl,i);
    assert(mirror==(i==2 || i==4));
    assert(!useManifestMirror("https://example.com/manifest.txt",i));
    assert(manifestRetryDelay(i)==(i==4?0u:1000u<<i));
  }
  assert(manifestRetryDelay(-1)==0 && manifestRetryDelay(99)==0);
  for(int status:{0,408,425,429,500,503}) assert(retryableHttpStatus(status));
  for(int status:{200,301,400,401,403,404}) assert(!retryableHttpStatus(status));
  std::puts("OTA retry policy tests passed");
}
