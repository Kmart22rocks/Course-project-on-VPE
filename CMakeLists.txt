cmake_minimum_required(VERSION 3.16)
project(HotelSystem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network Test)

add_executable(HotelServer main_server.cpp server.h)
target_link_libraries(HotelServer PRIVATE Qt6::Core Qt6::Network)

add_executable(HotelServer main_server.cpp server.h)
target_link_libraries(HotelServer PRIVATE Qt6::Core Qt6::Network)

add_executable(HotelClient
        main_client.cpp
        mainwindow.cpp mainwindow.h
        logic.cpp logic.h
        network.cpp network.h
)
target_link_libraries(HotelClient PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Network)

enable_testing()
add_executable(HotelTests test_logic.cpp logic.cpp logic.h)
target_link_libraries(HotelTests PRIVATE Qt6::Core Qt6::Test)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(HotelTests PRIVATE --coverage -O0 -g)
    target_link_options(HotelTests PRIVATE --coverage)
endif()

add_test(NAME LogicTest COMMAND HotelTests)