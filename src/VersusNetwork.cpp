#include "VersusNetwork.h"

#include <algorithm>
#include <cstdint>

namespace Tetris {
namespace {

enum class Message : std::int32_t {
    Start = 1,
    Snapshot,
    Garbage,
    Fog
};

} // namespace

VersusNetwork::VersusNetwork() {
    if (const auto address = sf::IpAddress::getLocalAddress()) {
        m_localAddress = address->toString();
    }
}

void VersusNetwork::reset() {
    if (m_listenerOpen) {
        m_listener.close();
    }
    m_socket.disconnect();
    m_listenerOpen = false;
    m_connected = false;
    m_disconnected = false;
    m_startRequested = false;
    m_snapshotTimer = 0.0f;
    m_status = "Choose Host or Client.";
}

bool VersusNetwork::startHosting() {
    reset();
    const sf::Socket::Status result = m_listener.listen(PORT);
    if (result != sf::Socket::Status::Done) {
        m_status = "Could not open TCP port " + std::to_string(PORT) + ".";
        return false;
    }

    m_listener.setBlocking(false);
    m_listenerOpen = true;
    m_status = "Waiting for a player...";
    return true;
}

bool VersusNetwork::connectTo(const std::string& addressText) {
    reset();
    const auto address = sf::IpAddress::resolve(addressText);
    if (!address) {
        m_status = "Invalid IP address. Enter an IPv4 address or localhost.";
        return false;
    }

    const sf::Socket::Status result =
        m_socket.connect(*address, PORT, sf::seconds(2.0f));
    if (result != sf::Socket::Status::Done) {
        m_status = "Could not connect. Check the IP and host firewall.";
        return false;
    }

    m_socket.setBlocking(false);
    m_connected = true;
    m_status = "Connected. Waiting for the host to start...";
    return true;
}

void VersusNetwork::updateLobby() {
    if (m_listenerOpen && !m_connected) {
        const sf::Socket::Status result = m_listener.accept(m_socket);
        if (result == sf::Socket::Status::Done) {
            m_socket.setBlocking(false);
            m_connected = true;
            m_status = "Player connected. Press Enter to start.";
        } else if (result != sf::Socket::Status::NotReady) {
            m_status = "Connection failed while accepting the player.";
        }
    }

    if (!m_connected) {
        return;
    }

    sf::Packet packet;
    const sf::Socket::Status result = m_socket.receive(packet);
    if (result == sf::Socket::Status::Done) {
        handleMessage(packet, nullptr, nullptr);
    } else if (result == sf::Socket::Status::Disconnected ||
               result == sf::Socket::Status::Error) {
        disconnect("The other player disconnected.");
    }
}

void VersusNetwork::startMatch() {
    sf::Packet packet;
    packet << static_cast<std::int32_t>(Message::Start);
    if (sendMessage(packet)) {
        m_status = "Match started.";
    }
}

void VersusNetwork::updateMatch(GameSession& session,
                                VersusSnapshot& remote,
                                float deltaTime) {
    if (!m_connected) {
        return;
    }

    const int garbageLines = session.takePendingGarbageAttack();
    if (garbageLines > 0) {
        sf::Packet attack;
        attack << static_cast<std::int32_t>(Message::Garbage)
               << static_cast<std::int32_t>(garbageLines);
        sendMessage(attack);
    }
    if (session.takePendingFogAttack()) {
        sf::Packet fog;
        fog << static_cast<std::int32_t>(Message::Fog);
        sendMessage(fog);
    }

    m_snapshotTimer += std::max(0.0f, deltaTime);
    if (m_snapshotTimer >= 0.05f) {
        m_snapshotTimer = 0.0f;
        sf::Packet snapshot = makeSnapshot(session);
        sendMessage(snapshot);
    }

    while (m_connected) {
        sf::Packet packet;
        const sf::Socket::Status result = m_socket.receive(packet);
        if (result == sf::Socket::Status::Done) {
            handleMessage(packet, &session, &remote);
        } else if (result == sf::Socket::Status::Disconnected ||
                   result == sf::Socket::Status::Error) {
            disconnect("The other player disconnected.");
            break;
        } else {
            break;
        }
    }
}

bool VersusNetwork::consumeStartRequest() {
    const bool requested = m_startRequested;
    m_startRequested = false;
    return requested;
}

bool VersusNetwork::sendMessage(sf::Packet& packet) {
    if (!m_connected) {
        return false;
    }

    m_socket.setBlocking(true);
    const sf::Socket::Status result = m_socket.send(packet);
    m_socket.setBlocking(false);
    if (result != sf::Socket::Status::Done) {
        disconnect("Network send failed.");
        return false;
    }
    return true;
}

void VersusNetwork::handleMessage(sf::Packet& packet,
                                  GameSession* session,
                                  VersusSnapshot* remote) {
    std::int32_t rawMessage = 0;
    packet >> rawMessage;
    if (!packet) {
        disconnect("Received an invalid network message.");
        return;
    }

    switch (static_cast<Message>(rawMessage)) {
        case Message::Start:
            m_startRequested = true;
            m_status = "Host started the match.";
            break;
        case Message::Garbage: {
            std::int32_t lines = 0;
            packet >> lines;
            if (!packet || lines < 1 || lines > TOTAL_HEIGHT || !session) {
                disconnect("Received an invalid attack.");
                return;
            }
            session->receiveGarbage(lines);
            break;
        }
        case Message::Fog:
            if (!session) {
                disconnect("Received an invalid fog attack.");
                return;
            }
            session->receiveFog(5.0f);
            break;
        case Message::Snapshot: {
            if (!remote) {
                return;
            }
            std::int32_t score = 0;
            std::int32_t lines = 0;
            std::int32_t finished = 0;
            std::int32_t victory = 0;
            packet >> score >> lines >> finished >> victory;
            if (!packet || score < 0 || lines < 0 ||
                (finished != 0 && finished != 1) ||
                (victory != 0 && victory != 1)) {
                disconnect("Received an invalid player snapshot.");
                return;
            }

            remote->score = score;
            remote->lines = lines;
            remote->finished = finished != 0;
            remote->victory = victory != 0;
            for (TetrominoType& cell : remote->cells) {
                std::int32_t type = 0;
                packet >> type;
                if (!packet || type < 0 ||
                    type > static_cast<std::int32_t>(TetrominoType::Garbage)) {
                    disconnect("Received an invalid board snapshot.");
                    return;
                }
                cell = static_cast<TetrominoType>(type);
            }
            break;
        }
        default:
            disconnect("Received an unknown network message.");
            break;
    }
}

sf::Packet VersusNetwork::makeSnapshot(const GameSession& session) const {
    sf::Packet packet;
    packet << static_cast<std::int32_t>(Message::Snapshot)
           << static_cast<std::int32_t>(session.getScore())
           << static_cast<std::int32_t>(session.getLinesCleared())
           << static_cast<std::int32_t>(session.isGameOver() ? 1 : 0)
           << static_cast<std::int32_t>(session.isVictory() ? 1 : 0);

    std::array<TetrominoType, VERSUS_CELL_COUNT> cells{};
    const Board& board = session.getBoard();
    for (int y = 0; y < VISIBLE_HEIGHT; ++y) {
        for (int x = 0; x < BOARD_WIDTH; ++x) {
            cells[static_cast<std::size_t>(y * BOARD_WIDTH + x)] =
                board.getCell(x, y + BUFFER_HEIGHT).type;
        }
    }

    if (!session.isGameOver()) {
        for (const Point& block : session.getCurrentPiece().getWorldBlocks()) {
            if (block.x >= 0 && block.x < BOARD_WIDTH &&
                block.y >= BUFFER_HEIGHT && block.y < TOTAL_HEIGHT) {
                cells[static_cast<std::size_t>(
                    (block.y - BUFFER_HEIGHT) * BOARD_WIDTH + block.x)] =
                    session.getCurrentPiece().getType();
            }
        }
    }

    for (TetrominoType cell : cells) {
        packet << static_cast<std::int32_t>(cell);
    }
    return packet;
}

void VersusNetwork::disconnect(const std::string& reason) {
    m_socket.disconnect();
    if (m_listenerOpen) {
        m_listener.close();
        m_listenerOpen = false;
    }
    m_connected = false;
    m_disconnected = true;
    m_status = reason;
}

} // namespace Tetris
