#include "menu_order.h"
#include <utility>

void MenuOrder::reset() {for(int i=0;i<GameCount;i++) ids[i]=uint8_t(i);}
bool MenuOrder::valid() const {
  bool seen[GameCount]={};
  for(uint8_t id:ids) {if(id>=GameCount || seen[id]) return false; seen[id]=true;}
  return true;
}
bool MenuOrder::move(int index,int direction) {
  if(index<0 || index>=GameCount || (direction!=-1 && direction!=1)) return false;
  int next=index+direction;
  if(next<0 || next>=GameCount) return false;
  std::swap(ids[index],ids[next]); return true;
}
int MenuOrder::position(GameId id) const {
  for(int i=0;i<GameCount;i++) if(ids[i]==uint8_t(id)) return i;
  return -1;
}
