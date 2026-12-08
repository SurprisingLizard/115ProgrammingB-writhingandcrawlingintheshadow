#include "Renderer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <iterator>
#include <string>

namespace Tetris {
namespace {

void drawText(sf::RenderWindow& window, const sf::Font& font,
              const sf::String& value, sf::Vector2f position,
              unsigned int size, sf::Color color) {
    sf::Text text(font, value, size);
    text.setPosition(position);
    text.setFillColor(color);
    window.draw(text);
}

void drawCenteredText(sf::RenderWindow& window, const sf::Font& font,
                      const sf::String& value, sf::Vector2f center,
                      unsigned int size, sf::Color color) {
    sf::Text text(font, value, size);
    const sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin({
        bounds.position.x + bounds.size.x * 0.5f,
        bounds.position.y + bounds.size.y * 0.5f
    });
    text.setPosition(center);
    text.setFillColor(color);
    window.draw(text);
}

sf::Vector2f windowCenter(const sf::RenderWindow& window) {
    return window.getView().getCenter();
}

sf::Vector2f viewTopLeft(const sf::View& view) {
    const sf::Vector2f size = view.getSize();
    const sf::Vector2f center = view.getCenter();
    return {center.x - size.x * 0.5f, center.y - size.y * 0.5f};
}

void drawBackdrop(sf::RenderWindow& window, sf::Color color) {
    const sf::View& view = window.getView();
    sf::RectangleShape backdrop(view.getSize());
    backdrop.setPosition(viewTopLeft(view));
    backdrop.setFillColor(color);
    window.draw(backdrop);
}

void drawDimmer(sf::RenderWindow& window) {
    sf::RectangleShape overlay(window.getView().getSize());
    overlay.setPosition(viewTopLeft(window.getView()));
    overlay.setFillColor(sf::Color(0, 0, 0, 185));
    window.draw(overlay);
}

std::string formatSeconds(float seconds) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.1fs", std::max(0.0f, seconds));
    return buffer;
}

int ceilSeconds(float seconds) {
    return seconds > 0.0f ? static_cast<int>(std::ceil(seconds)) : 0;
}

} // namespace

Renderer::Renderer(const std::string& fontPath) {
    m_fontLoaded = m_font.openFromFile(fontPath);
    if (!m_fontLoaded) {
        std::cerr << "[Warning] Font not loaded: " << fontPath << '\n';
    }
}

void Renderer::render(sf::RenderWindow& window, const GameSession& session, GameState state,
                      GameModeType selectedMode) {
    if (state == GameState::MainMenu) {
        drawMainMenu(window);
        return;
    }
    if (state == GameState::ModeSelect) {
        drawModeSelect(window, selectedMode);
        return;
    }

    drawBoard(window, session.getBoard());
    drawTetromino(window, session.getGhostPiece(), true);
    drawTetromino(window, session.getCurrentPiece(), false);
    drawHUD(window, session);

    if (state == GameState::Paused) {
        drawPauseOverlay(window);
    } else if (state == GameState::GameOver) {
        drawGameOverOverlay(window, session);
    }
}

void Renderer::drawBoard(sf::RenderWindow& window, const Board& board) {
    const float boardPixelWidth = static_cast<float>(BOARD_WIDTH * CELL_SIZE);
    const float boardPixelHeight = static_cast<float>(VISIBLE_HEIGHT * CELL_SIZE);

    sf::RectangleShape background({boardPixelWidth, boardPixelHeight});
    background.setPosition({BOARD_OFFSET_X, BOARD_OFFSET_Y});
    background.setFillColor(sf::Color(15, 15, 22));
    background.setOutlineThickness(2.0f);
    background.setOutlineColor(sf::Color(100, 100, 120));
    window.draw(background);

    const sf::Color gridColor(43, 45, 57);
    for (int x = 1; x < BOARD_WIDTH; ++x) {
        sf::RectangleShape line({1.0f, boardPixelHeight});
        line.setPosition({
            BOARD_OFFSET_X + static_cast<float>(x * CELL_SIZE),
            BOARD_OFFSET_Y
        });
        line.setFillColor(gridColor);
        window.draw(line);
    }
    for (int y = 1; y < VISIBLE_HEIGHT; ++y) {
        sf::RectangleShape line({boardPixelWidth, 1.0f});
        line.setPosition({
            BOARD_OFFSET_X,
            BOARD_OFFSET_Y + static_cast<float>(y * CELL_SIZE)
        });
        line.setFillColor(gridColor);
        window.draw(line);
    }

    for (int y = BUFFER_HEIGHT; y < TOTAL_HEIGHT; ++y) {
        for (int x = 0; x < BOARD_WIDTH; ++x) {
            const Cell cell = board.getCell(x, y);
            if (!cell.isOccupied()) {
                continue;
            }

            drawCell(
                window,
                BOARD_OFFSET_X + static_cast<float>(x * CELL_SIZE),
                BOARD_OFFSET_Y + static_cast<float>((y - BUFFER_HEIGHT) * CELL_SIZE),
                getColorByType(cell.type)
            );
        }
    }
}

