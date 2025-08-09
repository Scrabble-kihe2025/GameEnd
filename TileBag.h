
#ifndef TILEBAG_H
#define TILEBAG_H

#include <vector>
#include <random>
#include "Tile.h"
using namespace std;

class TileBag {
public:
    TileBag();
    void shuffle();
    Tile drawTile();
    bool isEmpty();
    int remainingTiles();

private:
    vector<Tile> m_tiles;
    mt19937 m_rng;
};

#endif
