#ifndef TILT_GAME2048_H
#define TILT_GAME2048_H

#include <stdint.h>

namespace tilt2048 {

enum class Direction : uint8_t { Up = 0, Left = 1, Down = 2, Right = 3 };
using RandomBelow = uint8_t (*)(uint8_t limit);

struct Board {
  uint32_t tiles[4][4] = {};
  uint32_t score = 0;

  void spawn(RandomBelow nextRandom) {
    uint8_t empty[16];
    uint8_t count = 0;
    for (uint8_t i = 0; i < 16; ++i) {
      if (tiles[i / 4][i % 4] == 0) empty[count++] = i;
    }
    if (count == 0) return;
    const uint8_t i = empty[nextRandom(count)];
    tiles[i / 4][i % 4] = nextRandom(10) == 0 ? 4 : 2;
  }

  bool move(Direction direction, RandomBelow nextRandom) {
    if (!slide(direction)) return false;
    spawn(nextRandom);
    return true;
  }

  bool canMove() const {
    for (uint8_t row = 0; row < 4; ++row) {
      for (uint8_t col = 0; col < 4; ++col) {
        const uint32_t value = tiles[row][col];
        if (value == 0 || (row < 3 && value == tiles[row + 1][col]) ||
            (col < 3 && value == tiles[row][col + 1])) return true;
      }
    }
    return false;
  }

  bool slide(Direction direction) {
    bool changed = false;
    for (uint8_t line = 0; line < 4; ++line) {
      uint32_t compact[4] = {};
      uint8_t count = 0;
      for (uint8_t offset = 0; offset < 4; ++offset) {
        const uint32_t value = at(direction, line, offset);
        if (value != 0) compact[count++] = value;
      }
      uint8_t write = 0;
      uint32_t merged[4] = {};
      for (uint8_t read = 0; read < count; ++read) {
        uint32_t value = compact[read];
        if (read + 1 < count && value == compact[read + 1]) {
          value += value;
          score += value;
          ++read;
        }
        merged[write++] = value;
      }
      for (uint8_t offset = 0; offset < 4; ++offset) {
        uint32_t &cell = at(direction, line, offset);
        if (cell != merged[offset]) changed = true;
        cell = merged[offset];
      }
    }
    return changed;
  }

 private:
  uint32_t &at(Direction direction, uint8_t line, uint8_t offset) {
    switch (direction) {
      case Direction::Up: return tiles[offset][line];
      case Direction::Down: return tiles[3 - offset][line];
      case Direction::Right: return tiles[line][3 - offset];
      case Direction::Left: return tiles[line][offset];
    }
    return tiles[line][offset];
  }
};

enum class Page : uint8_t { Welcome, Playing, GameOver };

struct Game {
  Board board;
  Page page = Page::Welcome;
  uint8_t progress = 0;

  // Returns true when the screen needs redrawing. Neutral rearms the input.
  bool poll(bool valid, bool msb, bool lsb, RandomBelow nextRandom) {
    if (!valid) {
      held = false;
      return false;
    }
    if (held) return false;
    held = true;
    const Direction direction = static_cast<Direction>((msb ? 2 : 0) | (lsb ? 1 : 0));
    if (page == Page::Playing) {
      const bool changed = board.move(direction, nextRandom);
      if (!board.canMove()) {
        page = Page::GameOver;
        return true;
      }
      return changed;
    }

    const Direction needed = page == Page::Welcome ? Direction::Down : Direction::Up;
    const uint8_t previous = progress;
    if (direction != needed) {
      progress = 0;
      return previous != 0;
    }
    if (++progress == 2) {
      progress = 0;
      if (page == Page::Welcome) {
        board = Board();
        board.spawn(nextRandom);
        board.spawn(nextRandom);
        page = Page::Playing;
      } else {
        page = Page::Welcome;
      }
    }
    return true;
  }

 private:
  bool held = false;
};

}  // namespace tilt2048

#endif