void Renderer::drawTetromino(sf::RenderWindow& window, const Tetromino& piece, bool isGhost) {
    if (piece.getType() == TetrominoType::None) {
        return;
    }

    const sf::Color color = getColorByType(piece.getType());
    for (const Point& block : piece.getWorldBlocks()) {
        if (block.x < 0 || block.x >= BOARD_WIDTH ||
            block.y < BUFFER_HEIGHT || block.y >= TOTAL_HEIGHT) {
            continue;
        }

        drawCell(
            window,
            BOARD_OFFSET_X + static_cast<float>(block.x * CELL_SIZE),
            BOARD_OFFSET_Y + static_cast<float>((block.y - BUFFER_HEIGHT) * CELL_SIZE),
            color,
            isGhost
        );
    }
}

void Renderer::drawHUD(sf::RenderWindow& window, const GameSession& session) {
    constexpr float hudOffsetX =
        BOARD_OFFSET_X + static_cast<float>(BOARD_WIDTH * CELL_SIZE) + 22.0f;
    drawPiecePreview(window, session.getNextType(), "NEXT", hudOffsetX, 82.0f);
    drawPiecePreview(window, session.getHoldType(), "HOLD [C]", 26.0f, 82.0f);

    if (!m_fontLoaded) {
        return;
    }

    const sf::Color labelColor(150, 158, 177);
    const sf::Color valueColor(238, 241, 250);
    drawText(window, m_font, "SCORE", {hudOffsetX, 224.0f}, 15, labelColor);
    drawText(window, m_font, std::to_string(session.getScore()),
             {hudOffsetX, 246.0f}, 27, valueColor);
    drawText(window, m_font, "LEVEL", {hudOffsetX, 298.0f}, 15, labelColor);
    drawText(window, m_font, std::to_string(session.getLevel()),
             {hudOffsetX, 320.0f}, 25, valueColor);
    drawText(window, m_font, "LINES", {hudOffsetX, 365.0f}, 15, labelColor);
    drawText(window, m_font, std::to_string(session.getLinesCleared()),
             {hudOffsetX, 387.0f}, 25, valueColor);

    std::string modeInfo = session.getModeName();
    if (session.getModeType() == GameModeType::Sprint) {
        modeInfo = "LINES " + std::to_string(session.getLinesCleared()) + " / " +
                   std::to_string(session.getTargetLines()) + "  " +
                   formatSeconds(session.getElapsedTime());
    } else if (session.getModeType() == GameModeType::Ultra) {
        modeInfo = "TIME LEFT " +
                   std::to_string(ceilSeconds(session.getTimeRemaining())) + "s";
    }
    drawText(window, m_font, modeInfo, {hudOffsetX, 423.0f}, 13, sf::Color(120, 220, 225));

    drawText(window, m_font, "CONTROLS", {hudOffsetX, 451.0f}, 15, labelColor);
    drawText(window, m_font, "Move: Left / Right", {hudOffsetX, 476.0f}, 13, valueColor);
    drawText(window, m_font, "Soft drop: Down", {hudOffsetX, 498.0f}, 13, valueColor);
    drawText(window, m_font, "Hard drop: Space", {hudOffsetX, 520.0f}, 13, valueColor);
    drawText(window, m_font, "Rotate: Up / Z", {hudOffsetX, 542.0f}, 13, valueColor);
    drawText(window, m_font, "Pause: P", {hudOffsetX, 564.0f}, 13, valueColor);
    drawText(window, m_font, "Hold: C", {hudOffsetX, 586.0f}, 13, valueColor);
    if (session.isItemEnabled()) {
        drawText(window, m_font, "Use item: E", {hudOffsetX, 608.0f}, 13, valueColor);
    }

    if (session.isItemEnabled()) {
        constexpr float slotX = 26.0f;
        constexpr float slotY = 232.0f;
        drawText(window, m_font, "ITEMS [E]", {slotX, slotY}, 17, labelColor);
        const auto& inventory = session.getItemManager().getInventory();
        for (std::size_t slot = 0; slot < ItemManager::MAX_SLOTS; ++slot) {
            const float y = slotY + 28.0f + static_cast<float>(slot) * 46.0f;
            sf::RectangleShape itemSlot({188.0f, 38.0f});
            itemSlot.setPosition({slotX, y});
            itemSlot.setFillColor(slot == 0 ? sf::Color(38, 48, 62) : sf::Color(19, 20, 29));
            itemSlot.setOutlineThickness(1.0f);
            itemSlot.setOutlineColor(slot == 0 ? sf::Color(0, 210, 220) : sf::Color(76, 80, 99));
            window.draw(itemSlot);

            if (slot < inventory.size()) {
                drawText(window, m_font, ItemManager::getItemName(inventory[slot]),
                         {slotX + 9.0f, y + 9.0f}, 13, valueColor);
            } else {
                drawText(window, m_font, "--", {slotX + 9.0f, y + 9.0f}, 13, labelColor);
            }
        }

        const ItemManager& items = session.getItemManager();
        const int slowSeconds = ceilSeconds(items.getSlowRemaining());
        const int boostSeconds = ceilSeconds(items.getBoostRemaining());
        if (slowSeconds > 0) {
            drawText(window, m_font, "Slow gravity: " + std::to_string(slowSeconds) + "s",
                     {slotX, 426.0f}, 13, valueColor);
        }
        if (boostSeconds > 0) {
            drawText(window, m_font, "2x score: " + std::to_string(boostSeconds) + "s",
                     {slotX, 448.0f}, 13, valueColor);
        }
    }
}

