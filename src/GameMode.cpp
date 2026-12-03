#include "GameMode.h"

namespace Tetris {

/**
 * [組員 A 任務 21] 模式工廠函式
 * 實作要求：依 type 回傳對應的 std::make_unique<...Mode>() 實例
 * 備註：目前預設回傳 MarathonMode，避免尚未實作前產生空指標
 */
std::unique_ptr<GameMode> GameMode::create(GameModeType type) {
    (void)type;
    // TODO: 使用 switch (type) 回傳對應模式物件
    return std::make_unique<MarathonMode>();
}

/**
 * [組員 A 任務 22] MarathonMode（經典無盡）
 * 實作要求：
 * - getFallInterval: 隨 level 提升加快下落速度，最快不低於 0.08f ~ 0.10f
 * - onLinesCleared: 沿用 1/2/3/4 行計分 (100/300/500/800 * level)，每 10 行升 1 級
 */
float MarathonMode::getFallInterval(int level) const {
    (void)level;
    // TODO: 實作無盡模式速度曲線
    return 0.8f;
}

void MarathonMode::onLinesCleared(int lines, MatchStats& stats) const {
    (void)lines;
    (void)stats;
    // TODO: 更新 stats.linesCleared, stats.score, stats.level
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
    // TODO: 回傳競速模式固定間隔
    return 0.65f;
}

void SprintMode::onLinesCleared(int lines, MatchStats& stats) const {
    (void)lines;
    (void)stats;
    // TODO: 更新消行數與基礎分數
}

bool SprintMode::isVictory(const MatchStats& stats) const {
    (void)stats;
    // TODO: 檢查是否達成目標行數
    return false;
}

/**
 * [組員 A 任務 24] UltraMode（限時 2 分鐘高分）
 * 實作要求：
 * - getFallInterval: 可固定或隨消行微幅加速
 * - onLinesCleared: 更新分數與消行數
 * - isTimeUp: stats.elapsedTime >= m_timeLimit 時回傳 true
 */
float UltraMode::getFallInterval(int level) const {
    (void)level;
    // TODO: 實作限時模式速度
    return 0.7f;
}

void UltraMode::onLinesCleared(int lines, MatchStats& stats) const {
    (void)lines;
    (void)stats;
    // TODO: 更新限時模式分數與行數
}

bool UltraMode::isTimeUp(const MatchStats& stats) const {
    (void)stats;
    // TODO: 檢查是否達到時間上限
    return false;
}

/**
 * [組員 A 任務 25] ItemSurvivalMode（單人道具生存）
 * 實作要求：
 * - getFallInterval: 隨等級緩慢加速，下限建議 0.12f
 * - onLinesCleared: 更新分數、消行數與等級
 */
float ItemSurvivalMode::getFallInterval(int level) const {
    (void)level;
    // TODO: 實作道具生存模式速度
    return 0.75f;
}

void ItemSurvivalMode::onLinesCleared(int lines, MatchStats& stats) const {
    (void)lines;
    (void)stats;
    // TODO: 更新分數與等級
}

} // namespace Tetris