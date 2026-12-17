cmake_minimum_required(VERSION 4.1)
project(Game_Hub LANGUAGES CXX)

set(CMAKE_C++_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

add_executable(gameHub 
    src/main.cpp
    src/XO_Game.cpp
    src/Memory_Game.cpp
    src/numerical.cpp
    src/Tictac5_Game.cpp
    src/Word_Game.cpp
    "src/Misere Game.cpp"
    "src/Diamond Game.cpp"
    "src/Infinity Game.cpp"
    src/FourByFour.cpp
    src/pyramids.cpp
    src/sus.cpp
    src/four_in_a_row.cpp
)