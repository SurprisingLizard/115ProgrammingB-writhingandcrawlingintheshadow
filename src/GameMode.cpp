#include "GameMode.h"
#include <algorithm>

namespace Tetris {

/**
 * [組員 A 任務 21] 模式工廠函式
 * 實作要求：依 type 回傳對應的 std::make_unique<...Mode>() 實例
 * 未知列舉值回退至 Marathon，避免回傳空指標。
 */
std::unique_ptr<GameMode> GameMode::create(GameModeType type) {
    switch (type) {
        case GameModeType::Marathon:
            return std::make_unique<MarathonMode>();
        case GameModeType::Sprint:
            return std::make_unique<SprintMode>();
        case GameModeType::Ultra:
            return std::make_unique<UltraMode>();
        case GameModeType::ItemSurvival:
            return std::make_unique<ItemSurvivalMode>();
        case GameModeType::VersusBattle:
            return std::make_unique<VersusBattleMode>();
    }

    return std::make_unique<MarathonMode>();
}

/**
 * [組員 A 任務 22] MarathonMode（經典無盡）
 * 實作要求：
 * - getFallInterval: 隨 level 提升加快下落速度，最快不低於 0.08f ~ 0.10f
 * - onLinesCleared: 沿用 1/2/3/4 行計分 (100/300/500/800 * level)，每 10 行升 1 級
 */
float MarathonMode::getFallInterval(int level) const {
    return std::max(0.1f, 0.8f - static_cast<float>(std::max(1, level) - 1) * 0.07f);
}

void MarathonMode::onLinesCleared(int lines, MatchStats& stats) const {
    if (lines <= 0) {
        return;
    }

    static constexpr int lineScores[] = {0, 100, 300, 500, 800};
    const int scoreLines = std::min(lines, 4);
    stats.score += lineScores[scoreLines] * std::max(1, stats.level);
    stats.linesCleared += lines;
    stats.level = 1 + stats.linesCleared / 10;
}

/**
 * [組員 A 任務 23] SprintMode（40 行競速）
 * 實作要求：
 * - getFallInterval: 固定舒適下落速度（建議 0.65f）
 * - onLinesCleared: 累計行數與分數（不需隨行數加速）
 * - isVictory: stats.linesCleared >= m_targetLines 時回傳 true
 */
float SprintMode::getFallInterval(int level) const {
    (void)level;
    return 0.65f;
}

void SprintMode::onLinesCleared(int lines, MatchStats& stats) const {
    if (lines <= 0) {
        return;
    }

    static constexpr int lineScores[] = {0, 100, 300, 500, 800};
    const int scoreLines = std::min(lines, 4);
    stats.score += lineScores[scoreLines] * std::max(1, stats.level);
    stats.linesCleared += lines;
    stats.level = 1 + stats.linesCleared / 10;
}

bool SprintMode::isVictory(const MatchStats& stats) const {
    return stats.linesCleared >= m_targetLines;
}

/**
 * [組員 A 任務 24] UltraMode（限時 2 分鐘高分）
 * 實作要求：
 * - getFallInterval: 可固定或隨消行微幅加速
 * - onLinesCleared: 更新分數與消行數
 * - isTimeUp: stats.elapsedTime >= m_timeLimit 時回傳 true
 */
float UltraMode::getFallInterval(int level) const {
    return std::max(0.1f, 0.7f - static_cast<float>(std::max(1, level) - 1) * 0.04f);
}

void UltraMode::onLinesCleared(int lines, MatchStats& stats) const {
    if (lines <= 0) {
        return;
    }

    static constexpr int lineScores[] = {0, 100, 300, 500, 800};
    const int scoreLines = std::min(lines, 4);
    stats.score += lineScores[scoreLines] * std::max(1, stats.level);
    stats.linesCleared += lines;
    stats.level = 1 + stats.linesCleared / 10;
}

bool UltraMode::isTimeUp(const MatchStats& stats) const {
    return stats.elapsedTime >= m_timeLimit;
}

/**
 * [組員 A 任務 25] ItemSurvivalMode（單人道具生存）
 * 實作要求：
 * - getFallInterval: 隨等級緩慢加速，下限建議 0.12f
 * - onLinesCleared: 更新分數、消行數與等級
 */
float ItemSurvivalMode::getFallInterval(int level) const {
    return std::max(0.12f, 0.75f - static_cast<float>(std::max(1, level) - 1) * 0.04f);
}

void ItemSurvivalMode::onLinesCleared(int lines, MatchStats& stats) const {
    if (lines <= 0) {
        return;
    }

    static constexpr int lineScores[] = {0, 100, 300, 500, 800};
    const int scoreLines = std::min(lines, 4);
    stats.score += lineScores[scoreLines] * std::max(1, stats.level);
    stats.linesCleared += lines;
    stats.level = 1 + stats.linesCleared / 10;
}

float VersusBattleMode::getFallInterval(int level) const {
    return std::max(0.12f, 0.75f - static_cast<float>(std::max(1, level) - 1) * 0.04f);
}

void VersusBattleMode::onLinesCleared(int lines, MatchStats& stats) const {
    if (lines <= 0) {
        return;
    }

    static constexpr int lineScores[] = {0, 100, 300, 500, 800};
    const int scoreLines = std::min(lines, 4);
    stats.score += lineScores[scoreLines] * std::max(1, stats.level);
    stats.linesCleared += lines;
    stats.level = 1 + stats.linesCleared / 10;
}

} // namespace Tetris