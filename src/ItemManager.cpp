#include "ItemManager.h"
#include <algorithm>

namespace Tetris {

/**
 * [組員 A 任務 26] 重置道具欄與所有狀態計時器
 */
void ItemManager::reset() {
    m_inventory.clear();
    m_slowTimer = 0.0f;
    m_boostTimer = 0.0f;
}

/**
 * [組員 A 任務 27] 每幀更新持續性道具計時器
 * 實作要求：若計時器 > 0 則扣除 deltaTime，最低扣到 0.0f（不可為負）
 */
void ItemManager::update(float deltaTime) {
    if (!(deltaTime > 0.0f)) {
        return;
    }

    m_slowTimer = std::max(0.0f, m_slowTimer - deltaTime);
    m_boostTimer = std::max(0.0f, m_boostTimer - deltaTime);
}

/**
 * [組員 A 任務 28] 取得並加入道具至道具欄
 * 實作要求：若 item == None 或已達 MAX_SLOTS 回傳 false；否則加入佇列尾端並回傳 true
 */
bool ItemManager::addItem(ItemType item) {
    if (item == ItemType::None || m_inventory.size() >= MAX_SLOTS) {
        return false;
    }

    m_inventory.push_back(item);
    return true;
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
    if (m_inventory.empty()) {
        return {};
    }

    const ItemType item = m_inventory.front();
    m_inventory.pop_front();

    ItemEffectPayload payload;
    payload.triggered = true;
    payload.usedItem = item;

    switch (item) {
        case ItemType::ClearBottom2:
            payload.clearSelfBottomLines = 2;
            break;
        case ItemType::SlowGravity:
            m_slowTimer = 10.0f;
            break;
        case ItemType::ScoreBoost:
            m_boostTimer = 15.0f;
            break;
        case ItemType::GarbageAttack:
            payload.sendGarbageLines = 2;
            break;
        case ItemType::FogMask:
            payload.sendFogSeconds = 5.0f;
            break;
        default:
            break;
    }

    return payload;
}

float ItemManager::getGravityMultiplier() const {
    return m_slowTimer > 0.0f ? 0.5f : 1.0f;
}

int ItemManager::getScoreMultiplier() const {
    return m_boostTimer > 0.0f ? 2 : 1;
}

std::string ItemManager::getItemName(ItemType item) {
    switch (item) {
        case ItemType::ClearBottom2: return "Clear 2 Lines";
        case ItemType::SlowGravity:  return "Slow Gravity";
        case ItemType::ScoreBoost:   return "2x Score";
        case ItemType::GarbageAttack: return "Garbage Attack";
        case ItemType::FogMask:       return "Fog Attack";
        default:                     return "None";
    }
}

} // namespace Tetris