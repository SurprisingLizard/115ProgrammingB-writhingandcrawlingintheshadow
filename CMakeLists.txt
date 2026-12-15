cmake_minimum_required(VERSION 3.24)

project(tetris LANGUAGES CXX)

find_package(SFML 3 CONFIG REQUIRED COMPONENTS Graphics Window System Network)

add_executable(tetris
    src/Board.cpp
    src/GameMode.cpp
    src/GameSession.cpp
    src/ItemManager.cpp
    src/NetworkManager.cpp
    src/Renderer.cpp
    src/Tetromino.cpp
    src/VersusNetwork.cpp
    src/main.cpp
)

target_compile_features(tetris PRIVATE cxx_std_17)
target_include_directories(tetris PRIVATE include)
target_link_libraries(tetris PRIVATE
    SFML::Graphics
    SFML::Window
    SFML::System
    SFML::Network
)
