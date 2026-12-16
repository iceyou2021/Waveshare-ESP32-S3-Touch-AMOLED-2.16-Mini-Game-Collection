#pragma once
#include "games.h"

// The editor card is fixed at the end and is never stored in this permutation.
struct MenuOrder {
  uint8_t ids[GameCount];
  void reset();
  bool valid() const;
  bool move(int index,int direction);
  int position(GameId id) const;
};
