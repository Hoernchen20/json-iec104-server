# The core modules are built against tests/config/server_config.h, so the
# tests do not depend on the server_config.h of the application.
add_server_core(server_core_test ${CMAKE_CURRENT_SOURCE_DIR}/config)

add_library(test_support STATIC test_support.c)
target_compile_options(test_support PRIVATE ${SERVER_COMPILE_OPTIONS})
target_link_libraries(test_support PUBLIC server_core_test)
target_include_directories(test_support PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

set(UNIT_TESTS
    test_asdu_batch
    test_clock_sync
    test_commands
    test_connection
    test_convert
    test_cp56time
    test_datamodel
    test_iec_server
    test_integrated_totals
    test_interrogation
    test_json_input
    test_monitoring
    test_output
)

foreach(test ${UNIT_TESTS})
    add_executable(${test} ${test}.c)
    target_compile_options(${test} PRIVATE ${SERVER_COMPILE_OPTIONS})
    target_link_libraries(${test} PRIVATE test_support m)
    add_test(NAME ${test} COMMAND ${test})
endforeach()
