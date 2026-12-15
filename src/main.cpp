#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <optional>
#include <string>
#include "GameSession.h"
#include "Renderer.h"
#include "Types.h"
#include "VersusNetwork.h"

namespace Tetris {

std::optional<InputAction> mapKeyToAction(sf::Keyboard::Key key) {
    switch (key) {
        case sf::Keyboard::Key::Left:
        case sf::Keyboard::Key::A:
            return InputAction::MoveLeft;
        case sf::Keyboard::Key::Right:
        case sf::Keyboard::Key::D:
            return InputAction::MoveRight;
        case sf::Keyboard::Key::Down:
        case sf::Keyboard::Key::S:
            return InputAction::SoftDrop;
        case sf::Keyboard::Key::Space:
            return InputAction::HardDrop;
        case sf::Keyboard::Key::Up:
        case sf::Keyboard::Key::X:
            return InputAction::RotateCW;
        case sf::Keyboard::Key::Z:
            return InputAction::RotateCCW;
        case sf::Keyboard::Key::C:
            return InputAction::Hold;
        case sf::Keyboard::Key::E:
            return InputAction::UseItem;
        default:
            return std::nullopt;
    }
}

std::string resolveFontPath() {
    const std::array<std::string, 3> candidates{
        "assets/font.ttf",
        "C:/Windows/Fonts/consola.ttf",
        "C:/Windows/Fonts/arial.ttf"
    };
    for (const std::string& path : candidates) {
        if (std::filesystem::exists(path)) {
            return path;
        }
    }
    return "assets/font.ttf";
}

void updateGameView(sf::RenderWindow& window, sf::Vector2u windowSize) {
    if (windowSize.x == 0 || windowSize.y == 0) {
        return;
    }

    constexpr float baseWidth = static_cast<float>(WINDOW_WIDTH);
    constexpr float baseHeight = static_cast<float>(WINDOW_HEIGHT);
    constexpr float baseAspect = baseWidth / baseHeight;
    const float windowAspect =
        static_cast<float>(windowSize.x) / static_cast<float>(windowSize.y);

    sf::FloatRect viewport({0.0f, 0.0f}, {1.0f, 1.0f});
    if (windowAspect > baseAspect) {
        viewport.size.x = baseAspect / windowAspect;
        viewport.position.x = (1.0f - viewport.size.x) * 0.5f;
    } else {
        viewport.size.y = windowAspect / baseAspect;
        viewport.position.y = (1.0f - viewport.size.y) * 0.5f;
    }

    sf::View view;
    view.setSize({baseWidth, baseHeight});
    view.setCenter({baseWidth * 0.5f, baseHeight * 0.5f});
    view.setViewport(viewport);
    window.setView(view);
}

} // namespace Tetris