void Renderer::drawPiecePreview(sf::RenderWindow& window, TetrominoType type,
                                const sf::String& label, float offsetX, float boxTop) {
    constexpr float boxWidth = 188.0f;
    constexpr float boxHeight = 120.0f;

    if (m_fontLoaded) {
        drawText(window, m_font, label, {offsetX, boxTop - 27.0f}, 19, sf::Color(200, 205, 220));
    }
    
    sf::RectangleShape frame({boxWidth, boxHeight});
    frame.setPosition({offsetX, boxTop});
    frame.setFillColor(sf::Color(19, 20, 29));
    frame.setOutlineThickness(1.0f);
    frame.setOutlineColor(sf::Color(76, 80, 99));
    window.draw(frame);

    if (type == TetrominoType::None) {
        return;
    }

    const auto offsets = Tetromino::getShapeOffsets(type, 0);
    int minX = offsets[0].x;
    int maxX = offsets[0].x;
    int minY = offsets[0].y;
    int maxY = offsets[0].y;
    for (const Point& offset : offsets) {
        minX = std::min(minX, offset.x);
        maxX = std::max(maxX, offset.x);
        minY = std::min(minY, offset.y);
        maxY = std::max(maxY, offset.y);
    }

    constexpr float tileSize = 20.0f;
    const float shapeWidth = static_cast<float>(maxX - minX + 1) * tileSize;
    const float shapeHeight = static_cast<float>(maxY - minY + 1) * tileSize;
    const float startX = offsetX + (boxWidth - shapeWidth) * 0.5f -
                         static_cast<float>(minX) * tileSize;
    const float startY = boxTop + (boxHeight - shapeHeight) * 0.5f -
                         static_cast<float>(minY) * tileSize;
    const sf::Color color = getColorByType(type);

    for (const Point& offset : offsets) {
        sf::RectangleShape block({tileSize - 2.0f, tileSize - 2.0f});
        block.setPosition({
            startX + static_cast<float>(offset.x) * tileSize + 1.0f,
            startY + static_cast<float>(offset.y) * tileSize + 1.0f
        });
        block.setFillColor(color);
        window.draw(block);
    }
}

void Renderer::drawMainMenu(sf::RenderWindow& window) {
    drawBackdrop(window, sf::Color(12, 14, 22));

    const sf::Vector2f center = windowCenter(window);
    sf::RectangleShape accent({8.0f, 144.0f});
    accent.setPosition({center.x - 190.0f, center.y - 72.0f});
    accent.setFillColor(sf::Color(0, 210, 220));
    window.draw(accent);

    if (!m_fontLoaded) {
        return;
    }

    drawCenteredText(window, m_font, "TETRIS",
                     {center.x, center.y - 34.0f}, 56, sf::Color(240, 244, 255));
    drawCenteredText(window, m_font, "Press ENTER to Choose a Mode",
                     {center.x, center.y + 48.0f}, 22, sf::Color(170, 182, 203));
}

