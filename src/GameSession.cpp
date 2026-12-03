
#include "GameSession.h"
#include <algorithm>
#include <random>

namespace Tetris {

GameSession::GameSession() {
    reset();
}

// ==========================================
// [組員 A 任務 12] 重置整局遊戲
// ==========================================
void GameSession::reset() {
    m_board.clear();
    m_bag.clear();

    m_score = 0;
    m_level = 1;
    m_linesCleared = 0;
    m_fallTimer = 0.0f;
    m_gameOver = false;
    m_holdType = TetrominoType::None;

    m_nextType = drawFromBag();
    spawnNextPiece();
}

// ==========================================
// [組員 A 任務 13] 處理玩家輸入
// ==========================================
void GameSession::handleInput(InputAction action) {

    if (m_gameOver) return;

    switch (action) {

        case InputAction::MoveLeft:
            tryMove(-1, 0);
            break;

        case InputAction::MoveRight:
            tryMove(1, 0);
            break;

        case InputAction::SoftDrop:
            if (tryMove(0, 1)) {
                m_score += 1;
                m_fallTimer = 0.0f;
            }
            break;

        case InputAction::HardDrop:
            while (tryMove(0, 1)) {
                m_score += 2;
            }

            lockAndSpawn();
            break;

        case InputAction::RotateCW:
            tryRotate(true);
            break;

        case InputAction::RotateCCW:
            tryRotate(false);
            break;

        default:
            // Hold 與 UseItem 留待後續階段實作
            break;
    }
}

// ==========================================
// [組員 A 任務 14] 重力自動下落
// ==========================================
void GameSession::update(float deltaTime) {

    if (m_gameOver || !(deltaTime > 0.0f))
        return;

    m_fallTimer += deltaTime;

    const float interval = getFallInterval();

    while (m_fallTimer >= interval) {

        m_fallTimer -= interval;

        if (!tryMove(0, 1)) {
            lockAndSpawn();
            break;
        }
    }
}

// ==========================================
// [Phase 3 預留] 接收垃圾行
// ==========================================
void GameSession::receiveGarbage(int lines) {
    m_board.addGarbageLines(lines);
}

// ==========================================
// [組員 A 任務 15] 計算落地預測陰影
// ==========================================
Tetromino GameSession::getGhostPiece() const {

    Tetromino ghost = m_currentPiece;

    if (m_gameOver)
        return ghost;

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

// ==========================================
// [組員 A 任務 16] 嘗試移動
// ==========================================
bool GameSession::tryMove(int dx, int dy) {

    Tetromino candidate = m_currentPiece;

    candidate.move(dx, dy);

    if (!m_board.isValidPosition(candidate)) {
        return false;
    }

    m_currentPiece = candidate;

    return true;
}

// ==========================================
// [組員 A 任務 17] 旋轉與簡易牆踢
// ==========================================
bool GameSession::tryRotate(bool clockwise) {

    Tetromino candidate = m_currentPiece;

    if (clockwise) {
        candidate.rotateCW();
    }
    else {
        candidate.rotateCCW();
    }

    const int offsets[] = {0, -1, 1, -2, 2};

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

// ==========================================
// [組員 A 任務 18] 固定、消行、計分與升級
// ==========================================
void GameSession::lockAndSpawn() {

    // 1. 將目前方塊固定在棋盤上
    m_board.lockPiece(m_currentPiece);

    // 2. 消除所有滿行
    int cleared = m_board.clearFullLines();

    // 3. 計算消行分數
    switch (cleared) {

        case 1:
            m_score += 100 * m_level;
            break;

        case 2:
            m_score += 300 * m_level;
            break;

        case 3:
            m_score += 500 * m_level;
            break;

        case 4:
            m_score += 800 * m_level;
            break;

        default:
            break;
    }

    // 4. 更新累積消行數與等級
    m_linesCleared += cleared;

    m_level = 1 + m_linesCleared / 10;

    // 5. 重置重力計時器
    m_fallTimer = 0.0f;

    // 6. 檢查頂部是否溢出
    if (m_board.isTopOut()) {

        m_gameOver = true;

        return;
    }

    // 7. 生成下一顆方塊
    spawnNextPiece();
}

// ==========================================
// [組員 A 任務 19] 生成下一顆方塊
// ==========================================
void GameSession::spawnNextPiece() {

    m_currentPiece = Tetromino(m_nextType);

    m_nextType = drawFromBag();

    if (!m_board.isValidPosition(m_currentPiece)) {

        m_gameOver = true;
    }
}

// ==========================================
// [組員 A 任務 20] 7-Bag 隨機抽籤器
// ==========================================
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

    TetrominoType type = m_bag.back();

    m_bag.pop_back();

    return type;
}

// ==========================================
// 依據等級計算重力下落間隔
// ==========================================
float GameSession::getFallInterval() const {

    float interval = 0.8f - (m_level - 1) * 0.07f;

    return (interval < 0.1f) ? 0.1f : interval;
}

} // namespace Tetris