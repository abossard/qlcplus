add_executable(aubio_smoke_test aubio_smoke_test.cpp)
target_link_libraries(aubio_smoke_test PRIVATE qlcplusaubio)

add_executable(osc_audio_source_test osc_audio_source_test.cpp)
target_link_libraries(osc_audio_source_test PRIVATE
    qlcplusengine
    Qt${QT_MAJOR_VERSION}::Test
    Qt${QT_MAJOR_VERSION}::Network
)
if(NOT WIN32)
    target_link_libraries(osc_audio_source_test PRIVATE qlcplusaudio)
endif()
target_include_directories(osc_audio_source_test PRIVATE
    ${CMAKE_SOURCE_DIR}/engine/audio/src
    ${CMAKE_SOURCE_DIR}/engine/src
)

add_executable(audiorenderer_test
    audiorenderer_test.cpp audiorenderer_test.h
)
target_link_libraries(audiorenderer_test PRIVATE
    qlcplusengine
    Qt${QT_MAJOR_VERSION}::Test
)
if(NOT WIN32)
    target_link_libraries(audiorenderer_test PRIVATE qlcplusaudio)
endif()
target_include_directories(audiorenderer_test PRIVATE
    ${CMAKE_SOURCE_DIR}/engine/audio/src
)
add_test(NAME audiorenderer_test COMMAND audiorenderer_test)
