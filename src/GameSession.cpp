#include "GameSession.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <random>

namespace Tetris {
namespace {

ItemType randomSurvivalItem() {
    static std::mt19937 rng(std::random_device{}());
    static constexpr ItemType items[] = {
        ItemType::ClearBottom2,
        ItemType::SlowGravity,
        ItemType::ScoreBoost
    };
    std::uniform_int_distribution<std::size_t> distribution(0, std::size(items) - 1);
    return items[distribution(rng)];
}

} // namespace

GameSession::GameSession() {
    reset();
}

void GameSession::reset() {
    reset(m_mode ? m_mode->getType() : GameModeType::Marathon);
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
    if (m_finished || !std::isfinite(deltaTime) || deltaTime <= 0.0f) {
        return;
    }

    const float dt = std::min(deltaTime, 0.25f);
    m_stats.elapsedTime += dt;
    m_itemManager.update(dt);

    if (m_mode->isTimeUp(m_stats)) {
        finish(true);
        return;
    }

    const float garbageInterval = m_mode->getAutoGarbageInterval();
    if (garbageInterval > 0.0f) {
        m_garbageTimer += dt;
        while (m_garbageTimer >= garbageInterval) {
            m_garbageTimer -= garbageInterval;
            m_board.addGarbageLines(1);
            if (m_board.isTopOut() || !m_board.isValidPosition(m_currentPiece)) {
                finish(false);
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

    m_board.addGarbageLines(lines);
    if (m_board.isTopOut() || !m_board.isValidPosition(m_currentPiece)) {
        finish(false);
    }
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
    return m_mode ? m_mode->getType() : GameModeType::Marathon;
}

std::string GameSession::getModeName() const {
    return m_mode ? m_mode->getName() : "Marathon";
}

float GameSession::getTimeRemaining() const {
    if (!m_mode || m_mode->getTimeLimit() <= 0.0f) {
        return 0.0f;
    }
    return std::max(0.0f, m_mode->getTimeLimit() - m_stats.elapsedTime);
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
    const TetrominoType currentType = m_currentPiece.getType();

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

    const ItemEffectPayload effect = m_itemManager.useNextItem();
    if (!effect.triggered) {
        return;
    }

    if (effect.clearSelfBottomLines > 0) {
        m_board.clearBottomLines(effect.clearSelfBottomLines);
        if (!m_board.isValidPosition(m_currentPiece)) {
            finish(false);
        }
    }
}

void GameSession::lockAndSpawn() {
    m_board.lockPiece(m_currentPiece);
    const int cleared = m_board.clearFullLines();

    if (cleared > 0) {
        const int scoreBeforeClear = m_stats.score;
        m_mode->onLinesCleared(cleared, m_stats);
        const int scoreEarned = m_stats.score - scoreBeforeClear;
        m_stats.score = scoreBeforeClear +
            scoreEarned * m_itemManager.getScoreMultiplier();

        if (isItemEnabled()) {
            m_itemManager.addItem(randomSurvivalItem());
        }
    }

    m_fallTimer = 0.0f;
    if (m_board.isTopOut()) {
        finish(false);
        return;
    }

    if (m_mode->isVictory(m_stats)) {
        finish(true);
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
        std::shuffle(m_bag.begin(), m_bag.end(), rng);
    }

    const TetrominoType type = m_bag.back();
    m_bag.pop_back();
    return type;
}

float GameSession::getFallInterval() const {
    return m_mode->getFallInterval(m_stats.level) *
           m_itemManager.getGravityMultiplier();
}

} // namespace Tetris
