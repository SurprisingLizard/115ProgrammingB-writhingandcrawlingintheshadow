#include "NetworkManager.h"

namespace Tetris {

NetworkManager::NetworkManager() {
    m_listener.setBlocking(false);
    m_socket.setBlocking(false);
}

NetworkManager::~NetworkManager() {
    disconnect();
}

/**
 * [組員 A 任務 30] 啟動 Host 端監聽
 * 實作要求：
 * - 先呼叫 disconnect() 清除舊狀態
 * - 呼叫 m_listener.listen(port)，並保持 non-blocking
 * - 成功時設 m_role = Host、m_state = WaitingForClient、更新 m_statusMessage
 */
bool NetworkManager::startHost(std::uint16_t port) {
    (void)port;
    // TODO: 實作 Host 監聽
    return false;
}

/**
 * [組員 A 任務 31] Client 端連線至 Host
 * 實作要求（SFML 3.x 注意事項）：
 * - 使用 sf::IpAddress::resolve(ipAddress) 取得 std::optional<sf::IpAddress>
 * - 連線測試期間可短暫切回 blocking 並帶入 sf::seconds(3.0f) 逾時，成功後務必設回 setBlocking(false)
 * - 成功時設 m_role = Client、m_state = Connected；失敗設 Failed 並填寫錯誤原因
 */
bool NetworkManager::connectToHost(const std::string& ipAddress, std::uint16_t port) {
    (void)ipAddress;
    (void)port;
    // TODO: 實作 Client 連線
    return false;
}

/**
 * [組員 A 任務 32] 斷開連線並重置狀態
 */
void NetworkManager::disconnect() {
    m_listener.close();
    m_socket.disconnect();
    m_incomingEvents.clear();
    m_role = NetworkRole::None;
    m_state = ConnectionState::Disconnected;
    m_statusMessage = "Not connected";
}

/**
 * [組員 A 任務 33] 非阻塞輪詢接受連線與接收封包
 * 實作要求：
 * - 若為 WaitingForClient：呼叫 m_listener.accept(m_socket)，Done 時改為 Connected 並關閉 listener
 * - 若為 Connected：迴圈呼叫 m_socket.receive(packet)
 *   - Status::Done -> 交給 parsePacket(packet)
 *   - Status::Disconnected / Error -> 標記 Disconnected 與狀態訊息
 *   - Status::NotReady / Partial -> 結束本幀輪詢
 */
void NetworkManager::update() {
    // TODO: 實作非阻塞 accept 與 receive 迴圈
}

/**
 * [組員 A 任務 34] 封包序列化與發送
 * 封包格式約定：第 1 欄位固定為 static_cast<std::uint8_t>(PacketType)
 * - BoardSnapshot: type + int32 score + int32 lines + 200 個 uint8_t cells
 * - GarbageAttack: type + int32 lines
 * - FogAttack:     type + float durationSeconds
 */
bool NetworkManager::sendStartMatch() {
    // TODO
    return false;
}

bool NetworkManager::sendBoardSnapshot(const OpponentSnapshot& snapshot) {
    (void)snapshot;
    // TODO
    return false;
}

bool NetworkManager::sendGarbageAttack(int lines) {
    (void)lines;
    // TODO
    return false;
}

bool NetworkManager::sendFogAttack(float durationSeconds) {
    (void)durationSeconds;
    // TODO
    return false;
}

bool NetworkManager::sendGameOver() {
    // TODO
    return false;
}

bool NetworkManager::sendRematchRequest() {
    // TODO
    return false;
}

std::optional<NetworkEvent> NetworkManager::pollEvent() {
    if (m_incomingEvents.empty()) {
        return std::nullopt;
    }
    NetworkEvent event = m_incomingEvents.front();
    m_incomingEvents.pop_front();
    return event;
}

std::string NetworkManager::getLocalIpString() const {
    if (const auto ip = sf::IpAddress::getLocalAddress()) {
        return ip->toString();
    }
    return "127.0.0.1";
}

bool NetworkManager::sendPacket(sf::Packet& packet) {
    (void)packet;
    // TODO: 確認 isConnected() 後呼叫 m_socket.send(packet)（處理 Partial 重試或記錄斷線）
    return false;
}

void NetworkManager::parsePacket(sf::Packet& packet) {
    (void)packet;
    // TODO: 讀取 uint8_t type，依 PacketType 反序列化並 push_back 至 m_incomingEvents
}

} // namespace Tetris