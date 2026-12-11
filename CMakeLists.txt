cmake_minimum_required(VERSION 4.1)
#app version will be auto-deployed to app
if(NOT DEFINED OVRAS_VERSION)
    set(OVRAS_VERSION 6.2.4)
endif()

project(AdvancedSettings VERSION ${OVRAS_VERSION} LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_VS_INCLUDE_INSTALL_TO_DEFAULT_BUILD 1)


find_package(Qt6 REQUIRED COMPONENTS Gui Multimedia Qml Quick WebSockets Widgets QuickControls2 Svg GuiPrivate LinguistTools)
find_package(Vulkan REQUIRED)

# I18N_TRANSLATED_LANGUAGES must match the languageModel in src/res/qml/common/mainwidget.qml
qt_standard_project_setup(REQUIRES 6.8
    I18N_SOURCE_LANGUAGE en
    I18N_TRANSLATED_LANGUAGES ja zh_TW zh_CN fr ru es
)

qt6_policy(SET QTP0001 NEW)
qt6_policy(SET QTP0004 NEW)


list(APPEND QML_IMPORT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/src/res/qml")
message(STATUS "QML_IMPORT_PATH ${QML_IMPORT_PATH}")


# ability to just put .qrc files into the source list
#set(CMAKE_AUTORCC ON)


set(SRCS
    src/alarm_clock/vr_alarm.cpp
    src/keyboard_input/input_parser.cpp
    src/keyboard_input/keyboard_input.cpp
    src/main.cpp
    src/openvr/ivrinput.cpp
    src/openvr/lh_console_util.cpp
    src/openvr/openvr_init.cpp
    src/openvr/ovr_application_wrapper.cpp
    src/openvr/ovr_overlay_wrapper.cpp
    src/openvr/ovr_paths_wrapper.cpp
    src/openvr/ovr_settings_wrapper.cpp
    src/openvr/ovr_system_wrapper.cpp
    src/overlaycontroller.cpp
    src/settings/settings.cpp
    src/settings/settings_object.cpp
    src/tabcontrollers/AudioTabController.cpp
    src/tabcontrollers/ChaperoneTabController.cpp
    src/tabcontrollers/FixFloorTabController.cpp
    src/tabcontrollers/MoveCenterTabController.cpp
    src/tabcontrollers/RotationTabController.cpp
    src/tabcontrollers/SettingsTabController.cpp
    src/tabcontrollers/StatisticsTabController.cpp
    src/tabcontrollers/SteamVRTabController.cpp
    src/tabcontrollers/UtilitiesTabController.cpp
    src/tabcontrollers/VideoTabController.cpp
    src/utils/ChaperoneUtils.cpp
    src/utils/crash_handler.cpp
    src/utils/FrameRateUtils.cpp
    src/utils/ImageUtils.cpp
    src/utils/paths.cpp
    src/utils/setup.cpp
    src/utils/sound_player.cpp
    src/utils/translations.cpp
    src/utils/update_rate.cpp
)

set(HEADERS
    src/alarm_clock/vr_alarm.h
    src/application_strings.h
    src/keyboard_input/input_parser.h
    src/keyboard_input/keyboard_input.h
    #TODO, check if we need this
    #src/keyboard_input/keyboard_sender.h
    src/openvr/ivr_chaperone_internal.h
    src/openvr/ivr_mailbox.h
    src/openvr/ivrinput.h
    src/openvr/ivrinput_action.h
    src/openvr/ivrinput_input_source.h
    src/openvr/ivrinput_manifest.h
    src/openvr/lh_console_util.h
    src/openvr/openvr_init.h
    src/openvr/ovr_application_wrapper.h
    src/openvr/ovr_overlay_wrapper.h
    src/openvr/ovr_paths_wrapper.h
    src/openvr/ovr_settings_wrapper.h
    src/openvr/ovr_system_wrapper.h
    src/overlaycontroller.h
    src/settings/settings.h
    src/settings/settings_object.h
    src/settings/internal/bool_setting_value.h
    src/settings/internal/double_setting_value.h
    src/settings/internal/setting_value.h
    src/settings/internal/settings_controller.h
    src/settings/internal/settings_object_data.h
    src/settings/internal/specific_setting_value.h
    src/tabcontrollers/AudioTabController.h
    src/tabcontrollers/ChaperoneTabController.h
    src/tabcontrollers/FixFloorTabController.h
    src/tabcontrollers/MoveCenterTabController.h
    src/tabcontrollers/RotationTabController.h
    src/tabcontrollers/SettingsTabController.h
    src/tabcontrollers/StatisticsTabController.h
    src/tabcontrollers/SteamVRTabController.h
    src/tabcontrollers/UtilitiesTabController.h
    src/tabcontrollers/VideoTabController.h
    src/utils/ChaperoneUtils.h
    src/utils/crash_handler.h
    src/utils/FrameRateUtils.h
    src/utils/ImageUtils.h
    src/utils/paths.h
    src/utils/setup.h
    src/utils/sound_player.h
    src/utils/translations.h
    src/utils/update_rate.h
    src/utils/Matrix.h
    src/quaternion/quaternion.h
    )

set(QML_FILERC
    src/res/qml/utilities_page/keyboard_utils/KeyboardGroupBox.qml
    src/res/qml/utilities_page/media_keys/MediaControllerKeys.qml
    src/res/qml/utilities_page/media_keys/MediaButton.qml
    src/res/qml/utilities_page/misc/MiscBox.qml
    src/res/qml/utilities_page/alarm_clock/AlarmGroupBox.qml
    src/res/qml/utilities_page/UtilitiesPage.qml
    src/res/qml/motion_page/space_drag/SpaceDragGroupBox.qml
    src/res/qml/motion_page/height_toggle/HeightToggleGroupBox.qml
    src/res/qml/motion_page/gravity/GravityGroupBox.qml
    src/res/qml/motion_page/MotionPage.qml
    src/res/qml/orient_page/space_orient/SpaceOrientGroupBox.qml
    src/res/qml/orient_page/adjust_orientation/AdjustOrientationGroupBox.qml
    src/res/qml/orient_page/OrientPage.qml
    src/res/qml/motion_page/move_space/MoveSpaceGroupBox.qml
    src/res/qml/motion_page/offset_profiles/OffsetProfilesGroupBox.qml
    src/res/qml/SettingsPage.qml
    src/res/qml/chaperone_page/ChaperonePage.qml
    src/res/qml/chaperone_page/change_orientation/ChangeOrientationGroupBox.qml
    src/res/qml/chaperone_page/proximity_warnings/ProximityWarningsGroupBox.qml
    src/res/qml/chaperone_page/chaperonemisc/ChaperoneMiscGroupBox.qml
    src/res/qml/chaperone_page/chaperoneboundscolor/ChaperoneBoundsColorGroupBox.qml
    src/res/qml/RootPage.qml
    src/res/qml/steamvr_page/steamvrmisc/SteamVRMiscGroupBox.qml
    src/res/qml/steamvr_page/SteamVRPage.qml
    src/res/qml/steamvr_page/camera/CameraGroupBox.qml
    src/res/qml/steamvr_page/steamvr_additional/SteamVRTXRXPage.qml
    src/res/qml/steamvr_page/steamvrbind/SteamVRBindGroupBox.qml
    src/res/qml/steamvr_page/gamebindings/GameBindingsGroupBox.qml
    src/res/qml/audio_page/device_selector/MicDeviceSelector.qml
    src/res/qml/audio_page/device_selector/AudioDeviceSelector.qml
    src/res/qml/audio_page/device_selector/MirrorDeviceSelector.qml
    src/res/qml/audio_page/device_selector/MirrorVolumeSlider.qml
    src/res/qml/audio_page/device_selector/MicVolumeSlider.qml
    src/res/qml/audio_page/dialog_boxes/AudioDeleteProfileDialog.qml
    src/res/qml/audio_page/dialog_boxes/AudioNewProfileDialog.qml
    src/res/qml/audio_page/dialog_boxes/AudioMessageDialog.qml
    src/res/qml/audio_page/proximity/ProximityToggle.qml
    src/res/qml/audio_page/profiles/ProfileButtons.qml
    src/res/qml/audio_page/AudioPage.qml
    src/res/qml/audio_page/push_to_talk/PttButtons.qml
    src/res/qml/utilities_page/space_fix/SpaceFixGroupBox.qml
    src/res/qml/common/MySlider.qml
    src/res/qml/common/MyPushButton.qml
    src/res/qml/common/HourComboBox.qml
    src/res/qml/common/MyText.qml
    src/res/qml/common/MyToggleButton.qml
    src/res/qml/common/MinuteSecondComboBox.qml
    src/res/qml/common/MyComboBox.qml
    src/res/qml/common/MyTextField.qml
    src/res/qml/common/TimeAssembly.qml
    src/res/qml/common/MyDialogOkPopup.qml
    src/res/qml/common/mainwidget.qml
    src/res/qml/common/LineSeparator.qml
    src/res/qml/common/VerticalSeparator.qml
    src/res/qml/common/MyPushButton2.qml
    src/res/qml/common/MyStackViewPage.qml
    src/res/qml/common/MyRadioButton.qml
    src/res/qml/common/FullWidthSliderBox.qml
    src/res/qml/common/MyDialogOkCancelPopup.qml
    src/res/qml/common/DeviceOverrideDialog.qml
    src/res/qml/common/SettingsGroupBox.qml
    src/res/qml/rotation_page/view_ratchet/ViewRatchetGroupBox.qml
    src/res/qml/rotation_page/redirected/RedirectedGroupBox.qml
    src/res/qml/rotation_page/redirected/AutoTurnGroupBox.qml
    src/res/qml/rotation_page/snap_turn/SnapTurnGroupBox.qml
    src/res/qml/rotation_page/space_turn/SpaceTurnGroupBox.qml
    src/res/qml/rotation_page/rotate_space/RotateSpaceGroupBox.qml
    src/res/qml/rotation_page/RotationPage.qml
    src/res/qml/video_page/brightness/BrightnessGroupBox.qml
    src/res/qml/video_page/profiles/VideoProfileGroupBox.qml
    src/res/qml/video_page/overlaycolorbright/OverlayMethodGroupBox.qml
    src/res/qml/video_page/miscvid/VideoMiscGroupBox.qml
    src/res/qml/video_page/supersampling/SuperSamplingGroupBox.qml
    src/res/qml/video_page/color/ColorGroupBox.qml
    src/res/qml/video_page/VideoPage.qml
    src/res/qml/video_page/dialogboxes/VideoNewProfileDialog.qml
    src/res/qml/video_page/dialogboxes/VideoMessageDialog.qml
    src/res/qml/video_page/dialogboxes/VideoDeleteProfileDialog.qml
    src/res/qml/StatisticsPage.qml
)

set(ResourcesRC
    src/res/img/alarm/alarm.svg
    src/res/img/audio/media_keys/outline_play_pause_white_24dp.svg
    src/res/img/audio/media_keys/outline_skip_next_white_24dp.svg
    src/res/img/audio/media_keys/outline_skip_previous_white_24dp.svg
    src/res/img/audio/media_keys/outline_stop_white_24dp.svg
    src/res/img/audio/microphone/mic_off.svg
    src/res/img/audio/microphone/mic_on.svg
    src/res/img/audio/microphone/ptm_notification.png
    src/res/img/audio/microphone/ptt_notification.png
    src/res/img/audio/speaker/speaker_off.svg
    src/res/img/audio/speaker/speaker_on.svg
    src/res/img/battery/battery_android_1.svg
    src/res/img/battery/battery_android_3.svg
    src/res/img/battery/battery_android_5.svg
    src/res/img/battery/battery_android_alert.svg
    src/res/img/battery/battery_android_full.svg
    src/res/img/chaperone/centermark.png
    src/res/img/chaperone/centermarkl1.png
    src/res/img/chaperone/centermarkl2.png
    src/res/img/chaperone/centermarkl3.png
    src/res/img/chaperone/centermarkr1.png
    src/res/img/chaperone/centermarkr2.png
    src/res/img/chaperone/centermarkr3.png
    src/res/img/common/backarrow.svg
    src/res/img/common/check.svg
    src/res/img/icons/thumbicon.png
    src/res/img/main_menu_icons/audio_tab_icon.svg
    src/res/img/main_menu_icons/bindings_tab_icon.svg
    src/res/img/main_menu_icons/chaperone_tab_icon.svg
    src/res/img/main_menu_icons/discord_tab_icon.svg
    src/res/img/main_menu_icons/home_tab_icon.svg
    src/res/img/main_menu_icons/language_icon.svg
    src/res/img/main_menu_icons/motion_tab_icon.svg
    src/res/img/main_menu_icons/offsets_tab_icon.svg
    src/res/img/main_menu_icons/orient_tab_icon.svg
    src/res/img/main_menu_icons/rotation_tab_icon.svg
    src/res/img/main_menu_icons/settings_tab_icon.svg
    src/res/img/main_menu_icons/space_fix_tab_icon.svg
    src/res/img/main_menu_icons/statistics_tab_icon.svg
    src/res/img/main_menu_icons/steamvr_tab_icon.svg
    src/res/img/main_menu_icons/utilities_tab_icon.svg
    src/res/img/main_menu_icons/video_tab_icon.svg
    src/res/img/main_menu_icons/youtube_tab_icon.svg
    src/res/img/rotation/block.svg
    src/res/sounds/alarm01.wav
    src/res/sounds/click.wav
    src/res/sounds/focus.wav
)

# Strip the "src/res/" prefix so resources land at :/qt/qml/AdvancedSettings/<path>
foreach(res_file IN LISTS QML_FILERC ResourcesRC)
    string(REGEX REPLACE "^src/res/" "" res_alias "${res_file}")
    set_source_files_properties(${res_file} PROPERTIES QT_RESOURCE_ALIAS "${res_alias}")
endforeach()

qt_add_executable(AdvancedSettings
    ${SRCS}
    ${HEADERS}
)

if (WIN32)
    # GUI subsystem so no console window opens on launch.
    set_target_properties(AdvancedSettings PROPERTIES WIN32_EXECUTABLE TRUE)
    configure_file(cmake/AdvancedSettings.rc.in "${CMAKE_CURRENT_BINARY_DIR}/AdvancedSettings.rc" @ONLY)
    target_sources(AdvancedSettings PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/AdvancedSettings.rc")
endif ()

qt_add_qml_module(AdvancedSettings
        URI AdvancedSettings
        QML_FILES
            ${QML_FILERC}
        RESOURCES
            ${ResourcesRC}
        VERSION ${PROJECT_VERSION}
)

# Languages come from I18N_TRANSLATED_LANGUAGES above.
# Run the update_translations target to refresh the .ts files from source.
qt_add_translations(AdvancedSettings
    TS_FILE_DIR translations
    RESOURCE_PREFIX /i18n
)

target_include_directories(AdvancedSettings PUBLIC
    third-party/openvr/headers
    ${Vulkan_INCLUDE_DIR}
)

#For Troubleshooting purposes
if (NOT DEFINED OVRAS_GIT_COMMIT)
    find_package(Git QUIET)
    if (GIT_FOUND)
        execute_process(
            COMMAND "${GIT_EXECUTABLE}" rev-parse --short HEAD
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
            OUTPUT_VARIABLE OVRAS_GIT_COMMIT
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
        )
    endif ()
    if (NOT OVRAS_GIT_COMMIT)
        set(OVRAS_GIT_COMMIT unknown)
    endif ()
endif ()
message(STATUS "OVRAS_GIT_COMMIT ${OVRAS_GIT_COMMIT}")

target_compile_definitions(AdvancedSettings PRIVATE
    APPLICATION_VERSION=\"${PROJECT_VERSION}\"
    APPLICATION_COMMIT=\"${OVRAS_GIT_COMMIT}\"
)

add_library(openvr_api SHARED IMPORTED)
if (WIN32)
    set_target_properties(openvr_api PROPERTIES
            IMPORTED_LOCATION "${CMAKE_SOURCE_DIR}/third-party/openvr/bin/win64/openvr_api.dll"
            IMPORTED_IMPLIB "${CMAKE_SOURCE_DIR}/third-party/openvr/lib/win64/openvr_api.lib"
    )
else ()
    if (CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64|ARM64)$")
        set(OPENVR_LINUX_ARCH linuxarm64)
    else ()
        set(OPENVR_LINUX_ARCH linux64)
    endif ()
    # NO_SONAME links with -lopenvr_api so the binary needs "libopenvr_api.so"
    # instead of an absolute path into the source tree
    set_target_properties(openvr_api PROPERTIES
            IMPORTED_LOCATION "${CMAKE_SOURCE_DIR}/third-party/openvr/bin/${OPENVR_LINUX_ARCH}/libopenvr_api.so"
            IMPORTED_NO_SONAME TRUE
    )
endif ()

target_link_libraries(AdvancedSettings PRIVATE
    Qt::Gui
    # For QRhi
    Qt::GuiPrivate
    Qt::Multimedia
    Qt::Qml
    Qt::Quick
    Qt::WebSockets
    Qt::Widgets
    Qt::QuickControls2
    Qt::Svg
    openvr_api
    
)

set(COPY_DEST_DIR "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>")
set_target_properties(AdvancedSettings PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${COPY_DEST_DIR}"
)

# readmeCopy
add_custom_command(TARGET AdvancedSettings POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/Readme.md" "${COPY_DEST_DIR}/Readme.md"
)

# licenseCopy
add_custom_command(TARGET AdvancedSettings POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/LICENSE" "${COPY_DEST_DIR}/LICENSE"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/third-party/openvr/LICENSE" "${COPY_DEST_DIR}/LICENSE-VALVE"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/third-party/material-symbols/LICENSE-MATERIAL-SYMBOLS" "${COPY_DEST_DIR}/LICENSE-MATERIAL-SYMBOLS"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/third-party/noto-sans-cjk/LICENSE-NOTO-SANS-CJK" "${COPY_DEST_DIR}/LICENSE-NOTO-SANS-CJK"
        #COMMAND ${CMAKE_COMMAND} -E copy_if_different
        #"${CMAKE_SOURCE_DIR}/third-party/magic_enum/LICENSE" "${COPY_DEST_DIR}/LICENSE-MAGIC-ENUM"
)

# fontsCopy, CJK fallback fonts loaded at runtime by src/utils/translations.cpp
set(CJK_FONT_FILES
    "${CMAKE_SOURCE_DIR}/third-party/noto-sans-cjk/NotoSansJP-Regular.otf"
    "${CMAKE_SOURCE_DIR}/third-party/noto-sans-cjk/NotoSansSC-Regular.otf"
    "${CMAKE_SOURCE_DIR}/third-party/noto-sans-cjk/NotoSansTC-Regular.otf"
)
add_custom_command(TARGET AdvancedSettings POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${COPY_DEST_DIR}/fonts"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CJK_FONT_FILES} "${COPY_DEST_DIR}/fonts"
)

# packageFoldersCopy
add_custom_command(TARGET AdvancedSettings POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/src/package_files/default_action_manifests"
        "${COPY_DEST_DIR}/default_action_manifests"
)

# packageFilesCopy
add_custom_command(TARGET AdvancedSettings POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/src/package_files/action_manifest.json" "${COPY_DEST_DIR}/action_manifest.json"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/src/package_files/manifest.vrmanifest" "${COPY_DEST_DIR}/manifest.vrmanifest"
)
if (WIN32)
    add_custom_command(TARGET AdvancedSettings POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/src/package_files/restartvrserver.bat" "${COPY_DEST_DIR}/restartvrserver.bat"
    )
endif ()

# openvrApiCopy
add_custom_command(TARGET AdvancedSettings POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:openvr_api>" "${COPY_DEST_DIR}/$<TARGET_FILE_NAME:openvr_api>"
)

# Qt plugins the app doesn't need, shared by windeployqt and the install deploy script.
set(DEPLOY_EXCLUDED_PLUGIN_TYPES qmltooling generic networkinformation multimedia)
set(DEPLOY_EXCLUDED_IMAGE_PLUGINS qtiff qwebp qjpeg qgif qicns qtga qwbmp)

#Windows step actually puts all files in correct location
if (WIN32)
    set(WINDEPLOYQT "${Qt6_DIR}/../../../bin/windeployqt.exe")
    set(QT_BIN_DIR "${Qt6_DIR}/../../../bin")
    string(JOIN "," WINDEPLOYQT_SKIP_PLUGIN_TYPES ${DEPLOY_EXCLUDED_PLUGIN_TYPES})
    string(JOIN "," WINDEPLOYQT_EXCLUDE_PLUGINS ${DEPLOY_EXCLUDED_IMAGE_PLUGINS})
    add_custom_command(TARGET AdvancedSettings POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E env "PATH=${QT_BIN_DIR};$ENV{PATH}"
            "${WINDEPLOYQT}"
            --qmldir "${CMAKE_SOURCE_DIR}/src/res/qml"
            "$<IF:$<CONFIG:Debug>,--debug,--release>"
            --no-opengl-sw
            --no-system-d3d-compiler
            --no-system-dxc-compiler
            --no-compiler-runtime
            --no-translations
            --skip-plugin-types "${WINDEPLOYQT_SKIP_PLUGIN_TYPES}"
            --exclude-plugins "${WINDEPLOYQT_EXCLUDE_PLUGINS}"
            "${COPY_DEST_DIR}/AdvancedSettings.exe"
    )
endif ()

# cmake --build --preset format / format-check (see cmake/ClangFormat.cmake)
find_program(CLANG_FORMAT clang-format
        HINTS "$ENV{ProgramFiles}/LLVM/bin" "C:/Program Files/LLVM/bin")
if (CLANG_FORMAT)
    foreach (mode IN ITEMS fix check)
        if (mode STREQUAL "fix")
            set(target format)
        else ()
            set(target format-check)
        endif ()
        add_custom_target(${target}
                COMMAND ${CMAKE_COMMAND} -DMODE=${mode}
                -DCLANG_FORMAT=${CLANG_FORMAT}
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/ClangFormat.cmake"
                WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
                VERBATIM
        )
    endforeach ()
endif ()

# Linux equivalent of windeployqt
if (UNIX AND NOT APPLE)
    set(LINUX_DEPLOY_DIR "${CMAKE_CURRENT_BINARY_DIR}/deploy/$<CONFIG>")
    # new target ensures empty folder, install wont' remove stale files
    add_custom_target(AdvancedSettingsDeploy ALL
            COMMAND ${CMAKE_COMMAND} -E rm -rf "${LINUX_DEPLOY_DIR}"
            COMMAND ${CMAKE_COMMAND} --install "${CMAKE_CURRENT_BINARY_DIR}"
            --config $<CONFIG>
            --prefix "${LINUX_DEPLOY_DIR}"
            # Make the deployed executable rwxrwxrwx
            COMMAND chmod 777 "${LINUX_DEPLOY_DIR}/${CMAKE_INSTALL_BINDIR}/$<TARGET_FILE_NAME:AdvancedSettings>"
            COMMENT "Deploying Qt runtime to ${LINUX_DEPLOY_DIR}"
            VERBATIM
    )
    add_dependencies(AdvancedSettingsDeploy AdvancedSettings)
endif ()

target_include_directories(AdvancedSettings PRIVATE
        third-party/openvr/headers
        third-party/policyconfig
)

if (WIN32)
    target_sources(AdvancedSettings PRIVATE
            src/keyboard_input/input_sender_win.cpp
            src/media_keys/media_keys_win.cpp
            src/tabcontrollers/audiomanager/AudioManagerWindows.cpp
            src/tabcontrollers/audiomanager/AudioManagerWindows.h
    )

    target_link_libraries(AdvancedSettings PRIVATE
            ole32
            user32
            dbghelp
    )

    if (MSVC)
        target_compile_definitions(AdvancedSettings PRIVATE
                _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING
        )
        target_compile_options(AdvancedSettings PRIVATE
                /GL /Gw /W4 /permissive- /w14254 /w14263 /w14265 /w14287 /w14296 /w14311
                /w14545 /w14546 /w14547 /w14549 /w14555 /w14640 /w14826 /w14905 /w14906
                /w14928 /wd4127 /we4289 /Zc:__cplusplus
        )
        if (warnings_as_errors)
            target_compile_options(AdvancedSettings PRIVATE /WX)
        endif ()

        # PDB for debug
        set_target_properties(AdvancedSettings PROPERTIES
                MSVC_DEBUG_INFORMATION_FORMAT ProgramDatabase
        )
        target_link_options(AdvancedSettings PRIVATE
                /DEBUG
                "$<$<NOT:$<CONFIG:Debug>>:/OPT:REF;/OPT:ICF>"
        )
    endif ()
elseif (UNIX)
    if (NOT APPLE AND NOT noX11)
        target_sources(AdvancedSettings PRIVATE
                src/keyboard_input/input_sender_X11.cpp
        )
        find_package(X11 REQUIRED)
        target_link_libraries(AdvancedSettings PRIVATE ${X11_LIBRARIES} X11::Xtst)
    elseif (NOT APPLE AND noX11)
        target_sources(AdvancedSettings PRIVATE
                src/keyboard_input/input_sender_dummy.cpp
        )
    endif ()

    if (NOT APPLE AND NOT noDBUS)
        target_sources(AdvancedSettings PRIVATE
                src/media_keys/media_keys_dbus.cpp
        )
        find_package(Qt6 OPTIONAL_COMPONENTS DBus)
        target_link_libraries(AdvancedSettings PRIVATE Qt6::DBus)
    elseif (NOT APPLE AND noDBUS)
        target_sources(AdvancedSettings PRIVATE
                src/media_keys/media_keys_dummy.cpp
        )
    endif ()

    # PipeWire default, usePulse to use pulse
    # Will Fallback to pulse/none if libraries not found
    if (NOT APPLE AND NOT noPulse)
        find_package(PkgConfig REQUIRED)
        if (NOT usePulse)
            pkg_check_modules(PIPEWIRE IMPORTED_TARGET libpipewire-0.3)
        endif ()
        if (NOT PIPEWIRE_FOUND)
            pkg_check_modules(PULSE IMPORTED_TARGET libpulse)
        endif ()

        if (PIPEWIRE_FOUND)
            message(STATUS "Audio backend: PipeWire")
            target_sources(AdvancedSettings PRIVATE
                    src/tabcontrollers/audiomanager/AudioManagerPipewire.cpp
                    src/tabcontrollers/audiomanager/AudioManagerPipewire.h
                    src/tabcontrollers/audiomanager/AudioManagerPipewire_internal.h
            )
            target_link_libraries(AdvancedSettings PRIVATE PkgConfig::PIPEWIRE)
            target_compile_definitions(AdvancedSettings PRIVATE AUDIO_PIPEWIRE)
        elseif (PULSE_FOUND)
            if (NOT usePulse)
                message(WARNING "libpipewire-0.3 not found, falling back to PulseAudio. Install libpipewire-0.3-dev for the PipeWire backend.")
            endif ()
            message(STATUS "Audio backend: PulseAudio")
            target_sources(AdvancedSettings PRIVATE
                    src/tabcontrollers/audiomanager/AudioManagerPulse.cpp
                    src/tabcontrollers/audiomanager/AudioManagerPulse.h
                    src/tabcontrollers/audiomanager/AudioManagerPulse_internal.h
            )
            target_link_libraries(AdvancedSettings PRIVATE PkgConfig::PULSE)
            target_compile_definitions(AdvancedSettings PRIVATE AUDIO_PULSE)
        else ()
            message(WARNING "Neither libpipewire-0.3 nor libpulse found, Audio tab device control disabled. Install libpipewire-0.3-dev or pass -DnoPulse=ON to silence this.")
            set(noPulse ON)
        endif ()
    endif ()
    if (NOT APPLE AND noPulse)
        target_sources(AdvancedSettings PRIVATE
                src/tabcontrollers/audiomanager/AudioManagerDummy.cpp
                src/tabcontrollers/audiomanager/AudioManagerDummy.h
        )
    endif ()

    if (APPLE)
        target_sources(AdvancedSettings PRIVATE
                src/keyboard_input/input_sender_dummy.cpp
                src/media_keys/media_keys_dummy.cpp
                src/tabcontrollers/audiomanager/AudioManagerDummy.cpp
                src/tabcontrollers/audiomanager/AudioManagerDummy.h
        )
    endif ()

    if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(AdvancedSettings PRIVATE
                -Wcast-align
                -Wconversion
                -Wdouble-promotion
                -Wextra
                -Wformat=2
                -Wno-sign-conversion
                -Wnon-virtual-dtor
                -Wnull-dereference
                -Wold-style-cast
                -Woverloaded-virtual
                -Wpedantic
                -Wshadow
                -Wunused
                -Wzero-as-null-pointer-constant
                #-flto
        )
        # GCC-only warnings, clang rejects these as unknown
        if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            target_compile_options(AdvancedSettings PRIVATE
                    -Wduplicated-branches
                    -Wduplicated-cond
                    -Wlogical-op
                    -Wrestrict
            )
        endif ()
        if (warnings_as_errors)
            target_compile_options(AdvancedSettings PRIVATE -Werror)
        endif ()
    endif ()
endif ()

if (debugSymbolsAndLogs)
    target_compile_definitions(AdvancedSettings PRIVATE ENABLE_DEBUG_LOGGING)
endif ()

install(TARGETS AdvancedSettings
        BUNDLE DESTINATION .
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Windows loads DLLs from next to the exe, Linux finds the .so through the
# $ORIGIN/../lib RPATH set by qt_standard_project_setup
install(IMPORTED_RUNTIME_ARTIFACTS openvr_api
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

# Linux puts the licenses at the top level of the package, next to bin/ and lib/
if (UNIX AND NOT APPLE)
    set(LICENSE_INSTALL_DIR .)
else ()
    set(LICENSE_INSTALL_DIR ${CMAKE_INSTALL_BINDIR})
endif ()
install(FILES "${CMAKE_SOURCE_DIR}/third-party/openvr/LICENSE"
        DESTINATION ${LICENSE_INSTALL_DIR}
        RENAME LICENSE-VALVE
)
install(FILES
        "${CMAKE_SOURCE_DIR}/LICENSE"
        "${CMAKE_SOURCE_DIR}/third-party/material-symbols/LICENSE-MATERIAL-SYMBOLS"
        "${CMAKE_SOURCE_DIR}/third-party/noto-sans-cjk/LICENSE-NOTO-SANS-CJK"
        DESTINATION ${LICENSE_INSTALL_DIR}
)
install(FILES
        "${CMAKE_SOURCE_DIR}/Readme.md"
        "${CMAKE_SOURCE_DIR}/src/package_files/action_manifest.json"
        "${CMAKE_SOURCE_DIR}/src/package_files/manifest.vrmanifest"
        DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY "${CMAKE_SOURCE_DIR}/src/package_files/default_action_manifests"
        DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES ${CJK_FONT_FILES}
        DESTINATION ${CMAKE_INSTALL_BINDIR}/fonts
)
if (WIN32)
    install(FILES
            "${CMAKE_SOURCE_DIR}/src/package_files/restartvrserver.bat"
            DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    # Ship the MSVC runtime DLLs next to the exe instead of windeployqt's
    # vc_redist installer. The UCRT is part of Windows 10+, so it is skipped.
    # Not InstallRequiredSystemLibraries: CMake 4.1 looks for VS 2026's DLLs
    # in Microsoft.VC143.CRT, but they are in Microsoft.VC145.CRT, so it
    # installed nothing. VCToolsRedistDir is set by vcvars / msvc-dev-cmd.
    set(MSVC_CRT_DIR "")
    if (DEFINED ENV{VCToolsRedistDir})
        file(TO_CMAKE_PATH "$ENV{VCToolsRedistDir}" MSVC_REDIST_ROOT)
        file(GLOB MSVC_CRT_DIRS LIST_DIRECTORIES true
                "${MSVC_REDIST_ROOT}/x64/Microsoft.VC*.CRT")
        if (MSVC_CRT_DIRS)
            list(SORT MSVC_CRT_DIRS)
            list(GET MSVC_CRT_DIRS -1 MSVC_CRT_DIR)
        endif ()
    endif ()
    if (MSVC_CRT_DIR)
        file(GLOB MSVC_CRT_DLLS "${MSVC_CRT_DIR}/*.dll")
        message(STATUS "Installing MSVC runtime from ${MSVC_CRT_DIR}")
        install(PROGRAMS ${MSVC_CRT_DLLS} DESTINATION ${CMAKE_INSTALL_BINDIR})
    else ()
        message(WARNING "MSVC runtime DLLs not found (VCToolsRedistDir unset?); "
                "the installed package will need the VC++ redistributable.")
    endif ()

    # Symbols are kept out of the user package; CI installs them separately
    # with: cmake --install <build> --component symbols
    install(FILES "$<TARGET_PDB_FILE:AdvancedSettings>"
            DESTINATION symbols
            COMPONENT symbols
            EXCLUDE_FROM_ALL
    )
endif ()

# Deploys Qt libraries, plugins and QML modules
# qgtk3 is excluded because it needs GTK3, which the Steam Linux Runtime
# (steamrt4) does not ship; Qt falls back to its built-in theme without it.
# On Windows this script runs windeployqt, which gets the same flags as the post build step.
# The QML variant scans the whole source tree for imports, which picks up stale
# QML copies in build/deploy dirs under out/ (e.g. Qt's Dialogs with every
# style). On Windows windeployqt scans only src/res/qml instead.
if (WIN32)
    qt_generate_deploy_app_script(
        TARGET AdvancedSettings
        OUTPUT_SCRIPT deploy_script
        NO_TRANSLATIONS
        NO_COMPILER_RUNTIME
        EXCLUDE_PLUGINS ${DEPLOY_EXCLUDED_IMAGE_PLUGINS}
        EXCLUDE_PLUGIN_TYPES ${DEPLOY_EXCLUDED_PLUGIN_TYPES}
        DEPLOY_TOOL_OPTIONS
            --qmldir "${CMAKE_SOURCE_DIR}/src/res/qml"
            --no-opengl-sw --no-system-d3d-compiler --no-system-dxc-compiler
    )
elseif (UNIX AND NOT APPLE AND CMAKE_CROSSCOMPILING)
    # Qt refuses to deploy cross-compiled Linux builds (e.g. the arm64 presets),
    # but its generic file(GET_RUNTIME_DEPENDENCIES) tool reads target ELF files
    # fine, so force it on. This is the same script Qt generates for native
    # Linux, with the target's system lib dirs skipped like a native build.
    # qt6_ because the versionless wrapper splits CONTENT on the list semicolons.
    qt6_generate_deploy_script(
        TARGET AdvancedSettings
        OUTPUT_SCRIPT deploy_script
        CONTENT "
set(__QT_DEPLOY_TOOL GRD)
set(QT_DEPLOY_IGNORED_LIB_DIRS \"${CMAKE_CXX_IMPLICIT_LINK_DIRECTORIES}\")
qt_deploy_qml_imports(TARGET AdvancedSettings PLUGINS_FOUND plugins_found)
qt_deploy_runtime_dependencies(
    EXECUTABLE \"$<TARGET_FILE:AdvancedSettings>\"
    ADDITIONAL_MODULES \${plugins_found}
    GENERATE_QT_CONF
    NO_TRANSLATIONS
    NO_COMPILER_RUNTIME
    EXCLUDE_PLUGINS qgtk3 ${DEPLOY_EXCLUDED_IMAGE_PLUGINS}
    EXCLUDE_PLUGIN_TYPES ${DEPLOY_EXCLUDED_PLUGIN_TYPES}
)")
else ()
    qt_generate_deploy_qml_app_script(
        TARGET AdvancedSettings
        OUTPUT_SCRIPT deploy_script
        MACOS_BUNDLE_POST_BUILD
        NO_TRANSLATIONS
        NO_COMPILER_RUNTIME
        EXCLUDE_PLUGINS qgtk3 ${DEPLOY_EXCLUDED_IMAGE_PLUGINS}
        EXCLUDE_PLUGIN_TYPES ${DEPLOY_EXCLUDED_PLUGIN_TYPES}
    )
endif ()
install(SCRIPT ${deploy_script})
message(STATUS "Deploy Script ${deploy_script}")

# Remove SymLinks if made in build process (wsl/windows)
if (UNIX AND NOT APPLE)
    install(CODE [[
        file(GLOB_RECURSE _ovras_files LIST_DIRECTORIES false "${CMAKE_INSTALL_PREFIX}/*")
        foreach(_link IN LISTS _ovras_files)
            if(IS_SYMLINK "${_link}")
                file(REAL_PATH "${_link}" _real)
                file(REMOVE "${_link}")
                file(RENAME "${_real}" "${_link}")
            endif()
        endforeach()
        message(STATUS "Replaced library symlinks with real files")
    ]])
endif ()

if (WIN32)

# message(STATUS "Path to qml: ${CMAKE_SOURCE_DIR}/src/res/qml")
#This should be re-dundant but for some reason Visual Studio really wants this
    #set(WINDEPLOYQT_BUILD_TARGET "$<$<CONFIG:Debug>:--debug>$<$<NOT:$<CONFIG:Debug>>:--release>")
    #add_custom_command(TARGET AdvancedSettings POST_BUILD
    #        COMMAND "${Qt6_DIR}/../../../bin/windeployqt6.exe"
    #        --dir "${COPY_DEST_DIR}/qtdata"
    #        --libdir "${COPY_DEST_DIR}"
    #        --plugindir "${COPY_DEST_DIR}/qtdata/plugins"
    #        --no-system-d3d-compiler
    #        --no-opengl-sw
    #        ${WINDEPLOYQT_BUILD_TARGET}
    #        --qmldir "${CMAKE_SOURCE_DIR}/src/res/qml"
    #        "${COPY_DEST_DIR}/AdvancedSettings.exe"
    #)
endif ()
