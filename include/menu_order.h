#pragma once
#include "games.h"

// Settings cards follow the games and are never stored in this permutation.
struct MenuOrder {
  uint8_t ids[GameCount];
  void reset();
  bool valid() const;
  bool move(int index,int direction);
  int position(GameId id) const;
};
