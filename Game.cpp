#include "Game.h"
#include "Constant.h"
#include <iostream>
#include <string>
#include <algorithm>
#include "TileBag.h"

using namespace std;

SDL_Texture* createTextTexture(TTF_Font* font, const string& text, SDL_Color color, SDL_Renderer* renderer) {
    if (!font) return nullptr;
    SDL_Surface* surface = TTF_RenderText_Blended(font, text.c_str(), color);
    if (!surface) {
        cout << "Failed to create text surface: " << TTF_GetError() << endl;
        return nullptr;
    }
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!texture) {
        cout << "Failed to create text texture: " << SDL_GetError() << endl;
    }
    SDL_FreeSurface(surface);
    return texture;
}

Game::Game() : m_isRunning(false), m_window(nullptr), m_renderer(nullptr),
               m_board(nullptr), m_tileBag(nullptr), m_dictionary(nullptr),
               m_font(nullptr), m_hudFont(nullptr), m_menuBackgroundTexture(nullptr),
               m_scoresPopupTexture(nullptr),
               m_gameBackgroundTexture(nullptr),
               m_guideTexture(nullptr), m_backButtonTexture(nullptr),
               m_currentPlayer(1),
               m_player1Score(0), m_player2Score(0),
               m_isFirstMove(true),
               m_isDragging(false), m_draggedTileOriginalIndex(-1),
               m_turnStartTime(0), m_gameMessageTimer(0), m_consecutivePasses(0),
               m_isShowingScores(false)
{}

Game::~Game() {
    cleanUp();
}

bool Game::init() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return false;
    m_window = SDL_CreateWindow("My Scrabble Game", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
    if (!m_window) return false;
    m_renderer = SDL_CreateRenderer(m_window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!m_renderer) return false;
    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) return false;
    if (TTF_Init() == -1) return false;

    m_font = TTF_OpenFont("assets/fonts/font.ttf", 48);
    if (!m_font) {
        cout << "ERROR loading main font: assets/fonts/font.ttf - " << TTF_GetError() << endl;
        return false;
    }
    m_hudFont = TTF_OpenFont("assets/fonts/font.ttf", 24);
    if (!m_hudFont) {
        cout << "ERROR loading HUD font: assets/fonts/font.ttf - " << TTF_GetError() << endl;
        return false;
    }

    if (!initMenu()) return false;

    m_currentState = GameState::MAIN_MENU;
    m_isRunning = true;
    return true;
}

bool Game::initMenu() {
    m_menuBackgroundTexture = IMG_LoadTexture(m_renderer, "assets/Background.png");
    if (!m_menuBackgroundTexture) return false;

    m_textColor = {255, 255, 255, 255};
    m_highlightColor = {255, 255, 0, 255};

    m_menuTextures["pvp"] = createTextTexture(m_font, "START", m_textColor, m_renderer);
    m_menuTextures["guide"] = createTextTexture(m_font, "GUIDE", m_textColor, m_renderer);

    if (!m_menuTextures["pvp"] || !m_menuTextures["guide"]) return false;

    int w, h;
    SDL_QueryTexture(m_menuTextures["pvp"], NULL, NULL, &w, &h);
    m_menuRects["pvp"] = {(SCREEN_WIDTH - w) / 2, 300, w, h};
    SDL_QueryTexture(m_menuTextures["guide"], NULL, NULL, &w, &h);
    m_menuRects["guide"] = {(SCREEN_WIDTH - w) / 2, 400, w, h};

    m_guideTexture = IMG_LoadTexture(m_renderer, "assets/guide.jpg");
    if (!m_guideTexture) {
        cout << "ERROR loading guide image: assets/guide.jpg - " << IMG_GetError() << endl;
        return false;
    }

    SDL_QueryTexture(m_guideTexture, NULL, NULL, &w, &h);

    float screenRatio = (float)(SCREEN_WIDTH - 100) / (SCREEN_HEIGHT - 100);
    float imageRatio = (float)w / h;

    int newW, newH;
    if (imageRatio > screenRatio) {
        newW = SCREEN_WIDTH - 100;
        newH = (int)((float)newW / imageRatio);
    } else {
        newH = SCREEN_HEIGHT - 100;
        newW = (int)((float)newH * imageRatio);
    }

    m_guideRect = {(SCREEN_WIDTH - newW) / 2, (SCREEN_HEIGHT - newH) / 2, newW, newH};
    m_backButtonTexture = createTextTexture(m_font, "BACK", m_textColor, m_renderer);
    if (!m_backButtonTexture) return false;

    SDL_QueryTexture(m_backButtonTexture, NULL, NULL, &w, &h);
    m_backButtonRect = {50, 50, w, h};

    return true;
}

void Game::run() {
    while (m_isRunning) {
        processEvents();
        update();
        render();
    }
}

