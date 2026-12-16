#include "menu_order.h"
#include <cassert>
#include <iostream>

int main() {
  MenuOrder order; order.reset();
  assert(order.valid() && order.position(GameId::Merge)==0);
  assert(!order.move(0,-1) && !order.move(GameCount-1,1));
  assert(!order.move(-1,1) && !order.move(0,2));
  assert(order.move(3,1));
  assert(order.position(GameId(3))==4 && order.position(GameId(4))==3);
  for(int i=4;i<GameCount-1;i++) assert(order.move(i,1));
  assert(order.position(GameId(3))==GameCount-1 && order.valid());
  order.ids[0]=order.ids[1]; assert(!order.valid());
  order.reset(); order.ids[0]=255; assert(!order.valid());
  std::cout << "Menu order tests passed\n";
}
