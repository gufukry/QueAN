cmake_minimum_required(VERSION 3.22.1)

project(titan_kernel_pty)

add_library(pty_session SHARED pty_session.cpp)

target_link_libraries(pty_session log)

