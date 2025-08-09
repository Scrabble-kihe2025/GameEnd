#ifndef BOARD_H
#define BOARD_H

#include <SDL.h>
#include <SDL_image.h>
#include <vector>
#include <map>
#include "Constant.h"
#include "Tile.h"

using namespace std;

enum class Bonus {
    NONE,
    DOUBLE_LETTER,
    TRIPLE_LETTER,
    DOUBLE_WORD,
    TRIPLE_WORD
};

class Board {
public:
    Board();
    ~Board();

    void render(SDL_Renderer* renderer,
                const map<char, SDL_Texture*>& texP1,
                const map<char, SDL_Texture*>& texP2,
                const map<char, SDL_Texture*>& texLocked);

    void placeTile(Tile tile, int row, int col, int player);
    void removeTile(int row, int col);
    Tile getTileAt(int row, int col) const;
    Bonus getBonusAt(int row, int col) const;

    void lockTiles();

private:
    bool loadBoardTexture();
    void renderGrid(SDL_Renderer* renderer);

    Tile m_grid[15][15];
    Bonus m_bonusGrid[15][15];
    SDL_Texture* m_boardTexture;
};

#endif // BOARD_H