int main() {
    using namespace Tetris;

    sf::RenderWindow window(
        sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}),
        "Tetris"
    );
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);
    updateGameView(window, window.getSize());

    GameSession session;
    Renderer renderer(resolveFontPath());
    GameState state = GameState::MainMenu;
    GameModeType selectedMode = GameModeType::Marathon;
    LobbyRole lobbyRole = LobbyRole::Host;
    VersusNetwork network;
    VersusSnapshot opponent;
    std::string clientAddress = "127.0.0.1";
    bool hostStarted = false;
    bool versusVictory = false;
    bool versusDisconnected = false;
    sf::Clock clock;
    int repeatDirection = 0;
    float horizontalRepeatTimer = 0.0f;
    float softDropTimer = 0.0f;

    auto resetInputRepeat = [&]() {
        repeatDirection = 0;
        horizontalRepeatTimer = 0.0f;
        softDropTimer = 0.0f;
    };

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        dt = std::clamp(dt, 0.0f, 0.1f);
        bool skipUpdateThisFrame = false;

        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                break;
            }
            if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                updateGameView(window, resized->size);
            }

            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                const sf::Keyboard::Key code = keyPressed->code;

                if (state == GameState::MainMenu) {
                    if (code == sf::Keyboard::Key::Enter) {
                        state = GameState::ModeSelect;
                        resetInputRepeat();
                        clock.restart();
                        skipUpdateThisFrame = true;
                    }
                } else if (state == GameState::ModeSelect) {
                    if (code == sf::Keyboard::Key::Up || code == sf::Keyboard::Key::W) {
                        const int count = 5;
                        const int current = static_cast<int>(selectedMode);
                        selectedMode = static_cast<GameModeType>((current + count - 1) % count);
                    } else if (code == sf::Keyboard::Key::Down || code == sf::Keyboard::Key::S) {
                        const int count = 5;
                        selectedMode = static_cast<GameModeType>(
                            (static_cast<int>(selectedMode) + 1) % count);
                    } else if (code == sf::Keyboard::Key::Enter) {
                        if (selectedMode == GameModeType::VersusBattle) {
                            network.reset();
                            lobbyRole = LobbyRole::Host;
                            clientAddress.clear();
                            hostStarted = false;
                            state = GameState::Lobby;
                        } else {
                            session.reset(selectedMode);
                            state = GameState::Playing;
                        }
                        resetInputRepeat();
                        clock.restart();
                        skipUpdateThisFrame = true;
                    } else if (code == sf::Keyboard::Key::Escape) {
                        state = GameState::MainMenu;
                    }
                } else if (state == GameState::Lobby) {
                    if (code == sf::Keyboard::Key::Escape) {
                        network.reset();
                        hostStarted = false;
                        state = GameState::ModeSelect;
                    } else if (code == sf::Keyboard::Key::Tab && !network.isConnected()) {
                        network.reset();
                        hostStarted = false;
                        lobbyRole = lobbyRole == LobbyRole::Host
                            ? LobbyRole::Client : LobbyRole::Host;
                    } else if (code == sf::Keyboard::Key::Backspace &&
                               lobbyRole == LobbyRole::Client &&
                               !network.isConnected() && !clientAddress.empty()) {
                        clientAddress.pop_back();
                    } else if (code == sf::Keyboard::Key::Enter) {
                        if (lobbyRole == LobbyRole::Host) {
                            if (!hostStarted && network.startHosting()) {
                                hostStarted = true;
                            } else if (network.isConnected()) {
                                network.startMatch();
                                session.resetVersus();
                                opponent = {};
                                versusVictory = false;
                                versusDisconnected = false;
                                state = GameState::VersusPlaying;
                                skipUpdateThisFrame = true;
                            }
                        } else if (!network.isConnected()) {
                            network.connectTo(clientAddress.empty() ? "127.0.0.1" : clientAddress);
                        }
                    }
                } else if (state == GameState::Playing) {
                    if (code == sf::Keyboard::Key::Escape ||
                        code == sf::Keyboard::Key::P) {
                        state = GameState::Paused;
                        resetInputRepeat();
                    } else if (auto action = mapKeyToAction(code)) {
                        session.handleInput(*action);
                        if (*action == InputAction::MoveLeft ||
                            *action == InputAction::MoveRight) {
                            repeatDirection = *action == InputAction::MoveLeft ? -1 : 1;
                            horizontalRepeatTimer = 0.18f;
                        } else if (*action == InputAction::SoftDrop) {
                            softDropTimer = 0.0f;
                        }
                    }
                } else if (state == GameState::VersusPlaying) {
                    if (code == sf::Keyboard::Key::Escape) {
                        network.reset();
                        state = GameState::Lobby;
                        hostStarted = false;
                        resetInputRepeat();
                    } else if (auto action = mapKeyToAction(code)) {
                        session.handleInput(*action);
                        if (*action == InputAction::MoveLeft ||
                            *action == InputAction::MoveRight) {
                            repeatDirection = *action == InputAction::MoveLeft ? -1 : 1;
                            horizontalRepeatTimer = 0.18f;
                        } else if (*action == InputAction::SoftDrop) {
                            softDropTimer = 0.0f;
                        }
                    }
                } else if (state == GameState::Paused) {
                    if (code == sf::Keyboard::Key::Escape ||
                        code == sf::Keyboard::Key::P) {
                        state = GameState::Playing;
                        resetInputRepeat();
                        clock.restart();
                        skipUpdateThisFrame = true;
                    } else if (code == sf::Keyboard::Key::M) {
                        state = GameState::ModeSelect;
                        resetInputRepeat();
                        skipUpdateThisFrame = true;
                    }
                } else if (state == GameState::GameOver) {
                    if (code == sf::Keyboard::Key::R ||
                        code == sf::Keyboard::Key::Enter) {
                        session.reset(selectedMode);
                        state = GameState::Playing;
                        resetInputRepeat();
                        clock.restart();
                        skipUpdateThisFrame = true;
                    } else if (code == sf::Keyboard::Key::Escape) {
                        state = GameState::ModeSelect;
                        resetInputRepeat();
                    }
                } else if (state == GameState::VersusOver) {
                    if (code == sf::Keyboard::Key::Escape ||
                        code == sf::Keyboard::Key::Enter) {
                        network.reset();
                        state = GameState::Lobby;
                        hostStarted = false;
                        resetInputRepeat();
                    }
                }
            }

            if (state == GameState::Lobby) {
                if (const auto* textEntered = event->getIf<sf::Event::TextEntered>()) {
                    if (lobbyRole == LobbyRole::Client && !network.isConnected() &&
                        textEntered->unicode >= 32 && textEntered->unicode <= 126 &&
                        clientAddress.size() < 45) {
                        const char character = static_cast<char>(textEntered->unicode);
                        if (std::isalnum(static_cast<unsigned char>(character)) ||
                            character == '.' || character == '-') {
                            clientAddress.push_back(character);
                        }
                    }
                }
            }
        }

        if (state == GameState::Lobby) {
            network.updateLobby();
            if (network.isDisconnected()) {
                hostStarted = false;
            }
            if (lobbyRole == LobbyRole::Client && network.consumeStartRequest()) {
                session.resetVersus();
                opponent = {};
                versusVictory = false;
                versusDisconnected = false;
                state = GameState::VersusPlaying;
                resetInputRepeat();
                clock.restart();
                skipUpdateThisFrame = true;
            }
        }

        if ((state == GameState::Playing || state == GameState::VersusPlaying) &&
            !skipUpdateThisFrame) {
            if (window.hasFocus()) {
                const bool leftHeld =
                    sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) ||
                    sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A);
                const bool rightHeld =
                    sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) ||
                    sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D);
                const int heldDirection = leftHeld == rightHeld ? 0 : (leftHeld ? -1 : 1);
                if (heldDirection == 0) {
                    repeatDirection = 0;
                    horizontalRepeatTimer = 0.0f;
                } else if (heldDirection != repeatDirection) {
                    repeatDirection = heldDirection;
                    horizontalRepeatTimer = 0.18f;
                } else {
                    horizontalRepeatTimer -= dt;
                    if (horizontalRepeatTimer <= 0.0f) {
                        session.handleInput(heldDirection < 0
                            ? InputAction::MoveLeft
                            : InputAction::MoveRight);
                        horizontalRepeatTimer = 0.045f;
                    }
                }

                const bool softDropHeld =
                    sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down) ||
                    sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S);
                if (softDropHeld) {
                    softDropTimer += dt;
                    while (softDropTimer >= 0.04f) {
                        session.handleInput(InputAction::SoftDrop);
                        softDropTimer -= 0.04f;
                    }
                } else {
                    softDropTimer = 0.0f;
                }
            } else {
                resetInputRepeat();
            }

            if (state == GameState::Playing) {
                session.update(dt);
                if (session.isGameOver()) {
                    state = GameState::GameOver;
                    resetInputRepeat();
                }
            } else {
                if (!session.isGameOver()) {
                    session.update(dt);
                }
                network.updateMatch(session, opponent, dt);
                if (network.isDisconnected()) {
                    versusDisconnected = true;
                    state = GameState::VersusOver;
                    resetInputRepeat();
                } else if (opponent.finished) {
                    versusVictory = !session.isGameOver() && !opponent.victory;
                    state = GameState::VersusOver;
                    resetInputRepeat();
                }
            }
        }

        window.clear(sf::Color(20, 22, 30));
        const LobbyDisplayState lobby{
            lobbyRole,
            clientAddress,
            network.getLocalAddress(),
            network.getStatus(),
            network.isConnected()
        };
        renderer.render(window, session, state, selectedMode, &lobby, &opponent,
                        versusVictory, versusDisconnected);
        window.display();
    }

    return 0;
}