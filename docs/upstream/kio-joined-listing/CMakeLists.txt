cmake_minimum_required(VERSION 3.25)
project(kio-joined-listing LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Test)
find_package(KF6KIO REQUIRED)

add_executable(joinedlisting joinedlisting.cpp)
target_link_libraries(joinedlisting Qt6::Core Qt6::Test KF6::KIOCore)
