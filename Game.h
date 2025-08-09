#ifndef GAME_H
#define GAME_H

#include <SDL.h>
#include <SDL_ttf.h>
#include <vector>
#include <map>
#include <string>
#include "Board.h"
#include "TileBag.h"
#include "Dictionary.h"

struct PlacedTile {
    Tile tile;
    int row, col;
};

enum class GameState {
    MAIN_MENU,
    PLAYING_PVP,
    PLAYING_AI,
    GUIDE,
    GAME_OVER,
    EXIT
};

class Game {
public:
    Game();
    ~Game();
    bool init();
    void run();

private:
    void processEvents();
    void update();
    void render();
    void cleanUp();

    bool initMenu();
    void handleMenuEvents(SDL_Event& e);
    void renderMenu();
    void cleanUpMenu();

    void handleGuideEvents(SDL_Event& e);
    void renderGuide();

    bool initGameAssets();
    void handleGameEvents(SDL_Event& e);
    void renderGame();
    void renderPlayerRack();
    void renderDraggedTile();
    void cleanUpGameAssets();
    void renderHUD();
    void renderGameOver();
    void setGameMessage(const std::string& text);

    void handleSubmit();
    void recallTiles();
    void nextTurn();
    void endGame();
    bool validateMove(std::vector<std::string>& wordsFound);
    int calculateScore(const std::vector<PlacedTile>& placedTiles, const std::vector<std::string>& words);

    bool m_isRunning;
    SDL_Window* m_window;
    SDL_Renderer* m_renderer;
    GameState m_currentState;

    Board* m_board;
    TileBag* m_tileBag;
    Dictionary* m_dictionary;

    int m_currentPlayer;
    int m_player1Score, m_player2Score;
    std::vector<Tile> m_player1Rack;
    std::vector<Tile> m_player2Rack;
    int m_consecutivePasses;
    std::vector<PlacedTile> m_tilesOnBoardThisTurn;
    bool m_isFirstMove;

    bool m_isDragging;
    Tile m_draggedTile;
    int m_draggedTileOriginalIndex;
    int m_dragOffsetX, m_dragOffsetY;

    Uint32 m_turnStartTime;
    const Uint32 TURN_DURATION = 60000;

    TTF_Font* m_font;
    TTF_Font* m_hudFont;
    SDL_Texture* m_menuBackgroundTexture;
    SDL_Color m_textColor;
    SDL_Color m_highlightColor;
    SDL_Texture* m_scoresPopupTexture;
    SDL_Rect m_scoresPopupRect;
    bool m_isShowingScores;
    std::map<std::string, SDL_Texture*> m_menuTextures;
    std::map<std::string, SDL_Rect> m_menuRects;

    SDL_Texture* m_guideTexture;
    SDL_Rect m_guideRect;
    SDL_Texture* m_backButtonTexture;
    SDL_Rect m_backButtonRect;

    SDL_Texture* m_gameBackgroundTexture;

    std::map<char, SDL_Texture*> m_tileTexturesP1;
    std::map<char, SDL_Texture*> m_tileTexturesP2;
    std::map<char, SDL_Texture*> m_tileTexturesLocked;
    std::map<std::string, SDL_Texture*> m_gameButtonTextures;
    std::map<std::string, SDL_Rect> m_gameButtonRects;

    std::map<std::string, SDL_Rect> m_gameOverRects;

    std::string m_gameMessageText;
    Uint32 m_gameMessageTimer;
};

#endif