void Game::processEvents() {
    SDL_Event e;
    while (SDL_PollEvent(&e) != 0) {
        if (e.type == SDL_QUIT) {
            m_isRunning = false;
        }

        switch (m_currentState) {
            case GameState::MAIN_MENU:
                handleMenuEvents(e);
                break;
            case GameState::GUIDE:
                handleGuideEvents(e);
                break;
            case GameState::PLAYING_PVP:
                handleGameEvents(e);
                break;
            case GameState::GAME_OVER:
                if (e.type == SDL_MOUSEBUTTONDOWN) {
                    int x, y;
                    SDL_GetMouseState(&x, &y);
                    SDL_Point mousePoint = {x, y};

                    if (SDL_PointInRect(&mousePoint, &m_gameOverRects["playAgain"])) {
                        cleanUpGameAssets();
                        if (initGameAssets()) {
                            m_currentState = GameState::PLAYING_PVP;
                        }
                    } else if (SDL_PointInRect(&mousePoint, &m_gameOverRects["backToMenu"])) {
                        cleanUpGameAssets();
                        m_currentState = GameState::MAIN_MENU;
                    }
                }
                break;
            default:
                break;
        }
    }
}

void Game::handleMenuEvents(SDL_Event& e) {
    if (e.type == SDL_MOUSEBUTTONDOWN) {
        int x, y;
        SDL_GetMouseState(&x, &y);
        SDL_Point mousePoint = {x, y};
        if (SDL_PointInRect(&mousePoint, &m_menuRects["pvp"])) {
            if (initGameAssets()) {
                m_currentState = GameState::PLAYING_PVP;
            }
        } else if (SDL_PointInRect(&mousePoint, &m_menuRects["guide"])) {
            m_currentState = GameState::GUIDE;
        }
    }
}

void Game::handleGuideEvents(SDL_Event& e) {
    if (e.type == SDL_MOUSEBUTTONDOWN) {
        int x, y;
        SDL_GetMouseState(&x, &y);
        SDL_Point mousePoint = {x, y};

        if (SDL_PointInRect(&mousePoint, &m_backButtonRect)) {
            m_currentState = GameState::MAIN_MENU;
        }
    }

    if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) {
        m_currentState = GameState::MAIN_MENU;
    }
}

void Game::handleGameEvents(SDL_Event& e) {
    auto& currentRack = (m_currentPlayer == 1) ? m_player1Rack : m_player2Rack;

    if (e.type == SDL_MOUSEBUTTONDOWN) {
        if (m_isDragging) return;
        int mouseX, mouseY;
        SDL_GetMouseState(&mouseX, &mouseY);
        SDL_Point mousePoint = {mouseX, mouseY};

        if (m_isShowingScores) {
            m_isShowingScores = false;
            return;
        }

        if (SDL_PointInRect(&mousePoint, &m_gameButtonRects["scores"])) {
            m_isShowingScores = true;
            return;
        }

        if (SDL_PointInRect(&mousePoint, &m_gameButtonRects["submit"])) { handleSubmit(); return; }
        if (SDL_PointInRect(&mousePoint, &m_gameButtonRects["recall"])) { recallTiles(); return; }
        if (SDL_PointInRect(&mousePoint, &m_gameButtonRects["pass"])) {
            setGameMessage("Player " + to_string(m_currentPlayer) + " passed.");
            m_consecutivePasses++;
            if (m_consecutivePasses >= 6) {
                endGame();
                return;
            }
            nextTurn();
            return;
        }

        for (size_t i = 0; i < currentRack.size(); ++i) {
            if (currentRack[i].letter != '\0') {
                SDL_Rect tileRect = { RACK_X + 5 + (int)i * (RACK_TILE_SIZE + 5), RACK_Y + (RACK_HEIGHT - RACK_TILE_SIZE) / 2, RACK_TILE_SIZE, RACK_TILE_SIZE };
                if (SDL_PointInRect(&mousePoint, &tileRect)) {
                    m_isDragging = true;
                    m_draggedTile = currentRack[i];
                    m_draggedTileOriginalIndex = i;
                    m_dragOffsetX = mouseX - tileRect.x;
                    m_dragOffsetY = mouseY - tileRect.y;
                    currentRack.erase(currentRack.begin() + i);
                    break;
                }
            }
        }
    }

    if (e.type == SDL_MOUSEBUTTONUP) {
        if (m_isDragging) {
            m_isDragging = false;
            int mouseX, mouseY;
            SDL_GetMouseState(&mouseX, &mouseY);
            SDL_Point mousePoint = {mouseX, mouseY};
            SDL_Rect boardRect = {BOARD_X_OFFSET, BOARD_Y_OFFSET, BOARD_PIXEL_SIZE, BOARD_PIXEL_SIZE};
            bool placedOnBoard = false;
            if (SDL_PointInRect(&mousePoint, &boardRect)) {
                int col = (mouseX - BOARD_X_OFFSET) / TILE_SIZE;
                int row = (mouseY - BOARD_Y_OFFSET) / TILE_SIZE;
                if (m_board->getTileAt(row, col).letter == ' ') {
                    m_board->placeTile(m_draggedTile, row, col, m_currentPlayer);
                    m_tilesOnBoardThisTurn.push_back({m_draggedTile, row, col});
                    placedOnBoard = true;
                }
            }
            if (!placedOnBoard) {
                currentRack.insert(currentRack.begin() + m_draggedTileOriginalIndex, m_draggedTile);
            } else {
                sort(m_tilesOnBoardThisTurn.begin(), m_tilesOnBoardThisTurn.end(),
                    [](const PlacedTile& a, const PlacedTile& b) {
                        if (a.row != b.row) return a.row < b.row;
                        return a.col < b.col;
                    });
            }
        }
    }
}

