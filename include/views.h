#pragma once
#include "games.h"
#include "menu_order.h"

enum class Modal { None, Intro, Pause, Restart, Result };
constexpr int LevelPageSize=8;
void drawMenu(int page, const char *clock="--:--", bool connected=false, const MenuOrder *order=nullptr);
void drawOrderEditor(const MenuOrder &order,int page,bool saveFailed=false);
void drawSoundSettings(bool enabled,int volume,bool available);
void drawGame(const Games &g, uint32_t best, bool imuReady=true);
void drawModal(const Games &g, Modal modal, int levelPage=0);
const char *gameName(GameId id);

// Shared grid geometry for drawing and touch hit testing.
namespace layout {
constexpr int MergeX=64, MergeY=120, MergeCell=82, MergeGap=8;
constexpr int SnakeX=69, SnakeY=123, SnakeCell=19;
constexpr int TetrisX=26, TetrisY=128, TetrisCell=16;
constexpr int StoreX=96, StoreY=122, StoreCell=36;
constexpr int CardX=64, CardY=120, CardCell=82, CardGap=8;
constexpr int MineX=65, MineY=122, MineCell=37, MineGap=2;
constexpr int TicX=71, TicY=130, TicCell=106, TicGap=10;
constexpr int MazeX=86, MazeY=120, MazeCell=28;
constexpr int RevX=80, RevY=122, RevCell=40;
constexpr int PuzzleX=16, PuzzleY=124, PuzzleW=216, PuzzleH=96, PuzzleGapX=16, PuzzleGapY=14;
constexpr int PadX=34, PadY=174, PadW=194, PadH=116, PadGapX=24, PadGapY=17;
}
