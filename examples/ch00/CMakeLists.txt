cmake_minimum_required(VERSION 3.24)
project(field_ledger LANGUAGES C)

add_executable(ledger examples/main.c)
set_target_properties(ledger PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)
