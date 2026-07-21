cmake_minimum_required(VERSION 3.16)
project(kalman_analyzer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(CURL REQUIRED)

add_executable(kalman_analyzer
    src/main.cpp
    src/http.cpp
    src/fetch.cpp
    src/kalman.cpp
    src/smooth.cpp
    src/report.cpp
    src/util.cpp
)

target_include_directories(kalman_analyzer PRIVATE include third_party)
target_link_libraries(kalman_analyzer PRIVATE CURL::libcurl)
