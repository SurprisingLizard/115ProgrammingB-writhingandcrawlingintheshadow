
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
 * Phase 3：新增垃圾行攻擊與迷霧攻擊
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

        // [Phase 3 新增] 垃圾行攻擊
        case ItemType::SendGarbage:
            payload.sendGarbageLines = 2;
            break;

        // [Phase 3 新增] 迷霧攻擊
        case ItemType::FogMask:
            payload.sendFogSeconds = 6.0f;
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

        // [Phase 3 新增] 對戰道具名稱
        case ItemType::SendGarbage:  return "Send Garbage";
        case ItemType::FogMask:      return "Fog Mask";

        default:                    return "None";
    }
}

} // namespace Tetris
