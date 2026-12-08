#pragma once
#include <deque>
#include <string>
#include "Types.h"

namespace Tetris {

// 使用單人道具後回傳給 GameSession 執行的效果指令
struct ItemEffectPayload {
    bool triggered = false;
    ItemType usedItem = ItemType::None;
    int clearSelfBottomLines = 0; // 消除自身底層行數
    int sendGarbageLines = 0;     // [Phase 3 新增] 送給對手的垃圾行數
    float sendFogSeconds = 0.0f;  // [Phase 3 新增] 遮蔽對手視野秒數
};

class ItemManager {
public:
    static constexpr std::size_t MAX_SLOTS = 3;

    void reset();
    void update(float deltaTime);

    bool addItem(ItemType item);
    ItemEffectPayload useNextItem();

    // 狀態查詢（供 GameSession 計算重力／分數與 Renderer 顯示倒數）
    float getGravityMultiplier() const; // 減速生效中回傳 0.5f，否則 1.0f
    int getScoreMultiplier() const;     // 加倍生效中回傳 2，否則 1
    float getSlowRemaining() const { return m_slowTimer; }
    float getBoostRemaining() const { return m_boostTimer; }

    const std::deque<ItemType>& getInventory() const { return m_inventory; }
    static std::string getItemName(ItemType item);

private:
    std::deque<ItemType> m_inventory;
    float m_slowTimer = 0.0f;
    float m_boostTimer = 0.0f;
};

} // namespace Tetris