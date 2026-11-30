set(module_name "qlcplus5")
set(mobile_io_plugins artnet ddp e131 loopback osc os2l vdjbridge)

set(TS_FILES
    qlcplus_ca_ES.ts
    qlcplus_de_DE.ts
    qlcplus_es_ES.ts
    qlcplus_fr_FR.ts
    qlcplus_it_IT.ts
    qlcplus_ja_JP.ts
    qlcplus_nl_NL.ts
    qlcplus_pl_PL.ts
    qlcplus_ru_RU.ts
    qlcplus_uk_UA.ts
)
qt_add_translation(QM_FILES ${TS_FILES})

set(QML_IMPORT_PATH ".")

set(SRC_FILES
    ../plugins/midi/src/common/midiprotocol.cpp
    ../plugins/interfaces/utils.h
    app.cpp app.h
    audioeditor.cpp audioeditor.h
    chasereditor.cpp chasereditor.h
    collectioneditor.cpp collectioneditor.h
    colorfilters.cpp colorfilters.h
    contextmanager.cpp contextmanager.h
    efxeditor.cpp efxeditor.h
    fixturebrowser.cpp fixturebrowser.h
    fixtureremapmanager.cpp fixtureremapmanager.h
    fixtureeditor/aliasedit.cpp fixtureeditor/aliasedit.h
    fixtureeditor/channeledit.cpp fixtureeditor/channeledit.h
    fixtureeditor/editorview.cpp fixtureeditor/editorview.h
    fixtureeditor/fixtureeditor.cpp fixtureeditor/fixtureeditor.h
    fixtureeditor/modeedit.cpp fixtureeditor/modeedit.h
    fixtureeditor/physicaledit.cpp fixtureeditor/physicaledit.h
    fixturegroupeditor.cpp fixturegroupeditor.h
    fixturemanager.cpp fixturemanager.h
    fixtureutils.cpp fixtureutils.h
    folderbrowser.cpp folderbrowser.h
    functioneditor.cpp functioneditor.h
    functionmanager.cpp functionmanager.h
    palettegenerator.cpp palettegenerator.h
    importmanager.cpp importmanager.h
    inputoutputmanager.cpp inputoutputmanager.h
    inputprofileeditor.cpp inputprofileeditor.h
    listmodel.cpp listmodel.h
    main.cpp
    mainview2d.cpp mainview2d.h
    mainview3d.cpp mainview3d.h
    mainviewdmx.cpp mainviewdmx.h
    modelselector.cpp modelselector.h
    palettemanager.cpp palettemanager.h
    previewcontext.cpp previewcontext.h
    rgbmatrixeditor.cpp rgbmatrixeditor.h
    huematrixeditor.cpp huematrixeditor.h
    sceneeditor.cpp sceneeditor.h
    scripteditor.cpp scripteditor.h
    showmanager.cpp showmanager.h
    showclipeditor.cpp showclipeditor.h
    showcommandrecorder.cpp showcommandrecorder.h
    showcontrolaction.cpp showcontrolaction.h
    showeventmodel.cpp showeventmodel.h
    simpledesk.cpp simpledesk.h
    tardis/networkmanager.cpp tardis/networkmanager.h
    tardis/networkpacketizer.cpp tardis/networkpacketizer.h
    tardis/simplecrypt.cpp tardis/simplecrypt.h
    tardis/tardis.cpp tardis/tardis.h
    treemodel.cpp treemodel.h
    treemodelitem.cpp treemodelitem.h
    uimanager.cpp uimanager.h
    vdjbridge.cpp vdjbridge.h
    vdjdatabasereader.cpp vdjdatabasereader.h
    performfsm.cpp performfsm.h
    djfsm.cpp djfsm.h
    showfactory.cpp showfactory.h
    audiobpmtag.cpp audiobpmtag.h
    djmanager.cpp djmanager.h
    edmanalysismanager.cpp edmanalysismanager.h
    edmanalysisprogress.cpp edmanalysisprogress.h
    edmanalysisreader.cpp edmanalysisreader.h
    edmsongposition.cpp edmsongposition.h
    edmanalysisqueue.cpp edmanalysisqueue.h
    edmstructure.cpp edmstructure.h
    edmstructuremapping.cpp edmstructuremapping.h
    songdirector.cpp songdirector.h
    songsections.cpp songsections.h
    djsetrecorder.cpp djsetrecorder.h
    videoeditor.cpp videoeditor.h
    videoprovider.cpp videoprovider.h
    waveformimageprovider.cpp waveformimageprovider.h
    virtualconsole/vcanimation.cpp virtualconsole/vcanimation.h
    virtualconsole/vcanimationpreset.cpp virtualconsole/vcanimationpreset.h
    virtualconsole/vcaudiotriggers.cpp virtualconsole/vcaudiotriggers.h
    virtualconsole/audiosparklineitem.cpp virtualconsole/audiosparklineitem.h
    virtualconsole/vcbutton.cpp virtualconsole/vcbutton.h
    virtualconsole/vcclock.cpp virtualconsole/vcclock.h
    virtualconsole/vccuelist.cpp virtualconsole/vccuelist.h
    virtualconsole/gridlayout.cpp virtualconsole/gridlayout.h
    virtualconsole/vcframe.cpp virtualconsole/vcframe.h
    virtualconsole/vclabel.cpp virtualconsole/vclabel.h
    virtualconsole/vcpage.cpp virtualconsole/vcpage.h
    virtualconsole/vcrecordpanel.cpp virtualconsole/vcrecordpanel.h
    virtualconsole/vcslider.cpp virtualconsole/vcslider.h
    virtualconsole/vcsoloframe.cpp virtualconsole/vcsoloframe.h
    virtualconsole/vcwidget.cpp virtualconsole/vcwidget.h
    virtualconsole/vcxypad.cpp virtualconsole/vcxypad.h
    virtualconsole/vcxypadpreset.cpp virtualconsole/vcxypadpreset.h
    virtualconsole/vcspeeddial.cpp virtualconsole/vcspeeddial.h
    virtualconsole/vcspeeddialpreset.cpp virtualconsole/vcspeeddialpreset.h
    virtualconsole/virtualconsole.cpp virtualconsole/virtualconsole.h
    virtualconsole/vclayoutadapter.cpp virtualconsole/vclayoutadapter.h
    virtualconsole/vcoutlinemodel.cpp virtualconsole/vcoutlinemodel.h
    virtualconsole/vceditor.cpp virtualconsole/vceditor.h
    flowconsole/flowconsole.cpp flowconsole/flowconsole.h
    stagewizard/stagewizard.cpp stagewizard/stagewizard.h
    stagewizard/stagewizard_placement.cpp
    stagewizard/stagewizard_functions.cpp
    stagewizard/stagewizard_colors.cpp
    stagewizard/stagewizard_vc.cpp
    stagewizard/stagewizard_controller.cpp
    fixturecontrols.cpp fixturecontrols.h
    pageplanner.cpp pageplanner.h
    pagebuilder.cpp pagebuilder.h
    consolepagecreator.cpp consolepagecreator.h
)