void Game::update() {
    if (!m_gameMessageText.empty()) {
        if (SDL_GetTicks() > m_gameMessageTimer) {
            m_gameMessageText.clear();
        }
    }
    if (m_currentState == GameState::PLAYING_PVP) {
        if (m_turnStartTime > 0) {
            Uint32 currentTime = SDL_GetTicks();
            if (currentTime - m_turnStartTime > TURN_DURATION) {
                setGameMessage("Time's up! Player " + to_string(m_currentPlayer) + "'s turn is skipped.");
                nextTurn();
            }
        }
    }
}

void Game::render() {
    SDL_RenderClear(m_renderer);
    switch (m_currentState) {
        case GameState::MAIN_MENU:
            renderMenu();
            break;
        case GameState::GUIDE:
            renderGuide();
            break;
        case GameState::PLAYING_PVP:
            renderGame();
            break;
        case GameState::GAME_OVER:
            renderGameOver();
            break;
        default:
            SDL_SetRenderDrawColor(m_renderer, 0, 0, 0, 255);
            SDL_RenderClear(m_renderer);
            break;
    }
    SDL_RenderPresent(m_renderer);
}

void Game::renderMenu() {
    SDL_RenderCopy(m_renderer, m_menuBackgroundTexture, NULL, NULL);
    SDL_RenderCopy(m_renderer, m_menuTextures["pvp"], NULL, &m_menuRects["pvp"]);
    SDL_RenderCopy(m_renderer, m_menuTextures["guide"], NULL, &m_menuRects["guide"]);
}

void Game::renderGuide() {
    SDL_SetRenderDrawColor(m_renderer, 30, 30, 30, 255);
    SDL_RenderClear(m_renderer);

    if (m_guideTexture) {
        SDL_RenderCopy(m_renderer, m_guideTexture, NULL, &m_guideRect);
    }

    if (m_backButtonTexture) {
        SDL_RenderCopy(m_renderer, m_backButtonTexture, NULL, &m_backButtonRect);
    }

    SDL_Texture* instructionTexture = createTextTexture(m_hudFont, "Press ESC or click BACK to return to menu", {255, 255, 255, 255}, m_renderer);
    if (instructionTexture) {
        int w, h;
        SDL_QueryTexture(instructionTexture, NULL, NULL, &w, &h);
        SDL_Rect instructionRect = {(SCREEN_WIDTH - w) / 2, SCREEN_HEIGHT - h - 20, w, h};
        SDL_RenderCopy(m_renderer, instructionTexture, NULL, &instructionRect);
        SDL_DestroyTexture(instructionTexture);
    }
}

void Game::renderGame() {
    if (m_gameBackgroundTexture) {
        SDL_RenderCopy(m_renderer, m_gameBackgroundTexture, NULL, NULL);
    } else {
        SDL_SetRenderDrawColor(m_renderer, 100, 100, 100, 255);
        SDL_RenderClear(m_renderer);
    }

    if (m_board) {
        m_board->render(m_renderer, m_tileTexturesP1, m_tileTexturesP2, m_tileTexturesLocked);
    }
    renderPlayerRack();
    if (!m_gameButtonTextures.empty()) {
        SDL_RenderCopy(m_renderer, m_gameButtonTextures["submit"], NULL, &m_gameButtonRects["submit"]);
        SDL_RenderCopy(m_renderer, m_gameButtonTextures["recall"], NULL, &m_gameButtonRects["recall"]);
        SDL_RenderCopy(m_renderer, m_gameButtonTextures["pass"], NULL, &m_gameButtonRects["pass"]);
        SDL_RenderCopy(m_renderer, m_gameButtonTextures["scores"], NULL, &m_gameButtonRects["scores"]);
    }
    renderDraggedTile();
    renderHUD();

    if (m_isShowingScores && m_scoresPopupTexture != nullptr) {
        SDL_RenderCopy(m_renderer, m_scoresPopupTexture, NULL, &m_scoresPopupRect);
    }
}

