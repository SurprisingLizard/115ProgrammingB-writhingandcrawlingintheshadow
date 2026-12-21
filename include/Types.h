#pragma once
#include <array>
#include <cstdint>

namespace Tetris {

// ==========================================
// 1. 遊戲棋盤與視窗常數
// ==========================================
constexpr int BOARD_WIDTH = 10;       // 棋盤寬度（格）
constexpr int VISIBLE_HEIGHT = 20;    // 玩家可見高度（格）
constexpr int BUFFER_HEIGHT = 4;      // 頂部隱藏緩衝區（用於方塊生成，不繪製於主框內）
constexpr int TOTAL_HEIGHT = VISIBLE_HEIGHT + BUFFER_HEIGHT; // 總陣列列數 = 24

constexpr int CELL_SIZE = 32;         // 每格方塊像素大小 (px)
constexpr int WINDOW_WIDTH = 800;     // 視窗寬度 (px)
constexpr int WINDOW_HEIGHT = 720;    // 視窗高度 (px)

// ==========================================
// 2. 方塊種類（使用 uint8_t 方便未來網路封包傳輸）
// ==========================================
enum class TetrominoType : std::uint8_t {
    None = 0,     // 空格
    I,            // 青色長條
    O,            // 黃色方塊
    T,            // 紫色 T 型
    S,            // 綠色 S 型
    Z,            // 紅色 Z 型
    J,            // 藍色 J 型
    L,            // 橘色 L 型
    Garbage       // 灰色垃圾方塊（預留：Phase 3 聯機對戰用）
};

// ==========================================
// 3. 道具種類（預留：Phase 3 道具系統用）
// ==========================================
enum class ItemType : std::uint8_t {
    None = 0,
    ClearBottomRows, // 消除最底層 2 行
    SlowDown,        // 暫時減緩下落速度
    GarbageAttack,   // 對對手送出垃圾行
    ClearBottom2 = ClearBottomRows,
    SlowGravity = SlowDown,
    ScoreBoost = 4,
    SendGarbage = GarbageAttack,
    FogMask = 5
};

// ==========================================
// 4. 玩家輸入動作（解耦鍵盤按鍵與遊戲邏輯）
// ==========================================
enum class InputAction {
    None,
    MoveLeft,     // 左移
    MoveRight,    // 右移
    SoftDrop,     // 緩降（加速下落）
    HardDrop,     // 硬降（瞬間落底並鎖定）
    RotateCW,     // 順時針旋轉
    RotateCCW,    // 逆時針旋轉
    Hold,         // 暫存方塊（Phase 2 實作）
    UseItem       // 使用道具（Phase 3 實作）
};

// ==========================================
// 5. 整體場景狀態機
// ==========================================
// 擴充 GameState：加入 ModeSelect
enum class GameState {
    MainMenu,
    ModeSelect, // [Phase 2 新增] 模式選擇畫面
    Playing,
    Paused,
    GameOver
};

// 擴充 InputAction：確保包含 Hold 與 UseItem（若已存在則維持原樣）
// MoveLeft, MoveRight, SoftDrop, HardDrop, RotateCW, RotateCCW, Hold, UseItem

// [Phase 2 新增] 遊玩模式類型
enum class GameModeType {
    Marathon = 0,     // 經典無盡
    Sprint = 1,       // 40 行競速
    Ultra = 2,        // 限時 2 分鐘高分
    ItemSurvival = 3, // 單人道具生存
    VersusBattle = 4  // [Phase 3 新增] 雙人 TCP 對戰
};

// [Phase 2 新增] 單局統計數據（供 GameMode 判定與 Renderer 顯示）
struct MatchStats {
    int score = 0;
    int linesCleared = 0;
    int level = 1;
    float elapsedTime = 0.0f;
};

// ==========================================
// 6. 基礎座標與棋盤格結構
// ==========================================
struct Point {
    int x = 0; // 行索引 (Column): 0 ~ BOARD_WIDTH - 1
    int y = 0; // 列索引 (Row):    0 ~ TOTAL_HEIGHT - 1（由上往下遞增）
};

struct Cell {
    TetrominoType type = TetrominoType::None;
    ItemType item = ItemType::None; // 該格是否附帶道具（Phase 1 保持 None 即可）

    // 快速判斷該格是否已被佔用
    bool isOccupied() const {
        return type != TetrominoType::None;
    }
};

// 擴充 GameState：加入連線大廳與雙人對戰中狀態
enum class GameState {
    MainMenu,
    ModeSelect,
    Lobby,          // [Phase 3 新增] Host / Join 連線設定與等待畫面
    Playing,        // 單人遊玩
    VersusPlaying,  // [Phase 3 新增] 雙人對戰中（不支援暫停）
    Paused,
    GameOver
};

// 擴充 GameModeType：加入雙人對戰入口
enum class GameModeType {
    Marathon = 0,
    Sprint = 1,
    Ultra = 2,
    ItemSurvival = 3,
    VersusBattle = 4 // [Phase 3 新增] 雙人 TCP 對戰
};

// [Phase 3 新增] 網路角色與連線狀態
enum class NetworkRole : std::uint8_t {
    None = 0,
    Host,
    Client
};

enum class ConnectionState : std::uint8_t {
    Disconnected = 0,
    WaitingForClient, // Host 等待連線中
    Connecting,       // Client 嘗試連線中
    Connected,        // 已連線（大廳就緒或對戰中）
    Failed
};

// [Phase 3 新增] TCP 封包指令型別
enum class PacketType : std::uint8_t {
    StartMatch = 1,   // Host 通知開局
    BoardSnapshot,    // 同步可見棋盤 (200 bytes) + 分數 + 行數
    GarbageAttack,    // 送出垃圾行數 (int32)
    FogAttack,        // 送出迷霧秒數 (float)
    GameOverNotice,   // 通知對手己方已落敗
    RematchRequest    // 要求再戰
};

// [Phase 3 新增] 對手顯示資料（供 Renderer 繪製右側對手畫面）
struct OpponentSnapshot {
    std::array<std::uint8_t, BOARD_WIDTH * VISIBLE_HEIGHT> cells{};
    int score = 0;
    int linesCleared = 0;
    bool connected = false;
    bool gameOver = false;
};

// [Phase 3 新增] 對戰中產生的待發送攻擊事件（由 GameSession 產出，main.cpp 轉交 NetworkManager）
struct BattleOutgoingEvents {
    int garbageToSend = 0;
    float fogSecondsToSend = 0.0f;
};

} // namespace Tetris