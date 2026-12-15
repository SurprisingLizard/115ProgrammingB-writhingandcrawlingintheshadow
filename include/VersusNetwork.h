#pragma once

#include <array>
#include <cstddef>
#include <string>

#include <SFML/Network.hpp>

#include "GameSession.h"

namespace Tetris {

constexpr std::size_t VERSUS_CELL_COUNT =
    static_cast<std::size_t>(BOARD_WIDTH * VISIBLE_HEIGHT);

enum class LobbyRole {
    Host,
    Client
};

struct VersusSnapshot {
    std::array<TetrominoType, VERSUS_CELL_COUNT> cells{};
    int score = 0;
    int lines = 0;
    bool finished = false;
    bool victory = false;
};

struct LobbyDisplayState {
    LobbyRole role = LobbyRole::Host;
    std::string address;
    std::string localAddress;
    std::string status;
    bool connected = false;
};

class VersusNetwork {
public:
    static constexpr unsigned short PORT = 51777;

    VersusNetwork();

    void reset();
    bool startHosting();
    bool connectTo(const std::string& address);
    void updateLobby();
    void startMatch();
    void updateMatch(GameSession& session, VersusSnapshot& remote, float deltaTime);

    bool isConnected() const { return m_connected; }
    bool isDisconnected() const { return m_disconnected; }
    bool consumeStartRequest();
    const std::string& getStatus() const { return m_status; }
    const std::string& getLocalAddress() const { return m_localAddress; }

private:
    bool sendMessage(sf::Packet& packet);
    void handleMessage(sf::Packet& packet, GameSession* session, VersusSnapshot* remote);
    sf::Packet makeSnapshot(const GameSession& session) const;
    void disconnect(const std::string& reason);

    sf::TcpListener m_listener;
    sf::TcpSocket m_socket;
    bool m_listenerOpen = false;
    bool m_connected = false;
    bool m_disconnected = false;
    bool m_startRequested = false;
    float m_snapshotTimer = 0.0f;
    std::string m_status = "Choose Host or Client.";
    std::string m_localAddress = "127.0.0.1";
};

} // namespace Tetris
