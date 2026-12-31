#include "../../esp8266_game/game2048.h"
#include <cassert>
#include <cstdio>

using namespace tilt2048;

static void mergeInMovementOrder() {
  Board board;
  board.tiles[0][0] = 2;
  board.tiles[0][1] = 2;
  board.tiles[0][2] = 4;
  board.tiles[0][3] = 4;
  board.tiles[1][0] = 2;
  board.tiles[1][2] = 2;
  board.tiles[1][3] = 4;
  assert(board.slide(Direction::Left));
  assert(board.tiles[0][0] == 4 && board.tiles[0][1] == 8);
  assert(board.tiles[0][2] == 0 && board.tiles[0][3] == 0);
  assert(board.tiles[1][0] == 4 && board.tiles[1][1] == 4);
  assert(board.score == 16);
  assert(board.slide(Direction::Left));
  assert(board.tiles[1][0] == 8 && board.tiles[1][1] == 0);
  assert(board.score == 24);
}

static uint8_t randomZero(uint8_t limit) {
  assert(limit > 0);
  return 0;
}

static void spawnOnlyAfterChangedMove() {
  Board board;
  board.tiles[0][0] = 2;
  assert(!board.move(Direction::Up, randomZero));
  assert(board.tiles[0][1] == 0 && board.score == 0);
  assert(board.move(Direction::Down, randomZero));
  assert(board.tiles[3][0] == 2 && board.tiles[0][0] == 4);
  for (int i = 1; i < 15; ++i) assert(board.tiles[i / 4][i % 4] == (i == 12 ? 2u : 0u));
  assert(board.score == 0);
  assert(board.move(Direction::Right, randomZero));
  assert(board.tiles[3][3] == 2 && board.tiles[0][3] == 4);
}

static void detectWhenNoMovesRemain() {
  Board board;
  assert(board.canMove());
  for (int row = 0; row < 4; ++row) {
    for (int col = 0; col < 4; ++col) board.tiles[row][col] = (row + col) % 2 ? 4 : 2;
  }
  assert(!board.canMove());
  board.tiles[3][3] = 4;
  assert(board.canMove());
  board.tiles[3][2] = 8;
  assert(board.canMove());  // Only the vertical match remains.
  board.tiles[3][3] = 0;
  assert(board.canMove());
}

static void tiltFlowConsumesOneCommandPerAssertion() {
  Game game;
  assert(game.page == Page::Welcome);
  assert(game.poll(true, true, false, randomZero));  // 10 = Down
  assert(game.progress == 1 && game.page == Page::Welcome);
  assert(!game.poll(true, true, true, randomZero));  // The valid line stayed high.
  assert(game.progress == 1);
  assert(!game.poll(false, false, false, randomZero));
  assert(game.poll(true, true, true, randomZero));  // 11 = Right, resets progress.
  assert(game.progress == 0);
  game.poll(false, false, false, randomZero);
  game.poll(true, true, false, randomZero);
  game.poll(false, false, false, randomZero);
  assert(game.poll(true, true, false, randomZero));
  assert(game.page == Page::Playing && game.board.score == 0);
  assert(game.board.tiles[0][0] == 4 && game.board.tiles[0][1] == 4);
  assert(!game.poll(true, true, false, randomZero));
  assert(game.board.tiles[0][0] == 4 && game.board.tiles[0][1] == 4);

  // A final right slide and spawn fill the last empty cell without any matches.
  const uint32_t nearlyOver[4][4] = {{8, 0, 2, 4}, {2, 4, 8, 2},
                                   {4, 8, 2, 4}, {8, 2, 4, 8}};
  for (int row = 0; row < 4; ++row) {
    for (int col = 0; col < 4; ++col) game.board.tiles[row][col] = nearlyOver[row][col];
  }
  game.board.score = 120;
  game.poll(false, false, false, randomZero);
  assert(game.poll(true, true, true, randomZero));
  assert(game.page == Page::GameOver && game.board.score == 120);
  assert(!game.poll(true, false, false, randomZero));
  assert(game.progress == 0);
  game.poll(false, false, false, randomZero);
  assert(game.poll(true, false, false, randomZero));  // 00 = Up
  assert(game.progress == 1 && game.page == Page::GameOver);
  assert(!game.poll(true, false, false, randomZero));
  game.poll(false, false, false, randomZero);
  assert(game.poll(true, false, false, randomZero));
  assert(game.page == Page::Welcome && game.progress == 0);
}

int main() {
  mergeInMovementOrder();
  spawnOnlyAfterChangedMove();
  detectWhenNoMovesRemain();
  tiltFlowConsumesOneCommandPerAssertion();
  std::puts("PASS: merge/score, changed-move spawning, game over, and tilt/page flow");
}
