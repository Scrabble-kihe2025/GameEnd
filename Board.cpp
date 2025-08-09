#include "Board.h"
#include <iostream>

Board::Board() : m_boardTexture(nullptr)  {
    for (int i = 0; i < 15; ++i) {
        for (int j = 0; j < 15; ++j) {
            m_grid[i][j] = {' ', 0, 0};
            m_bonusGrid[i][j] = Bonus::NONE;
        }
    }

    m_bonusGrid[0][0] = m_bonusGrid[0][7] = m_bonusGrid[0][14] = Bonus::TRIPLE_WORD;
    m_bonusGrid[7][0] = m_bonusGrid[7][14] = Bonus::TRIPLE_WORD;
    m_bonusGrid[14][0] = m_bonusGrid[14][7] = m_bonusGrid[14][14] = Bonus::TRIPLE_WORD;

    m_bonusGrid[1][1] = m_bonusGrid[2][2] = m_bonusGrid[3][3] = m_bonusGrid[4][4] = Bonus::DOUBLE_WORD;
    m_bonusGrid[1][13] = m_bonusGrid[2][12] = m_bonusGrid[3][11] = m_bonusGrid[4][10] = Bonus::DOUBLE_WORD;
    m_bonusGrid[13][1] = m_bonusGrid[12][2] = m_bonusGrid[11][3] = m_bonusGrid[10][4] = Bonus::DOUBLE_WORD;
    m_bonusGrid[13][13] = m_bonusGrid[12][12] = m_bonusGrid[11][11] = m_bonusGrid[10][10] = Bonus::DOUBLE_WORD;
    m_bonusGrid[7][7] = Bonus::DOUBLE_WORD;

    m_bonusGrid[1][5] = m_bonusGrid[1][9] = Bonus::TRIPLE_LETTER;
    m_bonusGrid[5][1] = m_bonusGrid[5][5] = m_bonusGrid[5][9] = m_bonusGrid[5][13] = Bonus::TRIPLE_LETTER;
    m_bonusGrid[9][1] = m_bonusGrid[9][5] = m_bonusGrid[9][9] = m_bonusGrid[9][13] = Bonus::TRIPLE_LETTER;
    m_bonusGrid[13][5] = m_bonusGrid[13][9] = Bonus::TRIPLE_LETTER;

    m_bonusGrid[0][3] = m_bonusGrid[0][11] = Bonus::DOUBLE_LETTER;
    m_bonusGrid[2][6] = m_bonusGrid[2][8] = Bonus::DOUBLE_LETTER;
    m_bonusGrid[3][0] = m_bonusGrid[3][7] = m_bonusGrid[3][14] = Bonus::DOUBLE_LETTER;
    m_bonusGrid[6][2] = m_bonusGrid[6][6] = m_bonusGrid[6][8] = m_bonusGrid[6][12] = Bonus::DOUBLE_LETTER;
    m_bonusGrid[7][3] = m_bonusGrid[7][11] = Bonus::DOUBLE_LETTER;
    m_bonusGrid[8][2] = m_bonusGrid[8][6] = m_bonusGrid[8][8] = m_bonusGrid[8][12] = Bonus::DOUBLE_LETTER;
    m_bonusGrid[11][0] = m_bonusGrid[11][7] = m_bonusGrid[11][14] = Bonus::DOUBLE_LETTER;
    m_bonusGrid[12][6] = m_bonusGrid[12][8] = Bonus::DOUBLE_LETTER;
    m_bonusGrid[14][3] = m_bonusGrid[14][11] = Bonus::DOUBLE_LETTER;
}

Board::~Board() {
    if (m_boardTexture) {
        SDL_DestroyTexture(m_boardTexture);
        m_boardTexture = nullptr;
    }
}

void Board::render(SDL_Renderer* renderer,
                   const map<char, SDL_Texture*>& texP1,
                   const map<char, SDL_Texture*>& texP2,
                   const map<char, SDL_Texture*>& texLocked)
{
    renderGrid(renderer);

    for (int row = 0; row < 15; ++row) {
        for (int col = 0; col < 15; ++col) {
            const Tile& tile = m_grid[row][col];
            if (tile.letter != ' ') {
                const map<char, SDL_Texture*>* textureSet = nullptr;

                switch (tile.owner) {
                    case 1: textureSet = &texP1; break;
                    case 2: textureSet = &texP2; break;
                    case 3: textureSet = &texLocked; break;
                    default: break;
                }

                if (textureSet) {
                    auto it = textureSet->find(tile.letter);
                    if (it != textureSet->end() && it->second != nullptr) {
                        SDL_Rect destRect = { BOARD_X_OFFSET + col * TILE_SIZE, BOARD_Y_OFFSET + row * TILE_SIZE, TILE_SIZE, TILE_SIZE };
                        SDL_RenderCopy(renderer, it->second, NULL, &destRect);
                    }
                }
            }
        }
    }
}

void Board::placeTile(Tile tile, int row, int col, int player) {
    if (row >= 0 && row < GRID_SIZE && col >= 0 && col < GRID_SIZE) {
        m_grid[row][col] = {tile.letter, tile.value, player};
    }
}

void Board::removeTile(int row, int col) {
    if (row >= 0 && row < GRID_SIZE && col >= 0 && col < GRID_SIZE) {
        m_grid[row][col] = {' ', 0, 0};
    }
}

Tile Board::getTileAt(int row, int col) const {
    if (row >= 0 && row < GRID_SIZE && col >= 0 && col < GRID_SIZE) {
        return m_grid[row][col];
    }
    return {'\0', -1, 0};
}

Bonus Board::getBonusAt(int row, int col) const {
    if (row >= 0 && row < GRID_SIZE && col >= 0 && col < GRID_SIZE) {
        return m_bonusGrid[row][col];
    }
    return Bonus::NONE;
}

void Board::lockTiles() {
    for (int i = 0; i < 15; ++i) {
        for (int j = 0; j < 15; ++j) {

            if (m_grid[i][j].owner == 1 || m_grid[i][j].owner == 2) {
                m_grid[i][j].owner = 3; // 3 = locked
            }
        }
    }
}

void Board::renderGrid(SDL_Renderer* renderer) {
    if (!m_boardTexture) {
        m_boardTexture = IMG_LoadTexture(renderer, "assets/map.png");
        if (!m_boardTexture) {
            cout << "Failed to load board texture: " << IMG_GetError() << endl;
        }
    }
    if (m_boardTexture) {
        SDL_Rect destRect = { BOARD_X_OFFSET, BOARD_Y_OFFSET, BOARD_PIXEL_SIZE, BOARD_PIXEL_SIZE };
        SDL_RenderCopy(renderer, m_boardTexture, NULL, &destRect);
    }
}
