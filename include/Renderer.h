#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include "Types.h"
#include "GameSession.h"
#include "VersusNetwork.h"

namespace Tetris {

// [Phase 3 新增] 連線大廳畫面資料（由 main.cpp 傳入 Renderer）
struct LobbyViewState {
    bool isHostSelected = true;
    std::string ipInput = "127.0.0.1";
    std::string localIp;
    std::string statusText;
    ConnectionState connectionState = ConnectionState::Disconnected;
};

class Renderer {
public:
    explicit Renderer(const std::string& fontPath);

    // 單人模式主繪製入口
    void render(sf::RenderWindow& window, const GameSession& session, GameState state,
                GameModeType selectedMode = GameModeType::Marathon,
                const LobbyDisplayState* lobby = nullptr,
                const VersusSnapshot* opponent = nullptr,
                bool versusVictory = false,
                bool versusDisconnected = false);

    // [Phase 3 新增] 連線大廳與雙人對戰畫面入口
    void renderLobby(sf::RenderWindow& window, const LobbyViewState& lobby);
    void renderVersus(sf::RenderWindow& window, const GameSession& localSession,
                      const OpponentSnapshot& opponent, GameState state);

private:
    // 繪製拆分輔助函式
    void drawBoard(sf::RenderWindow& window, const Board& board);
    void drawTetromino(sf::RenderWindow& window, const Tetromino& piece, bool isGhost = false);
    void drawHUD(sf::RenderWindow& window, const GameSession& session);
    void drawPiecePreview(sf::RenderWindow& window, TetrominoType type,
                          const sf::String& label, float offsetX, float boxTop);
    void drawMainMenu(sf::RenderWindow& window);
    void drawModeSelect(sf::RenderWindow& window, GameModeType selectedMode);
    void drawPauseOverlay(sf::RenderWindow& window);
    void drawGameOverOverlay(sf::RenderWindow& window, const GameSession& session);
    void renderLobby(sf::RenderWindow& window, const LobbyDisplayState& lobby);
    void renderVersus(sf::RenderWindow& window, const GameSession& session,
                      const VersusSnapshot& opponent, bool gameOver,
                      bool localVictory, bool disconnected);

    // 繪製單一格方塊（含邊框與內縮效果）
    void drawCell(sf::RenderWindow& window, float pixelX, float pixelY, sf::Color color, bool isGhost = false);

    // 依照方塊類型回傳對應顏色
    static sf::Color getColorByType(TetrominoType type);

    // 版面排版常數（棋盤左上角在視窗中的像素起點）
    static constexpr float BOARD_OFFSET_X = 240.0f;
    static constexpr float BOARD_OFFSET_Y = 40.0f;

    sf::Font m_font;
    bool m_fontLoaded = false; // 若字型載入失敗仍可正常畫出方塊，不會崩潰
};

} // namespace Tetris