void Game::renderPlayerRack() {
    SDL_Rect rackRect = { RACK_X, RACK_Y, RACK_WIDTH, RACK_HEIGHT };
    SDL_SetRenderDrawColor(m_renderer, 50, 30, 10, 255);
    SDL_RenderFillRect(m_renderer, &rackRect);
    auto& currentRack = (m_currentPlayer == 1) ? m_player1Rack : m_player2Rack;
    auto& currentTextures = (m_currentPlayer == 1) ? m_tileTexturesP1 : m_tileTexturesP2;
    for (size_t i = 0; i < currentRack.size(); ++i) {
        char letter = currentRack[i].letter;
        if (letter != '\0') {
            SDL_Rect destRect = { RACK_X + 5 + (int)i * (RACK_TILE_SIZE + 5), RACK_Y + (RACK_HEIGHT - RACK_TILE_SIZE) / 2, RACK_TILE_SIZE, RACK_TILE_SIZE };
            auto it = currentTextures.find(letter);
            if (it != currentTextures.end()) {
                SDL_RenderCopy(m_renderer, it->second, NULL, &destRect);
            }
        }
    }
}

void Game::renderDraggedTile() {
    if (m_isDragging) {
        auto& currentTextures = (m_currentPlayer == 1) ? m_tileTexturesP1 : m_tileTexturesP2;
        int mouseX, mouseY;
        SDL_GetMouseState(&mouseX, &mouseY);
        auto it = currentTextures.find(m_draggedTile.letter);
        if (it != currentTextures.end()) {
            SDL_Rect destRect = { mouseX - m_dragOffsetX, mouseY - m_dragOffsetY, RACK_TILE_SIZE, RACK_TILE_SIZE };
            SDL_RenderCopy(m_renderer, it->second, NULL, &destRect);
        }
    }
}

bool Game::initGameAssets() {
    m_player1Score = 0;
    m_player2Score = 0;
    m_consecutivePasses = 0;

    if (!m_board) m_board = new Board(); else *m_board = Board();
    if (!m_tileBag) m_tileBag = new TileBag(); else *m_tileBag = TileBag();
    if (!m_dictionary) m_dictionary = new Dictionary("assets/dictionary.txt");

    if (!m_gameBackgroundTexture) {
        m_gameBackgroundTexture = IMG_LoadTexture(m_renderer, "assets/background2.png");
        if (!m_gameBackgroundTexture) {
            cout << "WARNING: Could not load game background: assets/background2.png - " << IMG_GetError() << endl;
        }
    }

    m_player1Rack.clear();
    m_player2Rack.clear();
    m_tileBag->shuffle();
    for (int i = 0; i < 7; ++i) {
        if (!m_tileBag->isEmpty()) m_player1Rack.push_back(m_tileBag->drawTile());
        if (!m_tileBag->isEmpty()) m_player2Rack.push_back(m_tileBag->drawTile());
    }

    if (m_tileTexturesP1.empty()) {
        for (char c = 'A'; c <= 'Z'; ++c) {
            m_tileTexturesP1[c] = IMG_LoadTexture(m_renderer, ("assets/Tileblue/" + string(1, c) + ".png").c_str());
            if (!m_tileTexturesP1[c]) return false;
        }
        m_tileTexturesP1[' '] = IMG_LoadTexture(m_renderer, "assets/tiles/BLANK.png");
    }
    if (m_tileTexturesP2.empty()) {
        for (char c = 'A'; c <= 'Z'; ++c) {
            m_tileTexturesP2[c] = IMG_LoadTexture(m_renderer, ("assets/Tilered/" + string(1, c) + ".png").c_str());
            if (!m_tileTexturesP2[c]) return false;
        }
        m_tileTexturesP2[' '] = IMG_LoadTexture(m_renderer, "assets/tiles/BLANK.png");
    }
    if (m_tileTexturesLocked.empty()) {
        for (char c = 'A'; c <= 'Z'; ++c) {
            m_tileTexturesLocked[c] = IMG_LoadTexture(m_renderer, ("assets/TileLocked/" + string(1, c) + ".png").c_str());
            if (!m_tileTexturesLocked[c]) return false;
        }
    }
    if (m_gameButtonTextures.empty()) {
        m_gameButtonTextures["submit"] = IMG_LoadTexture(m_renderer, "assets/buttons/submit.png");
        m_gameButtonTextures["recall"] = IMG_LoadTexture(m_renderer, "assets/buttons/recall.png");
        m_gameButtonTextures["pass"] = IMG_LoadTexture(m_renderer, "assets/buttons/pass.png");
        m_gameButtonTextures["scores"] = IMG_LoadTexture(m_renderer, "assets/buttons/help_button.png");
        if (!m_gameButtonTextures["submit"] || !m_gameButtonTextures["recall"] || !m_gameButtonTextures["pass"] || !m_gameButtonTextures["scores"]) return false;

        int w, h;
        SDL_QueryTexture(m_gameButtonTextures["submit"], NULL, NULL, &w, &h);
        m_gameButtonRects["submit"] = {BOARD_X_OFFSET + BOARD_PIXEL_SIZE + 30, 250, w-100, h-30};
        SDL_QueryTexture(m_gameButtonTextures["recall"], NULL, NULL, &w, &h);
        m_gameButtonRects["recall"] = {BOARD_X_OFFSET + BOARD_PIXEL_SIZE + 30, 250 + (h-30) + 10, w-100, h-30};
        SDL_QueryTexture(m_gameButtonTextures["pass"], NULL, NULL, &w, &h);
        m_gameButtonRects["pass"] = {BOARD_X_OFFSET + BOARD_PIXEL_SIZE + 30, 250 + 2*(h-30) + 20, w-100, h-30};
        SDL_QueryTexture(m_gameButtonTextures["scores"], NULL, NULL, &w, &h);
        m_gameButtonRects["scores"] = {BOARD_X_OFFSET + BOARD_PIXEL_SIZE + 30, 250 + 3*(h-30) + 30, w-100, h-30};
    }

    if (!m_scoresPopupTexture) {
        m_scoresPopupTexture = IMG_LoadTexture(m_renderer, "assets/ui/scores_popup.png");
        if (!m_scoresPopupTexture) {
            cout << "ERROR loading scores popup: assets/ui/scores_popup.png - " << IMG_GetError() << endl;
            return false;
        }
        int w, h;
        SDL_QueryTexture(m_scoresPopupTexture, NULL, NULL, &w, &h);
        m_scoresPopupRect = {(SCREEN_WIDTH - w) / 2, (SCREEN_HEIGHT - h) / 2, w, h};
    }

    m_currentPlayer = 1;
    m_isFirstMove = true;
    m_turnStartTime = SDL_GetTicks();
    return true;
}

