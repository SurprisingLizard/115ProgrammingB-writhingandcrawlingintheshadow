#pragma once
#include <memory>
#include <string>
#include "Types.h"

namespace Tetris {

class GameMode {
public:
    virtual ~GameMode() = default;

    virtual GameModeType getType() const = 0;
    virtual std::string getName() const = 0;

    // 依等級回傳方塊自動下落間隔（秒）
    virtual float getFallInterval(int level) const = 0;

    // 依消行數更新分數、累積行數與等級
    virtual void onLinesCleared(int lines, MatchStats& stats) const = 0;

    // 勝利與時間結束條件判定
    virtual bool isVictory(const MatchStats& stats) const { return false; }
    virtual bool isTimeUp(const MatchStats& stats) const { return false; }

    // 供 Renderer 顯示目標行數或倒數上限（0 代表無上限）
    virtual int getTargetLines() const { return 0; }
    virtual float getTimeLimit() const { return 0.0f; }

    // 是否啟用道具與定時垃圾行壓力
    virtual bool isItemEnabled() const { return false; }
    virtual float getAutoGarbageInterval() const { return 0.0f; }

    // 工廠函式：依列舉建立對應模式物件
    static std::unique_ptr<GameMode> create(GameModeType type);
};

class MarathonMode : public GameMode {
public:
    GameModeType getType() const override { return GameModeType::Marathon; }
    std::string getName() const override { return "Marathon"; }
    float getFallInterval(int level) const override;
    void onLinesCleared(int lines, MatchStats& stats) const override;
};

class SprintMode : public GameMode {
public:
    explicit SprintMode(int targetLines = 40) : m_targetLines(targetLines) {}
    GameModeType getType() const override { return GameModeType::Sprint; }
    std::string getName() const override { return "40-Line Sprint"; }
    float getFallInterval(int level) const override;
    void onLinesCleared(int lines, MatchStats& stats) const override;
    bool isVictory(const MatchStats& stats) const override;
    int getTargetLines() const override { return m_targetLines; }
private:
    int m_targetLines;
};

class UltraMode : public GameMode {
public:
    explicit UltraMode(float timeLimitSec = 120.0f) : m_timeLimit(timeLimitSec) {}
    GameModeType getType() const override { return GameModeType::Ultra; }
    std::string getName() const override { return "Ultra 2-Min"; }
    float getFallInterval(int level) const override;
    void onLinesCleared(int lines, MatchStats& stats) const override;
    bool isTimeUp(const MatchStats& stats) const override;
    float getTimeLimit() const override { return m_timeLimit; }
private:
    float m_timeLimit;
};

class ItemSurvivalMode : public GameMode {
public:
    GameModeType getType() const override { return GameModeType::ItemSurvival; }
    std::string getName() const override { return "Item Survival"; }
    float getFallInterval(int level) const override;
    void onLinesCleared(int lines, MatchStats& stats) const override;
    bool isItemEnabled() const override { return true; }
    float getAutoGarbageInterval() const override { return 18.0f; }
};

// [Phase 3 新增] 雙人 TCP 對戰模式
class VersusBattleMode : public GameMode {
public:
    GameModeType getType() const override { return GameModeType::VersusBattle; }
    std::string getName() const override { return "Versus Battle"; }
    float getFallInterval(int level) const override;
    void onLinesCleared(int lines, MatchStats& stats) const override;
    bool isItemEnabled() const override { return true; }
    float getAutoGarbageInterval() const override { return 0.0f; }
};

} // namespace Tetris