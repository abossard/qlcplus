add_library(ddp_test_core STATIC
    ../../interfaces/qlcioplugin.cpp ../../interfaces/qlcioplugin.h
    ../configureddp.cpp ../configureddp.h ../configureddp.ui
    ../ddpcontroller.cpp ../ddpcontroller.h
    ../ddppacketizer.cpp ../ddppacketizer.h
    ../ddpplugin.cpp ../ddpplugin.h
)
target_include_directories(ddp_test_core PUBLIC
    ../../interfaces
    ..
)
target_link_libraries(ddp_test_core PUBLIC
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Network
    Qt${QT_MAJOR_VERSION}::Widgets
)

add_executable(ddp_partial_test
    ddp_partial_test.cpp ddp_partial_test.h
)
target_include_directories(ddp_partial_test PRIVATE
    ../../interfaces
    ..
)
target_link_libraries(ddp_partial_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Network
    Qt${QT_MAJOR_VERSION}::Test
    ddp_test_core
)

add_executable(ddp-race-test ddp_race_test.cpp ddp_race_test.h)
target_include_directories(ddp-race-test PRIVATE
    ../../interfaces .. ../../../engine/src
)
target_link_libraries(ddp-race-test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Network
    Qt${QT_MAJOR_VERSION}::Test
    qlcplusengine
    ddp_test_core
)

add_executable(ddp_mutex_bench
    mutex_bench.cpp
)
target_include_directories(ddp_mutex_bench PRIVATE ../../interfaces ..)
target_link_libraries(ddp_mutex_bench PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Network
    ddp_test_core
)

# Microbench: isolate packet-build cost (no socket).
add_executable(ddp_packetizer_bench packetizer_bench.cpp)
target_link_libraries(ddp_packetizer_bench PRIVATE Qt${QT_MAJOR_VERSION}::Core)

if(NOT WIN32)
    # Microbench: full send loop incl. writeDatagram on loopback.
    add_executable(ddp_wire_bench wire_bench.cpp)
    target_link_libraries(ddp_wire_bench PRIVATE
        Qt${QT_MAJOR_VERSION}::Core
        Qt${QT_MAJOR_VERSION}::Network
    )
endif()
