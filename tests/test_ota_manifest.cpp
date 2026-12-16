#include "ota_manifest.h"
#include <cassert>
#include <iostream>
#include <string>

int main() {
  using namespace ota;
  const std::string hash(64,'A');
  const std::string good="format=1\nboard=waveshare-216\nversion=4\nurl=https://example.com/app.bin\nsize=1234\nsha256="+hash+"\n";
  Manifest m;
  assert(parseManifest(good,m) && m.version==4 && m.size==1234 && m.sha256==std::string(64,'a'));
  std::string crlf;
  for(char c:good) {if(c=='\n') crlf+='\r'; crlf+=c;}
  assert(parseManifest(crlf,m));
  assert(!parseManifest(good+"version=5\n",m));
  assert(!parseManifest(good+"unknown=1\n",m));
  auto replace=[&](const std::string &a,const std::string &b) {auto s=good; s.replace(s.find(a),a.size(),b); return s;};
  assert(!parseManifest(replace("waveshare-216","other-board"),m));
  assert(!parseManifest(replace("version=4","version=4294967296"),m));
  assert(!parseManifest(replace("size=1234","size=6553601"),m));
  assert(!parseManifest(replace("size=1234","size=0"),m));
  assert(!parseManifest(replace("https://example.com/app.bin","http://example.com/app.bin"),m));
  assert(!parseManifest(replace(hash,std::string(64,'z')),m));
  assert(!httpsUrl("https://user@example.com/x"));
  assert(!httpsUrl("https://example.com/x\r\nHeader: injected"));
  assert(httpsUrl("https://raw.githubusercontent.com/a/b/main/file.bin"));
  std::cout << "OTA manifest tests passed\n";
}