void Renderer::drawModeSelect(sf::RenderWindow& window, GameModeType selectedMode) {
    drawBackdrop(window, sf::Color(12, 14, 22));

    if (!m_fontLoaded) {
        return;
    }

    constexpr GameModeType modes[] = {
        GameModeType::Marathon,
        GameModeType::Sprint,
        GameModeType::Ultra,
        GameModeType::ItemSurvival
    };
    constexpr const char* names[] = {
        "Marathon - Endless",
        "Sprint - Clear 40 Lines",
        "Ultra - 2 Minute Score",
        "Item Survival"
    };
    const sf::Vector2f center = windowCenter(window);
    drawCenteredText(window, m_font, "SELECT MODE",
                     {center.x, center.y - 150.0f}, 38, sf::Color(240, 244, 255));

    for (std::size_t i = 0; i < std::size(modes); ++i) {
        const bool selected = modes[i] == selectedMode;
        sf::RectangleShape option({440.0f, 58.0f});
        option.setOrigin({220.0f, 29.0f});
        option.setPosition({center.x, center.y - 70.0f + static_cast<float>(i) * 76.0f});
        option.setFillColor(selected ? sf::Color(34, 52, 65) : sf::Color(19, 20, 29));
        option.setOutlineThickness(selected ? 2.0f : 1.0f);
        option.setOutlineColor(selected ? sf::Color(0, 210, 220) : sf::Color(76, 80, 99));
        window.draw(option);
        drawCenteredText(window, m_font, names[i],
                         {center.x, center.y - 70.0f + static_cast<float>(i) * 76.0f},
                         20, selected ? sf::Color(0, 230, 235) : sf::Color(220, 225, 238));
    }

    drawCenteredText(window, m_font, "UP / DOWN: Select     ENTER: Start     ESC: Back",
                     {center.x, center.y + 250.0f}, 16, sf::Color(170, 182, 203));
}

void Renderer::drawPauseOverlay(sf::RenderWindow& window) {
    drawDimmer(window);
    if (!m_fontLoaded) {
        return;
    }

    const sf::Vector2f center = windowCenter(window);
    drawCenteredText(window, m_font, "PAUSED",
                     {center.x, center.y - 28.0f}, 44, sf::Color::White);
    drawCenteredText(window, m_font, "Press P or ESC to resume",
                     {center.x, center.y + 24.0f}, 18, sf::Color(205, 210, 222));
    drawCenteredText(window, m_font, "Press M for Mode Select",
                     {center.x, center.y + 54.0f}, 16, sf::Color(170, 182, 203));
}

void Renderer::drawGameOverOverlay(sf::RenderWindow& window, const GameSession& session) {
    drawDimmer(window);
    if (!m_fontLoaded) {
        return;
    }

    const sf::Vector2f center = windowCenter(window);
    const char* result = session.isVictory()
        ? (session.getModeType() == GameModeType::Ultra ? "TIME UP" : "VICTORY")
        : "GAME OVER";
    drawCenteredText(window, m_font, result,
                     {center.x, center.y - 62.0f}, 42,
                     session.isVictory() ? sf::Color(110, 235, 160)
                                         : sf::Color(255, 110, 110));
    drawCenteredText(window, m_font, "Score: " + std::to_string(session.getScore()),
                     {center.x, center.y - 18.0f}, 21, sf::Color::White);
    drawCenteredText(window, m_font, "Lines: " + std::to_string(session.getLinesCleared()) +
                     "    Time: " + formatSeconds(session.getElapsedTime()),
                     {center.x, center.y + 20.0f}, 18, sf::Color(205, 210, 222));
    drawCenteredText(window, m_font, "ENTER / R: Restart     ESC: Menu",
                     {center.x, center.y + 62.0f}, 17, sf::Color(205, 210, 222));
}

void Renderer::drawCell(sf::RenderWindow& window, float pixelX, float pixelY,
                        sf::Color color, bool isGhost) {
    sf::RectangleShape rect({
        static_cast<float>(CELL_SIZE) - 2.0f,
        static_cast<float>(CELL_SIZE) - 2.0f
    });
    rect.setPosition({pixelX + 1.0f, pixelY + 1.0f});

    if (isGhost) {
        rect.setFillColor(sf::Color(color.r, color.g, color.b, 50));
        rect.setOutlineThickness(1.5f);
        rect.setOutlineColor(sf::Color(color.r, color.g, color.b, 180));
    } else {
        rect.setFillColor(color);
    }
    window.draw(rect);
}

sf::Color Renderer::getColorByType(TetrominoType type) {
    switch (type) {
        case TetrominoType::I:       return sf::Color(0, 240, 240);
        case TetrominoType::O:       return sf::Color(240, 240, 0);
        case TetrominoType::T:       return sf::Color(160, 0, 240);
        case TetrominoType::S:       return sf::Color(0, 240, 0);
        case TetrominoType::Z:       return sf::Color(240, 0, 0);
        case TetrominoType::J:       return sf::Color(0, 0, 240);
        case TetrominoType::L:       return sf::Color(240, 160, 0);
        case TetrominoType::Garbage: return sf::Color(120, 120, 120);
        default:                     return sf::Color::Transparent;
    }
}

} // namespace Tetris