# fork: where the offline audio analysis tool lives in a source checkout
add_compile_definitions(EDM_ANALYSIS_TOOL_DIR="${CMAKE_SOURCE_DIR}/tools/edm-analysis")

# This is most of the Android deployment code
if(ANDROID)
    qt_add_executable(${module_name} ${SRC_FILES} ${QM_FILES})
    set_target_properties(${module_name} PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR "${ANDROID_PACKAGE_STAGING_DIR}"
        QT_ANDROID_APP_ICON "@drawable/ic_launcher"
        QT_ANDROID_PACKAGE_NAME "org.qlcplus.android"
        QT_ANDROID_VERSION_CODE 4               # Version code. Update at each release
        QT_ANDROID_VERSION_NAME "${APPVERSION}" # Version visible to users
        OUTPUT_NAME "QLC+"
    )

    # Copy overlay resources into build tree
    file(MAKE_DIRECTORY "${ANDROID_PACKAGE_STAGING_DIR}")
    file(COPY "${PROJECT_SOURCE_DIR}/platforms/android/" DESTINATION "${ANDROID_PACKAGE_STAGING_DIR}")

    qt_policy(SET QTP0002 NEW)
    list(APPEND mobile_io_plugins dmxusb hidplugin)
    add_dependencies(${module_name} ${mobile_io_plugins})
    foreach(plugin IN LISTS mobile_io_plugins)
        set_property(TARGET ${module_name} APPEND PROPERTY QT_ANDROID_EXTRA_LIBS "$<TARGET_FILE:${plugin}>")
    endforeach()

    # Copy the generated translations into the package assets
    add_custom_command(TARGET ${module_name} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${ANDROID_PACKAGE_STAGING_DIR}/${TRANSLATIONDIR}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${QM_FILES} "${ANDROID_PACKAGE_STAGING_DIR}/${TRANSLATIONDIR}"
        COMMENT "Copying translations to Android assets..."
    )