void Game::cleanUpGameAssets() {
    if (m_board) { delete m_board; m_board = nullptr; }
    if (m_tileBag) { delete m_tileBag; m_tileBag = nullptr; }
    if (m_dictionary) { delete m_dictionary; m_dictionary = nullptr; }

    for (auto const& pair : m_tileTexturesP1) { if(pair.second) SDL_DestroyTexture(pair.second); }
    m_tileTexturesP1.clear();
    for (auto const& pair : m_tileTexturesP2) { if(pair.second) SDL_DestroyTexture(pair.second); }
    m_tileTexturesP2.clear();
    for (auto const& pair : m_gameButtonTextures) { if(pair.second) SDL_DestroyTexture(pair.second); }
    m_gameButtonTextures.clear();

    if (m_scoresPopupTexture) {
        SDL_DestroyTexture(m_scoresPopupTexture);
        m_scoresPopupTexture = nullptr;
    }

    if (m_gameBackgroundTexture) {
        SDL_DestroyTexture(m_gameBackgroundTexture);
        m_gameBackgroundTexture = nullptr;
    }

    m_player1Rack.clear();
    m_player2Rack.clear();
    m_tilesOnBoardThisTurn.clear();
    m_gameOverRects.clear();
}

void Game::cleanUpMenu() {
    if(m_menuBackgroundTexture) { SDL_DestroyTexture(m_menuBackgroundTexture); m_menuBackgroundTexture = nullptr; }
    for (auto const& pair : m_menuTextures) { if(pair.second) SDL_DestroyTexture(pair.second); }
    m_menuTextures.clear();

    if (m_guideTexture) {
        SDL_DestroyTexture(m_guideTexture);
        m_guideTexture = nullptr;
    }
    if (m_backButtonTexture) {
        SDL_DestroyTexture(m_backButtonTexture);
        m_backButtonTexture = nullptr;
    }
}

void Game::cleanUp() {
    cleanUpGameAssets();
    cleanUpMenu();

    if(m_font) { TTF_CloseFont(m_font); m_font = nullptr; }
    if(m_hudFont) { TTF_CloseFont(m_hudFont); m_hudFont = nullptr; }

    SDL_DestroyRenderer(m_renderer);
    SDL_DestroyWindow(m_window);
    m_renderer = nullptr;
    m_window = nullptr;

    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
}

void Game::recallTiles() {
    auto& currentRack = (m_currentPlayer == 1) ? m_player1Rack : m_player2Rack;
    for (const auto& placedTile : m_tilesOnBoardThisTurn) {
        m_board->removeTile(placedTile.row, placedTile.col);
        currentRack.push_back(placedTile.tile);
    }
    m_tilesOnBoardThisTurn.clear();
    setGameMessage("Tiles recalled!");
}

