cmake_minimum_required(VERSION 3.24)
project(field_ledger LANGUAGES C)

add_library(ui_core STATIC src/app.c)
target_include_directories(ui_core PUBLIC src)

add_executable(ledger examples/main.c)
target_link_libraries(ledger PRIVATE ui_core)

set_target_properties(ui_core ledger PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)
