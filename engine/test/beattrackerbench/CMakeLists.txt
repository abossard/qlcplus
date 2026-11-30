# Console application (no WIN32 flag): the comparison table goes to stdout
add_executable(beattrackerbench
    beattrackerbench.cpp
)
target_include_directories(beattrackerbench PRIVATE
    ../../../plugins/interfaces
    ../../audio/src
    ../../src
)

target_link_libraries(beattrackerbench PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    qlcplusengine
)
if(NOT WIN32)
    target_link_libraries(beattrackerbench PRIVATE qlcplusaudio)
endif()
