cmake_minimum_required(VERSION 3.20)
project(rpc_uart_rtos C)
set(CMAKE_C_STANDARD 11)
option(BUILD_POSIX "Build POSIX simulation (macOS/Linux)" ON)

add_library(rpc_uart
    src/crc16.c
    src/uart_hal_posix.c
    src/rpc_dl.c
    src/rpc_transport.c
    src/rpc_app.c
    src/os_posix.c
    src/os_freertos.c
)

target_include_directories(rpc_uart PUBLIC include config)

if(BUILD_POSIX)
  find_package(Threads REQUIRED)
  target_compile_definitions(rpc_uart PUBLIC RPC_USE_POSIX=1)
  target_link_libraries(rpc_uart PUBLIC Threads::Threads)
endif()

add_executable(rpc_demo src/main_demo.c)
set_target_properties(rpc_demo PROPERTIES OUTPUT_NAME rpc_demo)

if(BUILD_POSIX)
  target_compile_definitions(rpc_demo PUBLIC RPC_USE_POSIX=1)
  target_link_libraries(rpc_demo PRIVATE rpc_uart Threads::Threads)
else()
  target_link_libraries(rpc_demo PRIVATE rpc_uart)
endif()
