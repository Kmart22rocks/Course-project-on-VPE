cmake_minimum_required(VERSION 3.16)
project(HotelSystem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network Test)

set(LOGIC_FILES logic/logic.cpp logic/logic.h)

add_executable(HotelServer server/main.cpp server/server.h)
target_link_libraries(HotelServer PRIVATE Qt6::Core Qt6::Network)

add_executable(HotelClient
        client/main.cpp
        client/mainwindow.cpp client/mainwindow.h
        client/network.cpp client/network.h
        ${LOGIC_FILES})
target_include_directories(HotelClient PRIVATE client logic)
target_link_libraries(HotelClient PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Network)

enable_testing()
add_executable(HotelTests tests/test_logic.cpp ${LOGIC_FILES})
target_include_directories(HotelTests PRIVATE logic)
target_link_libraries(HotelTests PRIVATE Qt6::Core Qt6::Test)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(HotelTests PRIVATE --coverage -O0 -g)
    target_link_options(HotelTests PRIVATE --coverage)
endif()
add_test(NAME LogicTest COMMAND HotelTests)