elseif(IOS)
    string(REGEX MATCH "^[0-9.]+" IOS_BUNDLE_VERSION "${APPVERSION}")

    # Apple Team ID (10 characters), pass it on the cmake command line
    set(IOS_DEVELOPMENT_TEAM "" CACHE STRING "Apple Developer Team ID")

    qt_add_executable(${module_name} MACOSX_BUNDLE ${SRC_FILES} ${QM_FILES})
    set_target_properties(${module_name} PROPERTIES
        MACOSX_BUNDLE_GUI_IDENTIFIER "org.qlcplus.ios"
        MACOSX_BUNDLE_BUNDLE_NAME "QLC+"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${IOS_BUNDLE_VERSION}"
        MACOSX_BUNDLE_BUNDLE_VERSION "1"   # iOS build number (CFBundleVersion). Increase at every release
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "org.qlcplus.ios"
        MACOSX_BUNDLE_INFO_PLIST "${PROJECT_SOURCE_DIR}/platforms/ios/Info.plist.in"
        XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME "AppIcon"
        XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Automatic"
        XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
    )
    if(IOS_DEVELOPMENT_TEAM)
        set_target_properties(${module_name} PROPERTIES
            XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${IOS_DEVELOPMENT_TEAM}")
    endif()

    # App icon
    set(IOS_ASSETS "${PROJECT_SOURCE_DIR}/platforms/ios/Assets.xcassets")
    target_sources(${module_name} PRIVATE "${IOS_ASSETS}")
    set_source_files_properties("${IOS_ASSETS}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)

    # Copy fixtures, RGB scripts, translations, etc. into the app bundle
    add_dependencies(${module_name} translations)
    add_custom_command(TARGET ${module_name} POST_BUILD
        COMMAND ${CMAKE_COMMAND}
            -DSOURCE_DIR=${PROJECT_SOURCE_DIR}
            -DBUNDLE_DIR=$<TARGET_BUNDLE_DIR:${module_name}>
            -P ${PROJECT_SOURCE_DIR}/platforms/ios/bundle-resources.cmake
        COMMENT "Copying QLC+ resources into the iOS app bundle..."
    )
else()
    add_executable(${module_name} WIN32 ${SRC_FILES} ${QM_FILES})
endif()

if(WIN32)
    target_sources(${module_name} PRIVATE qmlui.rc)
endif()

target_include_directories(${module_name} PRIVATE
    ../engine/audio/src
    ../engine/src
    ../mcp
    ../plugins/interfaces
    ../plugins/midi/src/common
    fixtureeditor
    tardis
    virtualconsole
    flowconsole
    stagewizard
)

target_compile_definitions(${module_name} PRIVATE
    NO_SSL
    USE_WEBSOCKET
)

# Workaround a nasty Debian/Ubuntu Qt3d packaging issue where
# a non existent path would break the cmake initialization
set(_qt6_3d_modules 3DCore 3DInput 3DLogic 3DQuick 3DQuickExtras 3DRender 3DExtras)
set(_qt6_3d_link "")
foreach(_m IN LISTS _qt6_3d_modules)
    list(APPEND _qt6_3d_link "Qt${QT_MAJOR_VERSION}::${_m}")
endforeach()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND QT_MAJOR_VERSION EQUAL 6 AND (NOT DEFINED ENV{QTDIR} OR "$ENV{QTDIR}" STREQUAL ""))
    set(_qt6_base "")
    get_target_property(_qt6_core_incs Qt6::Core INTERFACE_INCLUDE_DIRECTORIES)
    if(_qt6_core_incs AND NOT _qt6_core_incs MATCHES "-NOTFOUND$")
        foreach(inc IN LISTS _qt6_core_incs)
            if(inc MATCHES "/qt6$")
                set(_qt6_base "${inc}")
                break()
            elseif(inc MATCHES "/qt6/QtCore$")
                get_filename_component(_qt6_base "${inc}" DIRECTORY)
                break()
            endif()
        endforeach()
    endif()
    if(_qt6_base)
        target_include_directories(${module_name} PRIVATE
            ${_qt6_base}
        )
        foreach(_m IN LISTS _qt6_3d_modules)
            target_include_directories(${module_name} PRIVATE
                ${_qt6_base}/Qt${_m}
            )
        endforeach()
        function(_qt6_get_imported_location tgt outvar)
            set(_loc "")
            if(CMAKE_BUILD_TYPE)
                string(TOUPPER "${CMAKE_BUILD_TYPE}" _cfg)
                get_target_property(_loc "${tgt}" "IMPORTED_LOCATION_${_cfg}")
            endif()
            if(NOT _loc OR _loc MATCHES "-NOTFOUND$")
                get_target_property(_loc "${tgt}" "IMPORTED_LOCATION")
            endif()
            if(NOT _loc OR _loc MATCHES "-NOTFOUND$")
                foreach(_cfg IN ITEMS RELEASE RELWITHDEBINFO MINSIZEREL DEBUG)
                    get_target_property(_loc "${tgt}" "IMPORTED_LOCATION_${_cfg}")
                    if(_loc AND NOT _loc MATCHES "-NOTFOUND$")
                        break()
                    endif()
                endforeach()
            endif()
            if(_loc AND NOT _loc MATCHES "-NOTFOUND$")
                set(${outvar} "${_loc}" PARENT_SCOPE)
            else()
                set(${outvar} "" PARENT_SCOPE)
            endif()
        endfunction()
        set(_qt6_3d_link "")
        foreach(_m IN LISTS _qt6_3d_modules)
            set(_tgt "Qt6::${_m}")
            if(TARGET "${_tgt}")
                _qt6_get_imported_location("${_tgt}" _loc)
                if(_loc)
                    list(APPEND _qt6_3d_link "${_loc}")
                else()
                    list(APPEND _qt6_3d_link "${_tgt}")
                endif()
            endif()
        endforeach()
    endif()
endif()

target_link_libraries(${module_name} PRIVATE
    ${_qt6_3d_link}
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Multimedia
    Qt${QT_MAJOR_VERSION}::MultimediaWidgets
    Qt${QT_MAJOR_VERSION}::Network
    Qt${QT_MAJOR_VERSION}::PrintSupport
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::Svg
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::WebSockets
    qlcplusengine
    qlcpluswebaccess
)

if(ANDROID)
    target_link_libraries(${module_name} PRIVATE
        Qt${QT_MAJOR_VERSION}::Concurrent
        Qt${QT_MAJOR_VERSION}::OpenGL
        GLESv2
        log
        z
        c++_shared
    )
endif()

if(IOS)
    # I/O plugins are static on iOS. See Q_IMPORT_PLUGIN in main.cpp
    target_link_libraries(${module_name} PRIVATE ${mobile_io_plugins} midiplugin)

    # Qt Multimedia FFmpeg backend is static on iOS and needs the FFmpeg frameworks
    if(COMMAND qt_add_ios_ffmpeg_libraries)
        qt_add_ios_ffmpeg_libraries(${module_name})
    endif()
endif()

if(lupdate_only)
    target_sources(${module_name} PRIVATE
        qml/*.qml
        qml/fixturesfunctions/*.qml
        qml/inputoutput/*.qml
        qml/popup/*.qml
        qml/showmanager/*.qml
        qml/stagewizard/*.qml
        qml/virtualconsole/*.qml
    )
endif()

qt_add_resources(qlcplusqmlui_resource_files qmlui.qrc vceditor.qrc ../resources/icons/svg/svgicons.qrc ../resources/fonts/fonts.qrc)
target_sources(${module_name} PUBLIC
    ${qlcplusqmlui_resource_files}
)

if(APPLE)
    target_link_libraries(${module_name} PRIVATE "-framework CoreServices")
endif()

if(mcp_server)
    target_link_libraries(${module_name} PRIVATE qlcplusmcp)
    target_compile_definitions(${module_name} PRIVATE HAS_MCP_SERVER)
    target_include_directories(${module_name} PRIVATE ${CMAKE_SOURCE_DIR}/mcp)
endif()

install(TARGETS ${module_name} DESTINATION ${INSTALLROOT}/${BINDIR})

# fork: the app runs the analysis tool from EDM_ANALYSIS_TOOL_DIR, so install
# creates its .venv there and caches the models it downloads on first use
if(edm_analysis_setup)
    set(EDM_ANALYSIS_DIR "${CMAKE_SOURCE_DIR}/tools/edm-analysis")
    find_program(UV_EXECUTABLE uv HINTS /opt/homebrew/bin $ENV{HOME}/.local/bin /usr/local/bin)
    install(CODE "
        if(NOT EXISTS \"${UV_EXECUTABLE}\")
            message(FATAL_ERROR \"Audio analysis needs uv (https://docs.astral.sh/uv/), e.g. brew install uv. Reconfigure afterwards, or pass -Dedm_analysis_setup=OFF.\")
        endif()
        message(STATUS \"Setting up the audio analysis tool in ${EDM_ANALYSIS_DIR}\")
        execute_process(COMMAND \"${UV_EXECUTABLE}\" sync --frozen --project \"${EDM_ANALYSIS_DIR}\"
                        RESULT_VARIABLE edm_result)
        if(NOT edm_result EQUAL 0)
            message(FATAL_ERROR \"uv sync failed in ${EDM_ANALYSIS_DIR}\")
        endif()
        execute_process(COMMAND \"${EDM_ANALYSIS_DIR}/.venv/bin/edm-analysis\" setup
                        RESULT_VARIABLE edm_result)
        if(NOT edm_result EQUAL 0)
            message(FATAL_ERROR \"edm-analysis setup failed, see above\")
        endif()
    ")
endif()

if(NOT ANDROID AND NOT IOS)
    add_subdirectory(test)
endif()
