
#include "GameSession.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <random>

namespace Tetris {
namespace {

// 單人模式與雙人對戰模式的隨機道具池
ItemType randomSurvivalItem(bool versus = false) {
    static std::mt19937 rng(std::random_device{}());

    static constexpr ItemType items[] = {
        ItemType::ClearBottom2,
        ItemType::SlowGravity,
        ItemType::ScoreBoost,
        ItemType::SendGarbage,
        ItemType::FogMask
    };

    const std::size_t itemCount =
        versus ? std::size(items) : 3;

    std::uniform_int_distribution<std::size_t>
        distribution(0, itemCount - 1);

    return items[distribution(rng)];
}

bool hasOccupiedInTopRows(const Board& board, int rowCount) {
    const int limit = std::min(rowCount, TOTAL_HEIGHT);

    for (int y = 0; y < limit; ++y) {
        for (int x = 0; x < BOARD_WIDTH; ++x) {
            if (board.getCell(x, y).isOccupied()) {
                return true;
            }
        }
    }

    return false;
}

// [Phase 3 新增] 消行數對應垃圾行攻擊數量
int calculateGarbageAttack(int lines) {
    switch (lines) {
        case 0:
        case 1:
            return 0;

        case 2:
            return 1;

        case 3:
            return 2;

        default:
            return 4;
    }
}

} // namespace

GameSession::GameSession() {
    reset();
}

void GameSession::reset() {
    reset(m_mode ? m_mode->getType()
                 : GameModeType::Marathon);
}

void GameSession::reset(GameModeType mode) {
    m_mode = GameMode::create(mode);
    m_board.clear();
    m_bag.clear();
    m_stats = {};
    m_fallTimer = 0.0f;
    m_garbageTimer = 0.0f;
    m_holdType = TetrominoType::None;
    m_holdUsedThisTurn = false;
    m_finished = false;
    m_victory = false;
    m_itemManager.reset();

    // [Phase 3 新增] 重置對戰狀態
    m_fogTimer = 0.0f;
    m_outgoingEvents = {};

    m_nextType = drawFromBag();
    spawnNextPiece();
}

void GameSession::handleInput(InputAction action) {
    if (m_finished) {
        return;
    }

    switch (action) {
        case InputAction::MoveLeft:
            tryMove(-1, 0);
            break;

        case InputAction::MoveRight:
            tryMove(1, 0);
            break;

        case InputAction::SoftDrop:
            if (tryMove(0, 1)) {
                ++m_stats.score;
                m_fallTimer = 0.0f;
            }
            break;

        case InputAction::HardDrop:
            while (tryMove(0, 1)) {
                m_stats.score += 2;
            }
            lockAndSpawn();
            break;

        case InputAction::RotateCW:
            tryRotate(true);
            break;

        case InputAction::RotateCCW:
            tryRotate(false);
            break;

        case InputAction::Hold:
            holdCurrentPiece();
            break;

        case InputAction::UseItem:
            useNextItem();
            break;

        case InputAction::None:
            break;
    }
}

void GameSession::update(float deltaTime) {
    if (m_finished ||
        !std::isfinite(deltaTime) ||
        deltaTime <= 0.0f) {
        return;
    }

    const float dt = std::min(deltaTime, 0.25f);

    m_stats.elapsedTime += dt;
    m_itemManager.update(dt);

    // [Phase 3 新增] 更新迷霧剩餘時間
    m_fogTimer = std::max(0.0f, m_fogTimer - dt);

    if (m_mode->isTimeUp(m_stats)) {
        finish(true);
        return;
    }

    const float garbageInterval =
        m_mode->getAutoGarbageInterval();

    if (garbageInterval > 0.0f) {
        m_garbageTimer += dt;

        while (m_garbageTimer >= garbageInterval) {
            m_garbageTimer -= garbageInterval;

            receiveGarbage(1);

            if (m_finished) {
                return;
            }
        }
    }

    m_fallTimer += dt;

    const float interval = getFallInterval();

    while (m_fallTimer >= interval && !m_finished) {
        m_fallTimer -= interval;

        if (!tryMove(0, 1)) {
            lockAndSpawn();
        }
    }
}

void GameSession::receiveGarbage(int lines) {
    if (m_finished || lines <= 0) {
        return;
    }

    const int linesToAdd =
        std::min(lines, TOTAL_HEIGHT);

    const bool pushedOutTop =
        hasOccupiedInTopRows(m_board, linesToAdd);

    m_board.addGarbageLines(linesToAdd);

    if (!m_board.isValidPosition(m_currentPiece)) {
        bool lifted = false;

        for (int step = 1; step <= linesToAdd; ++step) {
            Tetromino candidate = m_currentPiece;

            candidate.move(0, -step);

            if (m_board.isValidPosition(candidate)) {
                m_currentPiece = candidate;
                lifted = true;
                break;
            }
        }

        if (!lifted) {
            finish(false);
            return;
        }
    }

    if (pushedOutTop || m_board.isTopOut()) {
        finish(false);
    }
}

// ==========================================
// [Phase 3 新增] 接收對手的迷霧攻擊
// ==========================================
void GameSession::applyFog(float durationSeconds) {
    if (m_finished ||
        getModeType() != GameModeType::VersusBattle ||
        !std::isfinite(durationSeconds) ||
        durationSeconds <= 0.0f) {
        return;
    }

    m_fogTimer = std::max(
        m_fogTimer,
        durationSeconds
    );
}

// ==========================================
// [Phase 3 新增] 取出待發送攻擊事件
// ==========================================
BattleOutgoingEvents GameSession::consumeOutgoingEvents() {
    BattleOutgoingEvents events = m_outgoingEvents;

    // 避免相同攻擊事件被重複傳送
    m_outgoingEvents = {};

    return events;
}

// ==========================================
// [Phase 3 新增] 匯出棋盤與遊戲狀態快照
// ==========================================
OpponentSnapshot GameSession::exportSnapshot() const {
    OpponentSnapshot snapshot{};

    // 只匯出 20 x 10 的可見棋盤
    for (int y = BUFFER_HEIGHT; y < TOTAL_HEIGHT; ++y) {
        for (int x = 0; x < BOARD_WIDTH; ++x) {

            const int index =
                (y - BUFFER_HEIGHT) * BOARD_WIDTH + x;

            snapshot.cells[index] =
                static_cast<std::uint8_t>(
                    m_board.getCell(x, y).type
                );
        }
    }

    // 將目前正在移動的方塊加入快照
    if (!m_finished) {
        const auto blocks =
            m_currentPiece.getWorldBlocks();

        for (const auto& p : blocks) {

            if (p.x >= 0 &&
                p.x < BOARD_WIDTH &&
                p.y >= BUFFER_HEIGHT &&
                p.y < TOTAL_HEIGHT) {

                const int index =
                    (p.y - BUFFER_HEIGHT)
                    * BOARD_WIDTH + p.x;

                snapshot.cells[index] =
                    static_cast<std::uint8_t>(
                        m_currentPiece.getType()
                    );
            }
        }
    }

    snapshot.score = m_stats.score;
    snapshot.linesCleared = m_stats.linesCleared;
    snapshot.connected = true;
    snapshot.gameOver = m_finished;

    return snapshot;
}

Tetromino GameSession::getGhostPiece() const {
    Tetromino ghost = m_currentPiece;

    if (m_finished) {
        return ghost;
    }

    while (true) {
        Tetromino test = ghost;

        test.move(0, 1);

        if (!m_board.isValidPosition(test)) {
            break;
        }

        ghost = test;
    }

    return ghost;
}

GameModeType GameSession::getModeType() const {
    return m_mode ? m_mode->getType()
                  : GameModeType::Marathon;
}

std::string GameSession::getModeName() const {
    return m_mode ? m_mode->getName()
                  : "Marathon";
}

float GameSession::getTimeRemaining() const {
    if (!m_mode || m_mode->getTimeLimit() <= 0.0f) {
        return 0.0f;
    }

    return std::max(
        0.0f,
        m_mode->getTimeLimit() - m_stats.elapsedTime
    );
}

int GameSession::getTargetLines() const {
    return m_mode ? m_mode->getTargetLines() : 0;
}

bool GameSession::isItemEnabled() const {
    return m_mode && m_mode->isItemEnabled();
}

bool GameSession::tryMove(int dx, int dy) {
    Tetromino candidate = m_currentPiece;

    candidate.move(dx, dy);

    if (!m_board.isValidPosition(candidate)) {
        return false;
    }

    m_currentPiece = candidate;

    return true;
}

bool GameSession::tryRotate(bool clockwise) {
    Tetromino candidate = m_currentPiece;

    if (clockwise) {
        candidate.rotateCW();
    } else {
        candidate.rotateCCW();
    }

    constexpr int offsets[] = {0, -1, 1, -2, 2};

    for (int dx : offsets) {
        Tetromino test = candidate;

        test.move(dx, 0);

        if (m_board.isValidPosition(test)) {
            m_currentPiece = test;
            return true;
        }
    }

    return false;
}

void GameSession::holdCurrentPiece() {
    if (m_holdUsedThisTurn) {
        return;
    }

    m_holdUsedThisTurn = true;
    m_fallTimer = 0.0f;

    const TetrominoType currentType =
        m_currentPiece.getType();

    if (m_holdType == TetrominoType::None) {
        m_holdType = currentType;
        spawnNextPiece();
        return;
    }

    m_currentPiece = Tetromino(m_holdType);
    m_holdType = currentType;

    if (!m_board.isValidPosition(m_currentPiece)) {
        finish(false);
    }
}

void GameSession::useNextItem() {
    if (!isItemEnabled()) {
        return;
    }

    const ItemEffectPayload effect =
        m_itemManager.useNextItem();

    if (!effect.triggered) {
        return;
    }

    // [Phase 3 新增] 將對戰道具轉換成攻擊事件
    if (getModeType() == GameModeType::VersusBattle) {

        if (effect.sendGarbageLines > 0) {
            m_outgoingEvents.garbageToSend +=
                effect.sendGarbageLines;
        }

        if (effect.sendFogSeconds > 0.0f) {
            m_outgoingEvents.fogSecondsToSend =
                std::max(
                    m_outgoingEvents.fogSecondsToSend,
                    effect.sendFogSeconds
                );
        }
    }

    // 原本的消除底部行數道具
    if (effect.clearSelfBottomLines > 0) {

        const int clearedRows =
            std::min(
                effect.clearSelfBottomLines,
                TOTAL_HEIGHT
            );

        m_board.clearBottomLines(clearedRows);

        if (!m_board.isValidPosition(m_currentPiece)) {
            bool resolved = false;

            for (int dy = 1; dy <= clearedRows; ++dy) {
                Tetromino candidate = m_currentPiece;

                candidate.move(0, dy);

                if (m_board.isValidPosition(candidate)) {
                    m_currentPiece = candidate;
                    resolved = true;
                    break;
                }
            }

            if (!resolved) {
                for (int dy = 1; dy < TOTAL_HEIGHT; ++dy) {
                    Tetromino candidate = m_currentPiece;

                    candidate.move(0, -dy);

                    if (m_board.isValidPosition(candidate)) {
                        m_currentPiece = candidate;
                        resolved = true;
                        break;
                    }
                }
            }

            if (!resolved) {
                finish(false);
            }
        }
    }
}

void GameSession::lockAndSpawn() {
    m_board.lockPiece(m_currentPiece);

    const int cleared = m_board.clearFullLines();

    if (cleared > 0) {

        const int scoreBeforeClear = m_stats.score;

        m_mode->onLinesCleared(cleared, m_stats);

        const int scoreEarned =
            m_stats.score - scoreBeforeClear;

        m_stats.score =
            scoreBeforeClear +
            scoreEarned *
            m_itemManager.getScoreMultiplier();

        const bool versus =
            getModeType() == GameModeType::VersusBattle;

        // [Phase 3 新增] 消行產生垃圾行攻擊
        if (versus) {
            m_outgoingEvents.garbageToSend +=
                calculateGarbageAttack(cleared);
        }

        // 單人模式使用三種道具
        // 雙人對戰使用五種道具
        if (isItemEnabled()) {
            m_itemManager.addItem(
                randomSurvivalItem(versus)
            );
        }
    }

    m_fallTimer = 0.0f;

    if (m_mode->isVictory(m_stats)) {
        finish(true);
        return;
    }

    if (m_board.isTopOut()) {
        finish(false);
        return;
    }

    m_holdUsedThisTurn = false;

    spawnNextPiece();
}

void GameSession::spawnNextPiece() {
    m_currentPiece = Tetromino(m_nextType);

    m_nextType = drawFromBag();

    if (!m_board.isValidPosition(m_currentPiece)) {
        finish(false);
    }
}

void GameSession::finish(bool victory) {
    m_finished = true;
    m_victory = victory;
}

TetrominoType GameSession::drawFromBag() {
    static std::mt19937 rng(std::random_device{}());

    if (m_bag.empty()) {
        m_bag = {
            TetrominoType::I,
            TetrominoType::O,
            TetrominoType::T,
            TetrominoType::S,
            TetrominoType::Z,
            TetrominoType::J,
            TetrominoType::L
        };

        std::shuffle(
            m_bag.begin(),
            m_bag.end(),
            rng
        );
    }

    const TetrominoType type = m_bag.back();

    m_bag.pop_back();

    return type;
}

float GameSession::getFallInterval() const {
    const float baseInterval =
        m_mode->getFallInterval(m_stats.level);

    const float gravityMultiplier =
        m_itemManager.getGravityMultiplier();

    return baseInterval /
        (gravityMultiplier > 0.0f
            ? gravityMultiplier
            : 1.0f);
}

} // namespace Tetris
