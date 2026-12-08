#include "Tetromino.h"

namespace Tetris {

Tetromino::Tetromino() : m_type(TetrominoType::None) {}

// ==========================================
// 任務 1：初始化方塊
// ==========================================
Tetromino::Tetromino(TetrominoType type)
    : m_type(type), m_position{3, 2}, m_rotation(0) {
    
    m_localBlocks = getShapeOffsets(type, 0);
}

// ==========================================
// 任務 2：移動方塊
// ==========================================
void Tetromino::move(int dx, int dy) {
    m_position.x += dx;
    m_position.y += dy;
}

// ==========================================
// 任務 3：順時針旋轉
// ==========================================
void Tetromino::rotateCW() {
    if (m_type == TetrominoType::O)
        return;

    m_rotation = (m_rotation + 1) % 4;
    m_localBlocks = getShapeOffsets(m_type, m_rotation);
}

// ==========================================
// 任務 4：逆時針旋轉
// ==========================================
void Tetromino::rotateCCW() {
    if (m_type == TetrominoType::O)
        return;

    m_rotation = (m_rotation + 3) % 4;
    m_localBlocks = getShapeOffsets(m_type, m_rotation);
}

// ==========================================
// 任務 5：取得棋盤上的絕對座標
// ==========================================
std::array<Point, 4> Tetromino::getWorldBlocks() const {
    std::array<Point, 4> world{};

    for (int i = 0; i < 4; ++i) {
        world[i] = {
            m_position.x + m_localBlocks[i].x,
            m_position.y + m_localBlocks[i].y
        };
    }

    return world;
}

// ==========================================
// 任務 6：定義七種方塊與四個旋轉方向
// ==========================================
std::array<Point, 4> Tetromino::getShapeOffsets(
    TetrominoType type, int rotation) {

    std::array<Point, 4> blocks{};

    // 定義 rotation = 0 時的初始形狀
    switch (type) {
        case TetrominoType::I:
            blocks = {{{0,1}, {1,1}, {2,1}, {3,1}}};
            break;

        case TetrominoType::O:
            return {{{1,0}, {2,0}, {1,1}, {2,1}}};

        case TetrominoType::T:
            blocks = {{{1,0}, {0,1}, {1,1}, {2,1}}};
            break;

        case TetrominoType::S:
            blocks = {{{1,0}, {2,0}, {0,1}, {1,1}}};
            break;

        case TetrominoType::Z:
            blocks = {{{0,0}, {1,0}, {1,1}, {2,1}}};
            break;

        case TetrominoType::J:
            blocks = {{{0,0}, {0,1}, {1,1}, {2,1}}};
            break;

        case TetrominoType::L:
            blocks = {{{2,0}, {0,1}, {1,1}, {2,1}}};
            break;

        default:
            return blocks;
    }

    // 將旋轉狀態限制在 0~3
    rotation = ((rotation % 4) + 4) % 4;

    // I 型使用 4x4，其餘使用 3x3
    const int k = (type == TetrominoType::I) ? 3 : 2;

    // 依照旋轉狀態執行順時針旋轉
    for (int r = 0; r < rotation; ++r) {
        for (auto& p : blocks) {

            int x = p.x;
            int y = p.y;

            p.x = k - y;
            p.y = x;
        }
    }

    return blocks;
}

} // namespace Tetris
