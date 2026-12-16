#pragma once
#include <cstdint>

enum class NetStage { Settings, Portal, Checking, Offer, Downloading, Ready, Message };
struct NetView {
  NetStage stage = NetStage::Settings;
  bool connected = false, configured = false, hasManifest = false, retrying = false;
  bool checkingMirror = false, checkingTime = false, fromMirror = false;
  char ssid[33] = {}, apName[32] = {}, apPassword[16] = {};
  char message[96] = {};
  uint32_t version = 0, size = 0;
  int progress = 0, checkAttempt = 0;
};

void networkBegin();
bool networkTick();
void networkOpen();
bool networkCanSuspend();
void networkSuspend();
// Returns true when the caller should return to the game menu.
bool networkTap(int x, int y);
const NetView &networkView();
void clockText(char out[6]);
void drawNetwork(const NetView &view);
