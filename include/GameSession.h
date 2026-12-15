#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Types.h"
#include "Board.h"
#include "GameMode.h"
#include "ItemManager.h"
#include "Tetromino.h"

namespace Tetris {

class GameSession {
public:
    GameSession();

    // 重置一局新遊戲（清空棋盤、分數歸零、抽出第一個與下一個方塊）
    void reset();
    void reset(GameModeType mode);
    void resetVersus();

    // 處理玩家操作指令（左右移、旋轉、緩降、硬降）
    void handleInput(InputAction action);

    // 每個影格更新遊戲狀態（重力自動下落計時）
    // @param deltaTime 距離上一幀經過的秒數
    void update(float deltaTime);

    // [Phase 3 預留] 接收來自對手或道具的垃圾行
    void receiveGarbage(int lines);

    // --- Read-only state for rendering and menu/HUD integration ---
    const Board& getBoard() const { return m_board; }
    const Tetromino& getCurrentPiece() const { return m_currentPiece; }
    TetrominoType getNextType() const { return m_nextType; }
    TetrominoType getHoldType() const { return m_holdType; }
    GameModeType getModeType() const;
    std::string getModeName() const;
    float getElapsedTime() const { return m_stats.elapsedTime; }
    float getTimeRemaining() const;
    int getTargetLines() const;
    const MatchStats& getStats() const { return m_stats; }
    const ItemManager& getItemManager() const { return m_itemManager; }
    bool isVictory() const { return m_victory; }
    bool isItemEnabled() const;
    float getFogRemaining() const { return m_fogTimer; }
    void receiveFog(float seconds);
    int takePendingGarbageAttack();
    bool takePendingFogAttack();

    // [Phase 3 新增] 雙人對戰迷霧、攻擊事件取出與對手畫面快照匯出
    void applyFog(float durationSeconds);
    BattleOutgoingEvents consumeOutgoingEvents();
    OpponentSnapshot exportSnapshot() const;

    // 計算目前方塊若立刻硬降會停在哪裡（供 Renderer 畫半透明落地陰影）
    Tetromino getGhostPiece() const;

    int getScore() const { return m_stats.score; }
    int getLevel() const { return m_stats.level; }
    int getLinesCleared() const { return m_stats.linesCleared; }
    bool isGameOver() const { return m_finished; }

private:
    // 內部輔助函式
    void spawnNextPiece();               // 生成下一個方塊並更新 m_nextType；若生成即碰撞則判定 Game Over
    void lockAndSpawn();                 // 鎖定目前方塊 -> 消行 -> 計分升級 -> 生成新方塊
    void holdCurrentPiece();
    void useNextItem();
    void finish(bool victory);
    bool tryMove(int dx, int dy);        // 嘗試移動，若合法則套用並回傳 true
    bool tryRotate(bool clockwise);      // 嘗試旋轉（含簡易左右位移「牆踢」測試）
    TetrominoType drawFromBag();         // 7-Bag 洗牌隨機抽方塊（確保每 7 顆不重複）
    float getFallInterval() const;       // 依據目前 m_level 回傳下落一格所需秒數

    Board m_board;
    Tetromino m_currentPiece;
    TetrominoType m_nextType = TetrominoType::None;
    TetrominoType m_holdType = TetrominoType::None;
    bool m_holdUsedThisTurn = false;

    std::vector<TetrominoType> m_bag;    // 7-Bag 抽籤袋
    float m_fallTimer = 0.0f;            // 重力累加計時器（秒）
    float m_garbageTimer = 0.0f;
    MatchStats m_stats;
    std::unique_ptr<GameMode> m_mode;
    ItemManager m_itemManager;
    float m_fogTimer = 0.0f;
    BattleOutgoingEvents m_outgoingEvents{};
    bool m_finished = false;
    bool m_victory = false;
    bool m_versusMode = false;
};

} // namespace Tetris