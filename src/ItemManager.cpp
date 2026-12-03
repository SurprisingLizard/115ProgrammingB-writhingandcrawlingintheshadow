#include "ItemManager.h"

namespace Tetris {

/**
 * [組員 A 任務 26] 重置道具欄與所有狀態計時器
 */
void ItemManager::reset() {
    // TODO: 清空 m_inventory，並將 m_slowTimer、m_boostTimer 歸零
}

/**
 * [組員 A 任務 27] 每幀更新持續性道具計時器
 * 實作要求：若計時器 > 0 則扣除 deltaTime，最低扣到 0.0f（不可為負）
 */
void ItemManager::update(float deltaTime) {
    (void)deltaTime;
    // TODO: 更新 m_slowTimer 與 m_boostTimer
}

/**
 * [組員 A 任務 28] 取得並加入道具至道具欄
 * 實作要求：若 item == None 或已達 MAX_SLOTS 回傳 false；否則加入佇列尾端並回傳 true
 */
bool ItemManager::addItem(ItemType item) {
    (void)item;
    // TODO: 加入道具至 m_inventory
    return false;
}

/**
 * [組員 A 任務 29] 觸發道具欄最前方的道具
 * 實作要求：
 * - 佇列為空回傳 triggered = false
 * - 取出 front() 並依類型設定效果：
 *   - ClearBottom2: payload.clearSelfBottomLines = 2
 *   - SlowGravity:  m_slowTimer = 10.0f
 *   - ScoreBoost:   m_boostTimer = 15.0f
 *   - SendGarbage / FogMask: 留待 Phase 3 連線階段實作
 */
ItemEffectPayload ItemManager::useNextItem() {
    // TODO: 取出並套用道具效果
    return ItemEffectPayload{};
}

float ItemManager::getGravityMultiplier() const {
    // TODO: m_slowTimer > 0.0f 時回傳 0.5f，否則 1.0f
    return 1.0f;
}

int ItemManager::getScoreMultiplier() const {
    // TODO: m_boostTimer > 0.0f 時回傳 2，否則 1
    return 1;
}

std::string ItemManager::getItemName(ItemType item) {
    switch (item) {
        case ItemType::ClearBottom2: return "Clear 2 Lines";
        case ItemType::SlowGravity:  return "Slow Gravity";
        case ItemType::ScoreBoost:   return "2x Score";
        default:                     return "None";
    }
}

} // namespace Tetris