void Game::handleSubmit() {
    if (m_tilesOnBoardThisTurn.empty()) {
        setGameMessage("You haven't placed any tiles!");
        return;
    }
    vector<string> wordsFound;
    if (validateMove(wordsFound))
    {
        int scoreThisTurn = calculateScore(m_tilesOnBoardThisTurn, wordsFound);
        auto& currentRack = (m_currentPlayer == 1) ? m_player1Rack : m_player2Rack;
        if (m_currentPlayer == 1) {
            m_player1Score += scoreThisTurn;
        } else {
            m_player2Score += scoreThisTurn;
        }
        string msg = "Player " + to_string(m_currentPlayer) + " scored " + to_string(scoreThisTurn) + " points!";
        setGameMessage(msg);
        int tilesToDraw = m_tilesOnBoardThisTurn.size();
        for(int i = 0; i < tilesToDraw; ++i) {
            if(!m_tileBag->isEmpty()) {
                currentRack.push_back(m_tileBag->drawTile());
            }
        }
        for (const auto& pTile : m_tilesOnBoardThisTurn) {
             m_board->placeTile(pTile.tile, pTile.row, pTile.col, 3);
        }
        m_board->lockTiles();
        m_tilesOnBoardThisTurn.clear();
        m_isFirstMove = false;
        m_consecutivePasses = 0;
        if (currentRack.empty() && m_tileBag->isEmpty()) {
            endGame();
            return;
        }
        nextTurn();
    } else {
        recallTiles();
    }
}

bool Game::validateMove(vector<string>& wordsFound) {
    const auto& tiles = m_tilesOnBoardThisTurn;
    if (tiles.empty()) return false;
    bool isHorizontal = true, isVertical = true;
    int firstRow = tiles[0].row, firstCol = tiles[0].col;
    for (size_t i = 1; i < tiles.size(); ++i) {
        if (tiles[i].row != firstRow) isHorizontal = false;
        if (tiles[i].col != firstCol) isVertical = false;
    }
    if (!isHorizontal && !isVertical) {
        setGameMessage("Error: Tiles must be in a single row or column.");
        return false;
    }
    if (m_isFirstMove) {
        bool centerCovered = false;
        for (const auto& tile : tiles) { if (tile.row == 7 && tile.col == 7) { centerCovered = true; break; } }
        if (!centerCovered) {
            setGameMessage("Error: First move must cover the center star.");
            return false;
        }
    }
    wordsFound.clear();
    bool connectedToOldTile = false;
    vector<string> uniqueWords;
    for (const auto& tile : tiles) {
        if (isHorizontal || tiles.size() == 1) {
            string word;
            int startCol = tile.col;
            while (startCol > 0 && m_board->getTileAt(tile.row, startCol - 1).letter != ' ') startCol--;
            int tempCol = startCol;
            while (tempCol < GRID_SIZE && m_board->getTileAt(tile.row, tempCol).letter != ' ') {
                word += m_board->getTileAt(tile.row, tempCol).letter;
                bool isNew = false;
                for (const auto& p : tiles) if (p.row == tile.row && p.col == tempCol) isNew = true;
                if (!isNew) connectedToOldTile = true;
                tempCol++;
            }
            if (word.length() > 1) uniqueWords.push_back(word);
        }
        if (isVertical || tiles.size() == 1) {
            string word;
            int startRow = tile.row;
            while (startRow > 0 && m_board->getTileAt(startRow - 1, tile.col).letter != ' ') startRow--;
            int tempRow = startRow;
            while (tempRow < GRID_SIZE && m_board->getTileAt(tempRow, tile.col).letter != ' ') {
                word += m_board->getTileAt(tempRow, tile.col).letter;
                bool isNew = false;
                for (const auto& p : tiles) if (p.row == tempRow && p.col == tile.col) isNew = true;
                if (!isNew) connectedToOldTile = true;
                tempRow++;
            }
            if (word.length() > 1) uniqueWords.push_back(word);
        }
    }
    if (!m_isFirstMove && !connectedToOldTile && !tiles.empty()) {
        setGameMessage("Error: New words must connect to existing tiles.");
        return false;
    }
    sort(uniqueWords.begin(), uniqueWords.end());
    uniqueWords.erase(unique(uniqueWords.begin(), uniqueWords.end()), uniqueWords.end());
    wordsFound = uniqueWords;
    if (wordsFound.empty() && m_isFirstMove && tiles.size() < 2) {
        setGameMessage("Error: First move must be at least 2 letters.");
        return false;
    }
    if (wordsFound.empty() && !connectedToOldTile) {
         setGameMessage("Error: Your move doesn't form any words.");
         return false;
    }
    for (const auto& word : wordsFound) {
        if (!m_dictionary->isWordValid(word)) {
            setGameMessage("Error: '" + word + "' is not a valid word.");
            return false;
        }
    }
    return true;
}

