#pragma once
#include <SFML/Network.hpp>
#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include "Types.h"

namespace Tetris {

struct NetworkEvent {
    PacketType type = PacketType::StartMatch;
    OpponentSnapshot snapshot;
    int garbageLines = 0;
    float fogDuration = 0.0f;
};

class NetworkManager {
public:
    static constexpr std::uint16_t DEFAULT_PORT = 54000;

    NetworkManager();
    ~NetworkManager();

    // 連線生命週期管理
    bool startHost(std::uint16_t port = DEFAULT_PORT);
    bool connectToHost(const std::string& ipAddress, std::uint16_t port = DEFAULT_PORT);
    void disconnect();

    // 每幀非阻塞輪詢：處理 accept 與收包，將解析結果推入 m_incomingEvents
    void update();

    // 發送封包介面（連線成功時呼叫）
    bool sendStartMatch();
    bool sendBoardSnapshot(const OpponentSnapshot& snapshot);
    bool sendGarbageAttack(int lines);
    bool sendFogAttack(float durationSeconds);
    bool sendGameOver();
    bool sendRematchRequest();

    // 供 main.cpp 逐筆取出收到的網路事件
    std::optional<NetworkEvent> pollEvent();

    // 狀態查詢
    NetworkRole getRole() const { return m_role; }
    ConnectionState getState() const { return m_state; }
    bool isConnected() const { return m_state == ConnectionState::Connected; }
    std::string getStatusMessage() const { return m_statusMessage; }
    std::string getLocalIpString() const;

private:
    bool sendPacket(sf::Packet& packet);
    void parsePacket(sf::Packet& packet);

    sf::TcpListener m_listener;
    sf::TcpSocket m_socket;
    NetworkRole m_role = NetworkRole::None;
    ConnectionState m_state = ConnectionState::Disconnected;
    std::string m_statusMessage = "Not connected";
    std::deque<NetworkEvent> m_incomingEvents;
};

} // namespace Tetris