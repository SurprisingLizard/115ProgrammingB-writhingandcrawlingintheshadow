
#include "Board.h"
#include <algorithm>
#include <random>

namespace Tetris {

Board::Board() {
    clear();
}

// ==========================================
// [組員 A 任務 7] 清空棋盤
// ==========================================
void Board::clear() {
    for (int y = 0; y < TOTAL_HEIGHT; ++y) {
        for (int x = 0; x < BOARD_WIDTH; ++x) {
            m_grid[y][x] = Cell{};
        }
    }
}

// ==========================================
// [組員 A 任務 8] 碰撞與邊界偵測
// ==========================================
bool Board::isValidPosition(const Tetromino& piece) const {

    auto blocks = piece.getWorldBlocks();

    for (const auto& p : blocks) {

        int x = p.x;
        int y = p.y;

        // 檢查左右邊界
        if (x < 0 || x >= BOARD_WIDTH) {
            return false;
        }

        // 檢查上下邊界
        if (y < 0 || y >= TOTAL_HEIGHT) {
            return false;
        }

        // 檢查是否與已固定方塊重疊
        if (m_grid[y][x].isOccupied()) {
            return false;
        }
    }

    return true;
}

// ==========================================
// [組員 A 任務 9] 固定方塊到棋盤
// ==========================================
void Board::lockPiece(const Tetromino& piece) {

    auto blocks = piece.getWorldBlocks();

    for (const auto& p : blocks) {

        int x = p.x;
        int y = p.y;

        // 確保座標位於棋盤範圍內
        if (x >= 0 && x < BOARD_WIDTH &&
            y >= 0 && y < TOTAL_HEIGHT) {

            m_grid[y][x].type = piece.getType();
        }
    }
}

// ==========================================
// [組員 A 任務 10] 消除滿行並讓上方下移
// ==========================================
int Board::clearFullLines() {

    int clearedLines = 0;

    // 從棋盤最底部往上檢查
    for (int y = TOTAL_HEIGHT - 1; y >= 0; --y) {

        bool full = true;

        // 檢查這一列是否已填滿
        for (int x = 0; x < BOARD_WIDTH; ++x) {

            if (!m_grid[y][x].isOccupied()) {
                full = false;
                break;
            }
        }

        if (full) {

            ++clearedLines;

            // 將上方所有列往下移動一格
            for (int row = y; row > 0; --row) {
                m_grid[row] = m_grid[row - 1];
            }

            // 清空最上面一列
            m_grid[0] = {};

            // 重新檢查目前這一列
            ++y;
        }
    }

    return clearedLines;
}

// ==========================================
// [組員 A 任務 11] 檢查頂部溢出
// ==========================================
bool Board::isTopOut() const {

    for (int y = 0; y < BUFFER_HEIGHT; ++y) {
        for (int x = 0; x < BOARD_WIDTH; ++x) {

            if (m_grid[y][x].isOccupied()) {
                return true;
            }
        }
    }

    return false;
}

// ==========================================
// [Phase 3 預留任務] 插入垃圾行
// ==========================================
void Board::addGarbageLines(int count) {
    if (count <= 0) {
        return;
    }

    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> holeDistribution(0, BOARD_WIDTH - 1);
    const int linesToAdd = std::min(count, TOTAL_HEIGHT);

    for (int line = 0; line < linesToAdd; ++line) {
        for (int y = 0; y < TOTAL_HEIGHT - 1; ++y) {
            m_grid[y] = m_grid[y + 1];
        }

        const int hole = holeDistribution(rng);
        for (int x = 0; x < BOARD_WIDTH; ++x) {
            m_grid[TOTAL_HEIGHT - 1][x] = x == hole
                ? Cell{}
                : Cell{TetrominoType::Garbage, ItemType::None};
        }
    }
}

void Board::clearBottomLines(int count) {
    const int linesToClear = std::clamp(count, 0, TOTAL_HEIGHT);
    for (int line = 0; line < linesToClear; ++line) {
        for (int y = TOTAL_HEIGHT - 1; y > 0; --y) {
            m_grid[y] = m_grid[y - 1];
        }
        m_grid[0] = {};
    }
}

// ==========================================
// 唯讀取得格子資料（含越界防呆）
// ==========================================
Cell Board::getCell(int x, int y) const {

    if (x < 0 || x >= BOARD_WIDTH ||
        y < 0 || y >= TOTAL_HEIGHT) {

        return Cell{};
    }

    return m_grid[y][x];
}

} // namespace Tetris
