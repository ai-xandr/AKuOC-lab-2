cmake_minimum_required(VERSION 3.10)
project(AKuOS_lab_2 LANGUAGES CXX)

add_executable(server src/server.cpp)
add_executable(client src/client.cpp)
target_compile_features(server PRIVATE cxx_std_17)
target_compile_features(client PRIVATE cxx_std_17)
