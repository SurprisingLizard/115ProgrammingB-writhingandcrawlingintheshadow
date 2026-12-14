
#include "NetworkManager.h"

#include <SFML/System.hpp>
#include <cmath>
#include <cstdint>

namespace Tetris {

NetworkManager::NetworkManager() {
    m_listener.setBlocking(false);
    m_socket.setBlocking(false);
}

NetworkManager::~NetworkManager() {
    disconnect();
}

// ==========================================
// [組員 A 任務 30] 啟動 Host 端監聽
// ==========================================
bool NetworkManager::startHost(std::uint16_t port) {
    disconnect();

    m_role = NetworkRole::Host;
    m_listener.setBlocking(false);

    const auto status = m_listener.listen(port);

    if (status != sf::Socket::Status::Done) {
        m_listener.close();

        m_state = ConnectionState::Failed;
        m_statusMessage =
            "Failed to listen on port " +
            std::to_string(port);

        return false;
    }

    m_state = ConnectionState::WaitingForClient;

    m_statusMessage =
        "Waiting for client on port " +
        std::to_string(port);

    return true;
}

// ==========================================
// [組員 A 任務 31] Client 連線至 Host
// ==========================================
bool NetworkManager::connectToHost(
    const std::string& ipAddress,
    std::uint16_t port) {

    disconnect();

    m_role = NetworkRole::Client;
    m_state = ConnectionState::Connecting;
    m_statusMessage = "Connecting to " + ipAddress;

    const auto ip = sf::IpAddress::resolve(ipAddress);

    if (!ip) {
        m_state = ConnectionState::Failed;
        m_statusMessage = "Invalid IP address";

        return false;
    }

    // 連線時暫時使用 blocking，逾時設定為 3 秒
    m_socket.setBlocking(true);

    const auto status = m_socket.connect(
        *ip,
        port,
        sf::seconds(3.0f)
    );

    // 連線完成後恢復非阻塞模式
    m_socket.setBlocking(false);

    if (status != sf::Socket::Status::Done) {
        m_socket.disconnect();

        m_state = ConnectionState::Failed;
        m_statusMessage =
            "Failed to connect to " + ipAddress;

        return false;
    }

    m_state = ConnectionState::Connected;

    m_statusMessage =
        "Connected to " + ipAddress;

    return true;
}

// ==========================================
// [組員 A 任務 32] 斷線並重置狀態
// ==========================================
void NetworkManager::disconnect() {
    m_listener.close();
    m_socket.disconnect();

    m_listener.setBlocking(false);
    m_socket.setBlocking(false);

    m_incomingEvents.clear();

    m_role = NetworkRole::None;
    m_state = ConnectionState::Disconnected;
    m_statusMessage = "Not connected";
}

// ==========================================
// [組員 A 任務 33] 非阻塞連線與收包
// ==========================================
void NetworkManager::update() {

    // Host 等待 Client 加入
    if (m_state == ConnectionState::WaitingForClient) {

        const auto status =
            m_listener.accept(m_socket);

        if (status == sf::Socket::Status::Done) {

            m_socket.setBlocking(false);
            m_listener.close();

            m_state = ConnectionState::Connected;
            m_statusMessage = "Client connected";

        } else if (
            status == sf::Socket::Status::Error ||
            status == sf::Socket::Status::Disconnected) {

            m_listener.close();
            m_socket.disconnect();

            m_state = ConnectionState::Failed;
            m_statusMessage = "Failed to accept client";

            return;

        } else {
            return;
        }
    }

    if (!isConnected()) {
        return;
    }

    // 每幀最多處理 128 個封包，避免遊戲卡住
    constexpr int MAX_PACKETS_PER_FRAME = 128;

    for (int i = 0; i < MAX_PACKETS_PER_FRAME; ++i) {

        sf::Packet packet;

        const auto status =
            m_socket.receive(packet);

        if (status == sf::Socket::Status::Done) {

            parsePacket(packet);

        } else if (
            status == sf::Socket::Status::NotReady ||
            status == sf::Socket::Status::Partial) {

            break;

        } else if (
            status == sf::Socket::Status::Disconnected) {

            m_socket.disconnect();

            m_state = ConnectionState::Disconnected;
            m_statusMessage = "Opponent disconnected";

            break;

        } else {

            m_socket.disconnect();

            m_state = ConnectionState::Disconnected;
            m_statusMessage = "Network receive error";

            break;
        }
    }
}

// ==========================================
// [組員 A 任務 34] 封包序列化與傳送
// ==========================================

// 通知對手開始遊戲
bool NetworkManager::sendStartMatch() {
    sf::Packet packet;

    packet << static_cast<std::uint8_t>(
        PacketType::StartMatch
    );

    return sendPacket(packet);
}

// 傳送棋盤快照、分數與消行數
bool NetworkManager::sendBoardSnapshot(
    const OpponentSnapshot& snapshot) {

    sf::Packet packet;

    packet
        << static_cast<std::uint8_t>(
            PacketType::BoardSnapshot
        )
        << static_cast<std::int32_t>(snapshot.score)
        << static_cast<std::int32_t>(snapshot.linesCleared);

    for (const auto cell : snapshot.cells) {
        packet << cell;
    }

    return sendPacket(packet);
}

// 傳送垃圾行攻擊
bool NetworkManager::sendGarbageAttack(int lines) {
    if (lines <= 0) {
        return false;
    }

    sf::Packet packet;

    packet
        << static_cast<std::uint8_t>(
            PacketType::GarbageAttack
        )
        << static_cast<std::int32_t>(lines);

    return sendPacket(packet);
}

// 傳送迷霧攻擊
bool NetworkManager::sendFogAttack(
    float durationSeconds) {

    if (!std::isfinite(durationSeconds) ||
        durationSeconds <= 0.0f) {

        return false;
    }

    sf::Packet packet;

    packet
        << static_cast<std::uint8_t>(
            PacketType::FogAttack
        )
        << durationSeconds;

    return sendPacket(packet);
}

// 通知對手自己已經落敗
bool NetworkManager::sendGameOver() {
    sf::Packet packet;

    packet << static_cast<std::uint8_t>(
        PacketType::GameOverNotice
    );

    return sendPacket(packet);
}

// 通知對手要求重新對戰
bool NetworkManager::sendRematchRequest() {
    sf::Packet packet;

    packet << static_cast<std::uint8_t>(
        PacketType::RematchRequest
    );

    return sendPacket(packet);
}

// ==========================================
// 取出收到的網路事件
// ==========================================
std::optional<NetworkEvent> NetworkManager::pollEvent() {

    if (m_incomingEvents.empty()) {
        return std::nullopt;
    }

    NetworkEvent event = m_incomingEvents.front();

    m_incomingEvents.pop_front();

    return event;
}

// ==========================================
// 取得本機 IP 位址
// ==========================================
std::string NetworkManager::getLocalIpString() const {

    if (const auto ip =
            sf::IpAddress::getLocalAddress()) {

        return ip->toString();
    }

    return "127.0.0.1";
}

// ==========================================
// 實際傳送 TCP 封包
// ==========================================
bool NetworkManager::sendPacket(sf::Packet& packet) {

    if (!isConnected()) {
        return false;
    }

    constexpr int MAX_SEND_ATTEMPTS = 10;

    for (int attempt = 0;
         attempt < MAX_SEND_ATTEMPTS;
         ++attempt) {

        const auto status = m_socket.send(packet);

        if (status == sf::Socket::Status::Done) {
            return true;
        }

        if (status == sf::Socket::Status::Partial ||
            status == sf::Socket::Status::NotReady) {

            // 必須使用相同封包繼續傳送
            sf::sleep(sf::milliseconds(1));

            continue;
        }

        m_socket.disconnect();

        m_state = ConnectionState::Disconnected;

        if (status == sf::Socket::Status::Disconnected) {
            m_statusMessage = "Opponent disconnected";
        } else {
            m_statusMessage = "Network send error";
        }

        return false;
    }

    // 避免未完成封包破壞後續 TCP 資料
    m_socket.disconnect();

    m_state = ConnectionState::Disconnected;
    m_statusMessage = "Network send timeout";

    return false;
}

// ==========================================
// 解析接收到的 TCP 封包
// ==========================================
void NetworkManager::parsePacket(sf::Packet& packet) {

    std::uint8_t rawType = 0;

    if (!(packet >> rawType)) {
        return;
    }

    const PacketType type =
        static_cast<PacketType>(rawType);

    NetworkEvent event{};

    event.type = type;

    switch (type) {

        case PacketType::StartMatch:
            break;

        case PacketType::BoardSnapshot: {

            std::int32_t score = 0;
            std::int32_t lines = 0;

            if (!(packet >> score >> lines)) {
                return;
            }

            if (score < 0 || lines < 0) {
                return;
            }

            event.snapshot.score = score;
            event.snapshot.linesCleared = lines;
            event.snapshot.connected = true;

            for (auto& cell : event.snapshot.cells) {

                if (!(packet >> cell)) {
                    return;
                }

                if (cell > static_cast<std::uint8_t>(
                        TetrominoType::Garbage)) {

                    return;
                }
            }

            break;
        }

        case PacketType::GarbageAttack: {

            std::int32_t lines = 0;

            if (!(packet >> lines)) {
                return;
            }

            if (lines <= 0) {
                return;
            }

            event.garbageLines = lines;

            break;
        }

        case PacketType::FogAttack: {

            float duration = 0.0f;

            if (!(packet >> duration)) {
                return;
            }

            if (!std::isfinite(duration) ||
                duration <= 0.0f) {

                return;
            }

            event.fogDuration = duration;

            break;
        }

        case PacketType::GameOverNotice:

            event.snapshot.gameOver = true;

            break;

        case PacketType::RematchRequest:
            break;

        default:
            return;
    }

    // 拒絕格式不正確或含有額外資料的封包
    if (!packet || !packet.endOfPacket()) {
        return;
    }

    m_incomingEvents.push_back(event);
}

} // namespace Tetris