int Game::calculateScore(const vector<PlacedTile>& placedTiles, const vector<string>& words) {
    int totalScore = 0;
    for (const auto& word : words) {
        int wordScore = 0;
        int wordMultiplier = 1;
        bool isHorizontal = true;
        int startR = -1, startC = -1;
        for(int r=0; r<15 && startR == -1; ++r) for(int c=0; c<15; ++c){
            if(c + word.length() <= 15) {
                string hWord = "";
                for(size_t i=0; i<word.length();++i) hWord += m_board->getTileAt(r,c+i).letter;
                if(hWord == word) {startR = r; startC = c; isHorizontal = true; break;}
            }
            if(r + word.length() <= 15) {
                string vWord = "";
                for(size_t i=0; i<word.length();++i) vWord += m_board->getTileAt(r+i,c).letter;
                if(vWord == word) {startR = r; startC = c; isHorizontal = false; break;}
            }
        }
        if(startR == -1) continue;
        for (size_t i = 0; i < word.length(); ++i) {
            int r = isHorizontal ? startR : startR + i;
            int c = isHorizontal ? startC + i : startC;
            int letterScore = m_board->getTileAt(r, c).value;
            bool isNewTile = false;
            for(const auto& p : placedTiles) if(p.row == r && p.col == c) isNewTile = true;
            if (isNewTile) {
                Bonus bonus = m_board->getBonusAt(r, c);
                switch (bonus) {
                    case Bonus::DOUBLE_LETTER: letterScore *= 2; break;
                    case Bonus::TRIPLE_LETTER: letterScore *= 3; break;
                    case Bonus::DOUBLE_WORD: wordMultiplier *= 2; break;
                    case Bonus::TRIPLE_WORD: wordMultiplier *= 3; break;
                    default: break;
                }
            }
            wordScore += letterScore;
        }
        totalScore += wordScore * wordMultiplier;
    }
    if (placedTiles.size() == 7) totalScore += 50;
    return totalScore;
}

void Game::setGameMessage(const string& text) {
    m_gameMessageText = text;
    m_gameMessageTimer = SDL_GetTicks() + 3000;
}

void Game::renderHUD() {
    SDL_Color white = {255, 255, 255, 255};
    SDL_Color yellow = {255, 255, 0, 255};
    SDL_Color mess = {0, 0, 0, 255};
    Uint32 timeElapsed = SDL_GetTicks() - m_turnStartTime;
    Uint32 timeLeft = (TURN_DURATION > timeElapsed) ? (TURN_DURATION - timeElapsed) : 0;
    int secondsLeft = timeLeft / 1000;
    string timerText = "Time: " + to_string(secondsLeft);
    string p1ScoreText = "P1 Score: " + to_string(m_player1Score);
    string p2ScoreText = "P2 Score: " + to_string(m_player2Score);
    string tilesLeftText = "Tiles Left: " +to_string(m_tileBag->remainingTiles());
    string turnText = "Turn: PLAYER " + to_string(m_currentPlayer);

    SDL_Color timerColor = white;
    if (secondsLeft <= 10) { timerColor = {255, 100, 100, 255}; }

    SDL_Texture* p1ScoreTexture = createTextTexture(m_hudFont, p1ScoreText, (m_currentPlayer == 1 ? yellow : white), m_renderer);
    SDL_Texture* p2ScoreTexture = createTextTexture(m_hudFont, p2ScoreText, (m_currentPlayer == 2 ? yellow : white), m_renderer);
    SDL_Texture* tilesLeftTexture = createTextTexture(m_hudFont, tilesLeftText, white, m_renderer);
    SDL_Texture* turnTexture = createTextTexture(m_hudFont, turnText, yellow, m_renderer);
    SDL_Texture* timerTexture = createTextTexture(m_hudFont, timerText, timerColor, m_renderer);

    int w, h;
    SDL_QueryTexture(turnTexture, NULL, NULL, &w, &h);
    SDL_Rect turnRect = {BOARD_X_OFFSET + BOARD_PIXEL_SIZE + 50, 50, w, h};
    SDL_RenderCopy(m_renderer, turnTexture, NULL, &turnRect);

    SDL_QueryTexture(p1ScoreTexture, NULL, NULL, &w, &h);
    SDL_Rect p1Rect = {BOARD_X_OFFSET + BOARD_PIXEL_SIZE + 50, 100, w, h};
    SDL_RenderCopy(m_renderer, p1ScoreTexture, NULL, &p1Rect);

    SDL_QueryTexture(p2ScoreTexture, NULL, NULL, &w, &h);
    SDL_Rect p2Rect = {BOARD_X_OFFSET + BOARD_PIXEL_SIZE + 50, 130, w, h};
    SDL_RenderCopy(m_renderer, p2ScoreTexture, NULL, &p2Rect);

    SDL_QueryTexture(tilesLeftTexture, NULL, NULL, &w, &h);
    SDL_Rect tilesLeftRect = {BOARD_X_OFFSET + BOARD_PIXEL_SIZE + 50, 160, w, h};
    SDL_RenderCopy(m_renderer, tilesLeftTexture, NULL, &tilesLeftRect);

    SDL_QueryTexture(timerTexture, NULL, NULL, &w, &h);
    SDL_Rect timerRect = {BOARD_X_OFFSET + BOARD_PIXEL_SIZE + 50, 190, w, h};
    SDL_RenderCopy(m_renderer, timerTexture, NULL, &timerRect);

    SDL_DestroyTexture(p1ScoreTexture);
    SDL_DestroyTexture(p2ScoreTexture);
    SDL_DestroyTexture(tilesLeftTexture);
    SDL_DestroyTexture(turnTexture);
    SDL_DestroyTexture(timerTexture);

    if (!m_gameMessageText.empty()) {
        SDL_Texture* messageTexture = createTextTexture(m_hudFont, m_gameMessageText, mess, m_renderer);
        SDL_QueryTexture(messageTexture, NULL, NULL, &w, &h);
        SDL_Rect messageRect = {(SCREEN_WIDTH - w) / 2-140, 290, w, h};
        SDL_RenderCopy(m_renderer, messageTexture, NULL, &messageRect);
        SDL_DestroyTexture(messageTexture);
    }
}

