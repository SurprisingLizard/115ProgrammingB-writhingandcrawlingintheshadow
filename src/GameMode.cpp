
#include "GameMode.h"
#include <algorithm>

namespace Tetris {

/**
 * [組員 A 任務 21] 模式工廠函式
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

        // [Phase 3 新增]
        case GameModeType::VersusBattle:
            return std::make_unique<VersusBattleMode>();
    }

    return std::make_unique<MarathonMode>();
}

/**
 * [組員 A 任務 22] MarathonMode
 */
float MarathonMode::getFallInterval(int level) const {
    return std::max(
        0.1f,
        0.8f - static_cast<float>(
            std::max(1, level) - 1
        ) * 0.07f
    );
}

void MarathonMode::onLinesCleared(
    int lines, MatchStats& stats) const {

    if (lines <= 0) {
        return;
    }

    static constexpr int lineScores[] = {
        0, 100, 300, 500, 800
    };

    const int scoreLines = std::min(lines, 4);

    stats.score += lineScores[scoreLines]
                   * std::max(1, stats.level);

    stats.linesCleared += lines;

    stats.level = 1 + stats.linesCleared / 10;
}

/**
 * [組員 A 任務 23] SprintMode
 */
float SprintMode::getFallInterval(int level) const {
    (void)level;
    return 0.65f;
}

void SprintMode::onLinesCleared(
    int lines, MatchStats& stats) const {

    if (lines <= 0) {
        return;
    }

    static constexpr int lineScores[] = {
        0, 100, 300, 500, 800
    };

    const int scoreLines = std::min(lines, 4);

    stats.score += lineScores[scoreLines]
                   * std::max(1, stats.level);

    stats.linesCleared += lines;

    stats.level = 1 + stats.linesCleared / 10;
}

bool SprintMode::isVictory(const MatchStats& stats) const {
    return stats.linesCleared >= m_targetLines;
}

/**
 * [組員 A 任務 24] UltraMode
 */
float UltraMode::getFallInterval(int level) const {
    return std::max(
        0.1f,
        0.7f - static_cast<float>(
            std::max(1, level) - 1
        ) * 0.04f
    );
}

void UltraMode::onLinesCleared(
    int lines, MatchStats& stats) const {

    if (lines <= 0) {
        return;
    }

    static constexpr int lineScores[] = {
        0, 100, 300, 500, 800
    };

    const int scoreLines = std::min(lines, 4);

    stats.score += lineScores[scoreLines]
                   * std::max(1, stats.level);

    stats.linesCleared += lines;

    stats.level = 1 + stats.linesCleared / 10;
}

bool UltraMode::isTimeUp(const MatchStats& stats) const {
    return stats.elapsedTime >= m_timeLimit;
}

/**
 * [組員 A 任務 25] ItemSurvivalMode
 */
float ItemSurvivalMode::getFallInterval(int level) const {
    return std::max(
        0.12f,
        0.75f - static_cast<float>(
            std::max(1, level) - 1
        ) * 0.04f
    );
}

void ItemSurvivalMode::onLinesCleared(
    int lines, MatchStats& stats) const {

    if (lines <= 0) {
        return;
    }

    static constexpr int lineScores[] = {
        0, 100, 300, 500, 800
    };

    const int scoreLines = std::min(lines, 4);

    stats.score += lineScores[scoreLines]
                   * std::max(1, stats.level);

    stats.linesCleared += lines;

    stats.level = 1 + stats.linesCleared / 10;
}

/**
 * [Phase 3 新增] VersusBattleMode
 */
float VersusBattleMode::getFallInterval(int level) const {
    return std::max(
        0.12f,
        0.75f - static_cast<float>(
            std::max(1, level) - 1
        ) * 0.04f
    );
}

void VersusBattleMode::onLinesCleared(
    int lines, MatchStats& stats) const {

    if (lines <= 0) {
        return;
    }

    static constexpr int lineScores[] = {
        0, 100, 300, 500, 800
    };

    const int scoreLines = std::min(lines, 4);

    stats.score += lineScores[scoreLines]
                   * std::max(1, stats.level);

    stats.linesCleared += lines;

    stats.level = 1 + stats.linesCleared / 10;
}

} // namespace Tetris
