#include <SFML/Graphics.hpp>
#include <array>
#include <filesystem>
#include <optional>
#include <string>
#include "GameSession.h"
#include "Renderer.h"
#include "Types.h"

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

} // namespace Tetris

int main() {
    using namespace Tetris;

    constexpr unsigned int WINDOW_WIDTH = 800;
    constexpr unsigned int WINDOW_HEIGHT = 700;

    sf::RenderWindow window(
        sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}),
        "Tetris - Phase 1 Test"
    );
    window.setFramerateLimit(60);

    GameSession session;
    Renderer renderer(resolveFontPath());
    GameState state = GameState::MainMenu;
    sf::Clock clock;

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        if (dt > 0.1f) {
            dt = 0.1f;
        }

        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                break;
            }

            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                const sf::Keyboard::Key code = keyPressed->code;

                if (state == GameState::MainMenu) {
                    if (code == sf::Keyboard::Key::Enter) {
                        session.reset();
                        state = GameState::Playing;
                        clock.restart();
                    }
                } else if (state == GameState::Playing) {
                    if (code == sf::Keyboard::Key::Escape ||
                        code == sf::Keyboard::Key::P) {
                        state = GameState::Paused;
                    } else if (auto action = mapKeyToAction(code)) {
                        session.handleInput(*action);
                    }
                } else if (state == GameState::Paused) {
                    if (code == sf::Keyboard::Key::Escape ||
                        code == sf::Keyboard::Key::P) {
                        state = GameState::Playing;
                        clock.restart();
                    }
                } else if (state == GameState::GameOver) {
                    if (code == sf::Keyboard::Key::R ||
                        code == sf::Keyboard::Key::Enter) {
                        session.reset();
                        state = GameState::Playing;
                        clock.restart();
                    } else if (code == sf::Keyboard::Key::Escape) {
                        state = GameState::MainMenu;
                    }
                }
            }
        }

        if (state == GameState::Playing) {
            session.update(dt);
            if (session.isGameOver()) {
                state = GameState::GameOver;
            }
        }

        window.clear(sf::Color(20, 22, 30));
        renderer.render(window, session, state);
        window.display();
    }

    return 0;
}