void Game::nextTurn() {
    if (!m_tilesOnBoardThisTurn.empty()) {
        recallTiles();
    }
    m_currentPlayer = (m_currentPlayer == 1) ? 2 : 1;
    m_turnStartTime = SDL_GetTicks();
    setGameMessage("Player " + to_string(m_currentPlayer) + "'s Turn!");
}

void Game::endGame() {
    setGameMessage("GAME OVER!");
    m_currentState = GameState::GAME_OVER;

    int p1RemainingScore = 0;
    for (const auto& tile : m_player1Rack) { p1RemainingScore += tile.value; }

    int p2RemainingScore = 0;
    for (const auto& tile : m_player2Rack) { p2RemainingScore += tile.value; }

    if (m_player1Rack.empty()) {
        m_player1Score += p2RemainingScore;
        m_player2Score -= p2RemainingScore;
    } else if (m_player2Rack.empty()) {
        m_player2Score += p1RemainingScore;
        m_player1Score -= p1RemainingScore;
    } else { // Hết game do pass
        m_player1Score -= p1RemainingScore;
        m_player2Score -= p2RemainingScore;
    }
}

void Game::renderGameOver() {
    if (m_gameBackgroundTexture) {
        SDL_RenderCopy(m_renderer, m_gameBackgroundTexture, NULL, NULL);
    } else {
        SDL_SetRenderDrawColor(m_renderer, 30, 30, 30, 255);
        SDL_RenderClear(m_renderer);
    }

    string winnerText;
    if (m_player1Score > m_player2Score) winnerText = "PLAYER 1 WINS!";
    else if (m_player2Score > m_player1Score) winnerText = "PLAYER 2 WINS!";
    else winnerText = "IT'S A DRAW!";

    string finalP1Score = "P1 Final Score: " + to_string(m_player1Score);
    string finalP2Score = "P2 Final Score: " + to_string(m_player2Score);

    int w, h;
    SDL_Texture* tex = nullptr;

    tex = createTextTexture(m_font, winnerText, m_highlightColor, m_renderer);
    if (tex) {
        SDL_QueryTexture(tex, NULL, NULL, &w, &h);
        SDL_Rect rect = {(SCREEN_WIDTH - w) / 2, 150, w, h};
        SDL_RenderCopy(m_renderer, tex, NULL, &rect);
        SDL_DestroyTexture(tex);
    }

    tex = createTextTexture(m_font, finalP1Score, m_textColor, m_renderer);
    if (tex) {
        SDL_QueryTexture(tex, NULL, NULL, &w, &h);
        SDL_Rect rect = {(SCREEN_WIDTH - w) / 2, 250, w, h};
        SDL_RenderCopy(m_renderer, tex, NULL, &rect);
        SDL_DestroyTexture(tex);
    }

    tex = createTextTexture(m_font, finalP2Score, m_textColor, m_renderer);
    if (tex) {
        SDL_QueryTexture(tex, NULL, NULL, &w, &h);
        SDL_Rect rect = {(SCREEN_WIDTH - w) / 2, 320, w, h};
        SDL_RenderCopy(m_renderer, tex, NULL, &rect);
        SDL_DestroyTexture(tex);
    }

    tex = createTextTexture(m_font, "Play Again", m_textColor, m_renderer);
    if (tex) {
        SDL_QueryTexture(tex, NULL, NULL, &w, &h);
        m_gameOverRects["playAgain"] = {(SCREEN_WIDTH / 2) - w - 50, 450, w, h};
        SDL_RenderCopy(m_renderer, tex, NULL, &m_gameOverRects["playAgain"]);
        SDL_DestroyTexture(tex);
    }

    tex = createTextTexture(m_font, "Back to Menu", m_textColor, m_renderer);
    if (tex) {
        SDL_QueryTexture(tex, NULL, NULL, &w, &h);
        m_gameOverRects["backToMenu"] = {(SCREEN_WIDTH / 2) + 50, 450, w, h};
        SDL_RenderCopy(m_renderer, tex, NULL, &m_gameOverRects["backToMenu"]);
        SDL_DestroyTexture(tex);
    }
}
