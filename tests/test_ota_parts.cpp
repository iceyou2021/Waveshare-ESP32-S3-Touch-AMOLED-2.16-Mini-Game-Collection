#include "ota_parts.h"
#include "ota_manifest.h"
#include <cassert>
#include <iostream>

int main() {
  using namespace ota;
  assert(partLength(0,0)==0 && partLength(MaxImageSize+1,0)==0);
  assert(partLength(1,0)==1 && partLength(1,1)==0);
  assert(partLength(PartSize,0)==PartSize && partLength(PartSize,1)==0);
  assert(partLength(PartSize+7,1)==7 && partLength(PartSize+7,2)==0);
  assert(partLength(MaxImageSize,(MaxImageSize-1)/PartSize)>0);
  assert(partLength(MaxImageSize,UINT32_MAX)==0);
  assert(partUrl("https://example.com/app.bin",0)=="https://example.com/app.bin.parts/000.bin");
  assert(partUrl("https://example.com/app.bin?token=abc",12)=="https://example.com/app.bin.parts/012.bin?token=abc");
  assert(partUrl("http://example.com/app.bin",0).empty());
  assert(partUrl("https://example.com/app.bin",UINT32_MAX).empty());
  std::cout << "OTA part tests passed\n";
}
