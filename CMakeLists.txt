cmake_minimum_required(VERSION 3.18)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# Android Setup
if(ANDROID)
    # compileSdk 34: GHA android-35 android.jar can be broken (aapt2 load error); targetSdk 35 still satisfies Play.
    set(ANDROID_PLATFORM "android-34")
endif()

# Fetch version from Git
execute_process(
    COMMAND git describe --tags --always
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    OUTPUT_VARIABLE GIT_VERSION
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)

# Fallback if git fails
if(NOT GIT_VERSION)
    set(GIT_VERSION "3.29.47")
endif()

# Remove 'v' prefix if it exists for the project() call
string(REGEX REPLACE "^v" "" CLEAN_VERSION "${GIT_VERSION}")
# If there's a git hash suffix (-1-gX), the VERSION might be invalid for CMake project().
# We'll just extract the numeric part x.y.z.w
string(REGEX MATCH "^([0-9]+\\.[0-9]+\\.[0-9]+\\.[0-9]+|[0-9]+\\.[0-9]+\\.[0-9]+|[0-9]+\\.[0-9]+|[0-9]+)" SAFE_VERSION "${CLEAN_VERSION}")
if(NOT SAFE_VERSION)
    set(SAFE_VERSION "3.29.47")
endif()

project(Blop VERSION ${SAFE_VERSION} LANGUAGES C CXX)

# Observability overrides (crash backend release matching & CI stamping)
set(BLOP_OVERRIDE_GIT_SHA "" CACHE STRING "Git SHA stamped into binaries (recommended in CI)")
if(BLOP_OVERRIDE_GIT_SHA STREQUAL "")
    execute_process(
        COMMAND git rev-parse HEAD
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_VARIABLE BLOP_RESOLVED_GIT_SHA
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
else()
    set(BLOP_RESOLVED_GIT_SHA "${BLOP_OVERRIDE_GIT_SHA}")
endif()
if(NOT BLOP_RESOLVED_GIT_SHA)
    set(BLOP_RESOLVED_GIT_SHA "unknown")
endif()

set(BLOP_OBS_BUILD_NUMBER "0" CACHE STRING "Build id/run number surfaced in observability envelope")
set(BLOP_OBS_BUILD_FLAVOR "dev" CACHE STRING "Build flavor identifier (release, ci_release, …)")
option(BLOP_OBS_CONSENT_CRASH_UPLOAD "Bake crash-upload consent=true into binaries" OFF)
option(BLOP_OBS_CONSENT_ANALYTICS "Bake analytics consent=true into binaries" OFF)

option(BLOP_ENABLE_SENTRY "Link sentry-native for native crash reporting (FetchContent pinned tag)" OFF)

if(BLOP_ENABLE_SENTRY)
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/blop_sentry.cmake")
else()
    set(BLOP_SENTRY_COMPILE_DSN_ESC "")
endif()

if(MSVC)
    add_compile_options(/utf-8)
endif()

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- BASIS-PAKETE ---
# Hier wird nach Qt6Config.cmake gesucht.
# Durch den Fix im YAML wird dieser Pfad nun korrekt via CMAKE_PREFIX_PATH gefunden.
find_package(Qt6 REQUIRED COMPONENTS Widgets Network NetworkAuth Quick QuickWidgets QuickControls2 Qml Multimedia MultimediaWidgets)

option(BLOP_DESKTOP_WEBENGINE "Enable desktop Qt WebEngine/Pdf modules (required for release; MSVC is needed on Windows)" ON)

# Qt does not ship WebEngine/Pdf for MinGW. Keep REQUIRED on MSVC/Linux so
# release CI still fails if those modules are missing.
if(WIN32 AND MINGW AND BLOP_DESKTOP_WEBENGINE)
    message(WARNING
        "Qt WebEngine/Pdf are not available with MinGW. "
        "Disabling BLOP_DESKTOP_WEBENGINE for this kit "
        "(Blop Study, in-app registration/login, PDF import). "
        "Use a Desktop Qt MSVC kit for a full Windows build. "
        "BlopAssistantSandbox still builds.")
    set(BLOP_DESKTOP_WEBENGINE OFF)
endif()

# --- WEB-MODUL WEICHE ---
if(ANDROID)
    # Android: Native WebView
    find_package(Qt6 REQUIRED COMPONENTS WebView)
    find_package(Qt6 OPTIONAL_COMPONENTS NetworkAuth)
elseif(BLOP_DESKTOP_WEBENGINE)
    # Desktop: WebEngine (Chromium). WebChannel is a hard dependency of
    # Qt6WebEngineCore — find it first so CI gets a clear missing-module
    # error instead of a nested WebEngineWidgets failure.
    find_package(Qt6 REQUIRED COMPONENTS WebChannel)
    find_package(Qt6 REQUIRED COMPONENTS WebEngineWidgets)
    # PDF support for import — required on desktop so Windows builds don't
    # ship with a dead "PDF-Unterstützung nicht verfügbar" path.
    find_package(Qt6 REQUIRED COMPONENTS Pdf)
else()
    message(STATUS "Desktop WebEngine/Pdf disabled — study and PDF-import features will be unavailable.")
endif()

qt_add_executable(Blop
    main.cpp

    # Observability (crash backend, build metadata, runtime envelope)
    src/observability/blop_observability.h
    src/observability/blop_observability.cpp
    src/observability/blop_crash_backend.h
    src/observability/blop_crash_backend.cpp
    src/observability/blop_diag.h
    src/observability/blop_diag.cpp

    # UI (windows, dialogs, overlays, custom views, toolbars)
    src/ui/mainwindow.ui
    src/ui/SettingsDialog.ui
    src/ui/mainwindow.cpp
    src/ui/mainwindow.h
    src/ui/canvasview.cpp
    src/ui/canvasview.h
    src/ui/croptools.cpp
    src/ui/croptools.h
    src/ui/freegridview.h
    src/ui/freegridview.cpp
    src/ui/multipagenoteview.cpp
    src/ui/multipagenoteview.h
    src/ui/editoroverlays.cpp
    src/ui/editoroverlays.h
    src/ui/settingsdialog.cpp
    src/ui/settingsdialog.h
    src/ui/toolhotkeys.cpp
    src/ui/toolhotkeys.h
    src/ui/settings_ui_helpers.cpp
    src/ui/settings_ui_helpers.h
    src/ui/graphaxissettingsdialog.cpp
    src/ui/graphaxissettingsdialog.h
    src/ui/graphlegenddock.cpp
    src/ui/graphlegenddock.h
    src/ui/graphvaluetabledock.cpp
    src/ui/graphvaluetabledock.h
    src/ui/graphquickactionpopup.cpp
    src/ui/graphquickactionpopup.h
    src/ui/newnotedialog.h
    src/ui/newnotedialog.cpp
    src/ui/profileeditordialog.h
    src/ui/profileeditordialog.cpp
    src/ui/markdowneditor.cpp
    src/ui/markdowneditor.h
    src/ui/strukturnoteeditor.cpp
    src/ui/strukturnoteeditor.h
    src/ui/notetoolbars.cpp
    src/ui/uitour.cpp
    src/ui/uitour.h
    src/ui/notetoolsettings.cpp
    src/ui/notetoolsettings.h
    src/ui/lucideicons.cpp
    src/ui/lucideicons.h
    src/ui/blopoverlaystyle.cpp
    src/ui/blopoverlaystyle.h
    src/ui/notetoolmenu.cpp
    src/ui/notetoolmenu.h
    src/ui/notesettingspopup.cpp
    src/ui/notesettingspopup.h
    src/ui/penstudiopopover.cpp
    src/ui/shapescatalogpopover.cpp
    src/ui/notetoolbars.h
    src/ui/moderntoolbar.cpp
    src/ui/moderntoolbar.h
    src/ui/studiotoolbardebugpalette.cpp
    src/ui/studiotoolbardebugpalette.h
    src/ui/androidphonetoolbar.cpp
    src/ui/androidphonetoolbar.h
    src/ui/bloommenu.cpp
    src/ui/bloommenu.h
    src/ui/penpresetbar.cpp
    src/ui/penpresetbar.h
    src/ui/documenttabbar.cpp
    src/ui/documenttabbar.h
    src/ui/blopwindowcontrols.cpp
    src/ui/blopwindowcontrols.h
    src/ui/pagethumbnailsidebar.cpp
    src/ui/pagethumbnailsidebar.h
    src/ui/pagebookmarkrail.cpp
    src/ui/pagebookmarkrail.h
    src/ui/libraryiconrail.cpp
    src/ui/libraryiconrail.h
    src/ui/blopshell.cpp
    src/ui/blopshell.h
    src/ui/noteleftrail.cpp
    src/ui/noteleftrail.h
    src/ui/toolpropertiespanel.cpp
    src/ui/toolpropertiespanel.h
    src/ui/wordtextframe.cpp
    src/ui/wordtextframe.h
    src/ui/tooloptionsstrip.cpp
    src/ui/tooloptionsstrip.h
    src/ui/allpagesoverlay.cpp
    src/ui/allpagesoverlay.h
    src/ui/toolpickeroverlay.cpp
    src/ui/toolpickeroverlay.h
    src/ui/markuplibrarystore.cpp
    src/ui/markuplibrarystore.h
    src/ui/radialtoolbarfab.cpp
    src/ui/radialtoolbarfab.h
    src/ui/librarytagstore.cpp
    src/ui/librarytagstore.h
    src/ui/libraryorgstore.cpp
    src/ui/libraryorgstore.h
    src/ui/libraryorgbar.cpp
    src/ui/libraryorgbar.h
    src/ui/librarylistcolumns.cpp
    src/ui/librarylistcolumns.h
    src/ui/librarylistheader.cpp
    src/ui/librarylistheader.h
    src/ui/dashboardpage.cpp
    src/ui/dashboardpage.h
    src/ui/bloplocale.cpp
    src/ui/bloplocale.h
    src/ui/dashdeskhero.cpp
    src/ui/dashdeskhero.h
    src/ui/dashparts.cpp
    src/ui/dashparts.h
    src/ui/focustimer.cpp
    src/ui/focustimer.h
    src/ui/focustimerchip.cpp
    src/ui/focustimerchip.h
    src/ui/dashrightrail.cpp
    src/ui/dashrightrail.h
    src/ui/weatherservice.cpp
    src/ui/weatherservice.h
    src/ui/dashpagescroll.h
    src/ui/dashboardlayoutstore.cpp
    src/ui/dashboardlayoutstore.h
    src/ui/dashcanvas.cpp
    src/ui/dashcanvas.h
    src/ui/dashwidget.cpp
    src/ui/dashwidget.h
    src/ui/todostore.cpp
    src/ui/todostore.h
    src/ui/donetodosoverlay.cpp
    src/ui/donetodosoverlay.h
    src/ui/calendarservice.cpp
    src/ui/calendarservice.h
    src/ui/calendareventeditor.cpp
    src/ui/calendareventeditor.h
    src/ui/calendardayview.cpp
    src/ui/calendardayview.h
    src/ui/notepreviewicon.h
    src/ui/notepreviewicon.cpp
    src/ui/librarytagspanel.cpp
    src/ui/librarytagspanel.h
    src/ui/librarydetailpanel.cpp
    src/ui/librarydetailpanel.h
    src/ui/libraryexplorertree.cpp
    src/ui/libraryexplorertree.h
    src/ui/cloudstoragestore.cpp
    src/ui/cloudstoragestore.h
    src/ui/cloudlink.cpp
    src/ui/cloudlink.h
    src/ui/phonelibrarynav.cpp
    src/ui/phonelibrarynav.h
    src/ui/phonechrome.cpp
    src/ui/phonechrome.h
    src/ui/phoneshell.cpp
    src/ui/phoneshell.h
    src/ui/storageprefs.cpp
    src/ui/storageprefs.h
    src/ui/blop_dialogs.cpp
    src/ui/blop_dialogs.h
    src/ui/blopmotionfx.cpp
    src/ui/blopmotionfx.h
    src/ui/helpdialog.h
    src/ui/helpdialog.cpp
    src/ui/onboardingwizard.h
    src/ui/onboardingwizard.cpp
    src/ui/overlayscrollindicator.h
    src/ui/overlayscrollindicator.cpp
    src/ui/blopripple.h
    src/ui/blopripple.cpp
    src/ui/blopstyle.h
    src/ui/blopstyle.cpp
    src/ui/blop_inwindow_menu.h
    src/ui/blop_inwindow_menu.cpp
    src/ui/blop_theme.h
    src/ui/blop_theme.cpp
    src/ui/blop_modal.h
    src/ui/blop_modal.cpp

    # Core (note model, page management, profiles, helper headers)
    src/core/notemanager.cpp
    src/core/notemanager.h
    src/core/strukturdocument.cpp
    src/core/strukturdocument.h
    src/core/notepagerenderer.cpp
    src/core/notepagerenderer.h
    src/core/noteeditor.cpp
    src/core/noteeditor.h
    src/core/pagemanager.h
    src/core/pagemanager.cpp
    src/core/uiprofilemanager.h
    src/core/uiprofilemanager.cpp
    src/core/Note.h
    src/core/blop_version.h
    src/core/PageItem.h
    src/core/UIStyles.h
    src/core/UIStyles.cpp
    src/core/ToolMode.h
    src/core/ToolSettings.h
    src/core/TransformOverlay.h
    src/core/SelectionMenuIcons.h
    src/core/uiprofile.h

    # Android-specific rendering pipeline
    src/android/androidicons.h
    src/android/androidicons.cpp
    src/android/androidtiledelegate.h
    src/android/androidtiledelegate.cpp
    src/android/androidcontentpicker.h
    src/android/androidcontentpicker.cpp

    # Auth (Google OAuth)
  src/auth/googleauthmanager.cpp
  src/auth/googleauthmanager.h
  src/auth/desktopdeeplink.cpp
  src/auth/desktopdeeplink.h

    # Util
    src/util/uiscale.h
    src/util/uiscale.cpp
    src/util/blop_scroll.h
    src/util/blop_scroll.cpp
    src/util/atomicfile.h
    src/util/atomicfile.cpp
    src/util/versioncompare.h
    src/util/settingskeys.h
    src/ui/updatechecker.h
    src/ui/updatechecker.cpp
    src/util/securestore.h
    src/util/securestore.cpp

    # QML async image provider

    # Tools (already organized under tools/)
    tools/AbstractTool.h
    tools/ToolManager.h
    tools/ToolManager.cpp
    tools/ToolEngine.h
    tools/ToolEngine.cpp
    tools/ToolUIBridge.h
    tools/StrokeItem.h
    tools/AbstractStrokeTool.h
    tools/WritingTools.h
    tools/EraserTool.h
    tools/LassoTool.h
    tools/ShapeTool.h
    tools/GraphCanvasItem.h
    tools/GraphCanvasItem.cpp
    tools/GraphFormulaZone.h
    tools/GraphFormulaZone.cpp
    tools/math/MathTypes.h
    tools/math/MathExpressionParser.h
    tools/math/MathExpressionParser.cpp
    tools/math/MathEvaluator.h
    tools/math/MathEvaluator.cpp
    tools/math/NumericAnalysis.h
    tools/math/NumericAnalysis.cpp
    tools/math/LatexToBlopConverter.h
    tools/math/LatexToBlopConverter.cpp
    tools/math/MathInkRecognizer.h
    tools/math/MathInkRecognizer.cpp
    tools/math/MathInkRecognitionService.h
    tools/math/MathInkRecognitionService.cpp
    tools/ImageTool.h
    tools/RulerItem.h
    tools/RulerTool.h

    resources.qrc
)

# App-Icon für Windows hinzufügen
if(WIN32)
    if(MINGW)
        # MinGW windres preprocesses via gcc. CMake then forwards every Blop
        # include dir as -I C:\... and gcc treats a backslash as a flag:
        #   error: unrecognized command-line option '-\\'
        #   windres.exe: preprocessing failed
        # Compile the .rc ourselves with no inherited includes.
        if(NOT CMAKE_RC_COMPILER AND CMAKE_CXX_COMPILER)
            get_filename_component(_blop_mingw_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
            find_program(CMAKE_RC_COMPILER NAMES windres windres.exe
                         HINTS "${_blop_mingw_bin}")
        endif()
        if(NOT CMAKE_RC_COMPILER)
            find_program(CMAKE_RC_COMPILER NAMES windres windres.exe)
        endif()
        if(CMAKE_RC_COMPILER)
            set(_blop_rc_obj "${CMAKE_CURRENT_BINARY_DIR}/app_icon.rc.obj")
            add_custom_command(
                OUTPUT "${_blop_rc_obj}"
                COMMAND "${CMAKE_RC_COMPILER}"
                    --use-temp-file
                    -O coff
                    -I "${CMAKE_CURRENT_SOURCE_DIR}"
                    -i "${CMAKE_CURRENT_SOURCE_DIR}/app_icon.rc"
                    -o "${_blop_rc_obj}"
                DEPENDS
                    "${CMAKE_CURRENT_SOURCE_DIR}/app_icon.rc"
                    "${CMAKE_CURRENT_SOURCE_DIR}/assets/app_icon.ico"
                VERBATIM
            )
            target_sources(Blop PRIVATE "${_blop_rc_obj}")
        else()
            message(WARNING "MinGW windres not found — skipping Windows app icon")
        endif()
    else()
        target_sources(Blop PRIVATE app_icon.rc)
    endif()
endif()

# QML Modul Definition (Nur für Android relevant)
if(ANDROID)
    qt_add_qml_module(Blop
        URI Blop
        VERSION 1.0
        QML_FILES
            AndroidWebView.qml
    )
endif()

# MOC outputs (e.g. canvasview.moc for Q_OBJECT classes in .cpp) live under
# Blop_autogen/include — ensure the compiler always sees that path (Android/IDE).
# Plus: every src/<bucket>/ folder is on the include path so all the existing
# `#include "foo.h"` lines (which assume root-relative discovery) keep
# working unchanged after the v119 folder restructure.
target_include_directories(Blop PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/Blop_autogen/include"
    "${CMAKE_CURRENT_BINARY_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/core"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ui"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/android"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/auth"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/observability"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/util"
)

# Core Libraries verlinken
target_link_libraries(Blop PRIVATE
    Qt6::Widgets
    Qt6::Network
    Qt6::NetworkAuth
    Qt6::Quick
    Qt6::QuickWidgets
    Qt6::QuickControls2
    Qt6::Qml
    Qt6::Multimedia
    Qt6::MultimediaWidgets
)


# lucide_check: dev-only pixel diff of our SVG-subset renderer vs QSvgRenderer.
# EXCLUDE_FROM_ALL; Qt6::Svg is NEVER linked into Blop.
find_package(Qt6 OPTIONAL_COMPONENTS Svg)
if(TARGET Qt6::Svg)
    add_executable(lucide_check EXCLUDE_FROM_ALL
        tests/lucide_check.cpp
        src/ui/lucideicons.cpp
    )
    target_include_directories(lucide_check PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src/ui"
    )
    target_link_libraries(lucide_check PRIVATE Qt6::Gui Qt6::Svg)
endif()


# Export BLOP_VERSION_STR for runtime usage in mainwindow.cpp
target_compile_definitions(Blop PRIVATE BLOP_VERSION_STR=\"${GIT_VERSION}\")

# v3.17.6: silence qDebug()/qInfo() in non-debug builds. Each qDebug() call
# does QByteArray allocation + (on Android) a JNI hop into __android_log_write.
# On hot paths (canvas paint, tool-mode change) that adds up to measurable
# overhead. The compiler eliminates the entire qDebug stream at the call
# site when QT_NO_DEBUG_OUTPUT is defined, so it's a pure binary-size /
# perf win with no runtime branch. BlopDiag's POSIX/Qt signal-safe writer
# is unaffected.
target_compile_definitions(Blop PRIVATE
    $<$<NOT:$<CONFIG:Debug>>:QT_NO_DEBUG_OUTPUT>
    $<$<NOT:$<CONFIG:Debug>>:QT_NO_INFO_OUTPUT>
)

if(BLOP_ENABLE_SENTRY)
    target_compile_definitions(Blop PRIVATE BLOP_SENTRY_ENABLED=1)
    target_link_libraries(Blop PRIVATE sentry::sentry)
    if(BLOP_SENTRY_FORCE_TEST_CRASH)
        target_compile_definitions(Blop PRIVATE BLOP_SENTRY_FORCE_TEST_CRASH=1)
    endif()
    if(WIN32 AND TARGET crashpad_handler)
        add_custom_command(
            TARGET Blop
            POST_BUILD
            COMMAND
                "${CMAKE_COMMAND}" -E copy_if_different
                "$<TARGET_FILE:crashpad_handler>"
                "$<TARGET_FILE_DIR:Blop>/"
            COMMENT "Bundling Crashpad handler next to Blop (Sentry)"
        )
    endif()
endif()

# --- PLATTFORM-SPEZIFISCHES LINKING ---
# Ensure ANDROID_VERSION_CODE has a fallback (local/Qt Creator: avoid INSTALL_FAILED_VERSION_DOWNGRADE
# when a store/CI build with higher versionCode is already installed). CI sets -DANDROID_VERSION_CODE explicitly.
if(NOT DEFINED ANDROID_VERSION_CODE OR "${ANDROID_VERSION_CODE}" STREQUAL "")
    string(TIMESTAMP _BLOP_ANDROID_VC "%s" UTC)
    if(NOT _BLOP_ANDROID_VC MATCHES "^[1-9][0-9]*$")
        find_program(_BLOP_PYTHON NAMES python3 python)
        if(_BLOP_PYTHON)
            execute_process(
                COMMAND "${_BLOP_PYTHON}" -c "import time; print(int(time.time()))"
                OUTPUT_VARIABLE _BLOP_ANDROID_VC
                OUTPUT_STRIP_TRAILING_WHITESPACE
                ERROR_QUIET)
        endif()
    endif()
    if(NOT _BLOP_ANDROID_VC MATCHES "^[1-9][0-9]*$")
        set(_BLOP_ANDROID_VC "2000000")
    endif()
    if(_BLOP_ANDROID_VC GREATER 2100000000)
        set(_BLOP_ANDROID_VC "2099999999")
    endif()
    set(ANDROID_VERSION_CODE "${_BLOP_ANDROID_VC}")
    message(STATUS "ANDROID_VERSION_CODE (unset → dev fallback): ${ANDROID_VERSION_CODE}")
endif()

# --- Generated observability metadata (after ANDROID_VERSION_CODE + Qt are known) ---
if(ANDROID)
    set(BLOP_OBS_PLATFORM_SLUG "android")
elseif(WIN32)
    set(BLOP_OBS_PLATFORM_SLUG "windows")
elseif(APPLE)
    set(BLOP_OBS_PLATFORM_SLUG "darwin")
elseif(UNIX)
    set(BLOP_OBS_PLATFORM_SLUG "linux")
else()
    set(BLOP_OBS_PLATFORM_SLUG "unknown")
endif()

set(BLOP_OBS_PLATFORM_SLUG_ESC "${BLOP_OBS_PLATFORM_SLUG}")
set(BLOP_SENTRY_RELEASE_ESC "${GIT_VERSION}+${BLOP_RESOLVED_GIT_SHA}+build${BLOP_OBS_BUILD_NUMBER}")

set(BLOP_OBS_APP_VERSION_ESC "${GIT_VERSION}")
set(BLOP_OBS_PROJECT_VERSION_ESC "${PROJECT_VERSION}")
set(BLOP_OBS_GIT_SHA_ESC "${BLOP_RESOLVED_GIT_SHA}")
set(BLOP_OBS_BUILD_NUMBER_ESC "${BLOP_OBS_BUILD_NUMBER}")
set(BLOP_OBS_BUILD_FLAVOR_ESC "${BLOP_OBS_BUILD_FLAVOR}")
if(BLOP_OBS_CONSENT_CRASH_UPLOAD)
    set(BLOP_OBS_CONSENT_CRASH_INT 1)
else()
    set(BLOP_OBS_CONSENT_CRASH_INT 0)
endif()
if(BLOP_OBS_CONSENT_ANALYTICS)
    set(BLOP_OBS_CONSENT_ANALYTICS_INT 1)
else()
    set(BLOP_OBS_CONSENT_ANALYTICS_INT 0)
endif()
if(ANDROID)
    set(BLOP_OBS_ANDROID_VERSION_CODE_ESC "${ANDROID_VERSION_CODE}")
else()
    set(BLOP_OBS_ANDROID_VERSION_CODE_ESC "")
endif()
set(BLOP_OBS_QT_PKG_VERSION_ESC "${Qt6_VERSION}")

configure_file(
    "${CMAKE_SOURCE_DIR}/src/observability/blop_observability_build.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/blop_observability_build.h"
    @ONLY
)

if(ANDROID)
    target_link_libraries(Blop PRIVATE Qt6::WebView)

    # --- Android OpenSSL: Required for HTTPS (OAuth token exchange, backend calls) ---
    # Download from: git clone https://github.com/KDAB/android_openssl
    # CI passes -DANDROID_OPENSSL_ROOT=<path>. Local dev fallback: C:/Qt/android_openssl.
    if(NOT DEFINED ANDROID_OPENSSL_ROOT OR "${ANDROID_OPENSSL_ROOT}" STREQUAL "")
        set(ANDROID_OPENSSL_ROOT "C:/Qt/android_openssl")
    endif()
    set(ANDROID_OPENSSL_ROOT "${ANDROID_OPENSSL_ROOT}" CACHE PATH "Path to android_openssl prebuilt libs")
    if(EXISTS "${ANDROID_OPENSSL_ROOT}/ssl_3/${CMAKE_ANDROID_ARCH_ABI}/libssl_3.so")
        message(STATUS "Found android_openssl for ${CMAKE_ANDROID_ARCH_ABI}")
        set(OPENSSL_EXTRA_LIBS
            "${ANDROID_OPENSSL_ROOT}/ssl_3/${CMAKE_ANDROID_ARCH_ABI}/libssl_3.so"
            "${ANDROID_OPENSSL_ROOT}/ssl_3/${CMAKE_ANDROID_ARCH_ABI}/libcrypto_3.so"
        )
        set_target_properties(Blop PROPERTIES QT_ANDROID_EXTRA_LIBS "${OPENSSL_EXTRA_LIBS}")
    else()
        message(WARNING "android_openssl not found at ${ANDROID_OPENSSL_ROOT}! TLS will not work. Clone from https://github.com/KDAB/android_openssl")
    endif()

    # Ohne dieses Verzeichnis mischt androiddeployqt nur das Qt-Template ein → Paket bleibt org.qtproject.example.
    set_target_properties(Blop PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_SOURCE_DIR}/android"
        QT_ANDROID_PACKAGE_NAME "com.benschwank.blop"
        QT_ANDROID_COMPILE_SDK_VERSION "34"
        QT_ANDROID_TARGET_SDK_VERSION "35"
        QT_ANDROID_MIN_SDK_VERSION "23"
        QT_ANDROID_VERSION_CODE "${ANDROID_VERSION_CODE}"
        QT_ANDROID_VERSION_NAME "${SAFE_VERSION}"
    )
elseif(BLOP_DESKTOP_WEBENGINE)
    # Desktop: WebEngine linken und Define setzen
    target_link_libraries(Blop PRIVATE Qt6::WebEngineWidgets)
    target_compile_definitions(Blop PRIVATE BLOP_HAS_WEBENGINE)
    target_link_libraries(Blop PRIVATE Qt6::Pdf)
    target_compile_definitions(Blop PRIVATE BLOP_HAS_PDF)
endif()

# --- ONNX Runtime (Offline Math OCR) ---
# Pre-built binaries expected under externals/onnxruntime/
if(NOT ANDROID)
    set(ONNXRUNTIME_ROOT "${CMAKE_SOURCE_DIR}/externals/onnxruntime")
    if(EXISTS "${ONNXRUNTIME_ROOT}/include/onnxruntime_cxx_api.h")
        message(STATUS "Found ONNX Runtime at ${ONNXRUNTIME_ROOT}")
        target_include_directories(Blop PRIVATE "${ONNXRUNTIME_ROOT}/include")
        target_link_directories(Blop PRIVATE "${ONNXRUNTIME_ROOT}/lib")
        target_link_libraries(Blop PRIVATE onnxruntime)
        target_compile_definitions(Blop PRIVATE BLOP_HAS_ONNX_OCR)

        # Copy onnxruntime.dll next to the executable (small, fast, needed at runtime)
        add_custom_command(TARGET Blop POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${ONNXRUNTIME_ROOT}/lib/onnxruntime.dll"
                "$<TARGET_FILE_DIR:Blop>/onnxruntime.dll"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${ONNXRUNTIME_ROOT}/lib/onnxruntime_providers_shared.dll"
                "$<TARGET_FILE_DIR:Blop>/onnxruntime_providers_shared.dll"
            COMMENT "Copying onnxruntime DLLs to build dir"
        )
    else()
        message(STATUS "ONNX Runtime not found — offline math OCR disabled")
    endif()
endif()

# Windows: Konsole bei Release-Builds ausblenden
if(WIN32)
    set_target_properties(Blop PROPERTIES WIN32_EXECUTABLE TRUE)
    # Custom frameless chrome: DwmSetWindowAttribute / DwmExtendFrameIntoClientArea
    target_link_libraries(Blop PRIVATE dwmapi)
endif()

# Windows-only QA console: BlopTrace.exe (session log → Downloads). Not linked into Blop.
if(WIN32 AND NOT ANDROID)
    add_subdirectory(tools/blop_trace)
endif()

if(WIN32)
    target_link_libraries(Blop PRIVATE crypt32)
endif()

# --- Unit tests (QtTest; desktop only) ---
option(BLOP_BUILD_TESTS "Build QtTest unit tests (ctest)" ON)
if(BLOP_BUILD_TESTS AND NOT ANDROID)
    enable_testing()
    add_subdirectory(tests)
endif()

# Standalone VoiceOS-style assistant for try-out. Never linked into the Blop app.
option(BLOP_BUILD_ASSISTANT_SANDBOX
    "Build BlopAssistantSandbox (separate window, no Blop UI integration)" ON)
if(BLOP_BUILD_ASSISTANT_SANDBOX AND NOT ANDROID)
    qt_add_executable(BlopAssistantSandbox
        sandbox/assistant/main.cpp
        src/core/blopassistantengine.h
        src/core/blopassistantengine.cpp
        src/core/blopassistantprefs.h
        src/core/blopassistantvoice.h
        src/core/blopassistantvoice.cpp
        src/core/blopassistantllm.h
        src/core/blopassistantllm.cpp
        src/core/blopassistantmic.h
        src/core/blopassistantmic.cpp
        src/ui/blopassistantoverlay.h
        src/ui/blopassistantoverlay.cpp
        src/ui/blopassistantsettingsdialog.h
        src/ui/blopassistantsettingsdialog.cpp
        src/ui/notechrome.h
        src/util/uiscale.h
        src/util/uiscale.cpp
    )
    target_include_directories(BlopAssistantSandbox PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src/core"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/ui"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/util"
    )
    target_link_libraries(BlopAssistantSandbox PRIVATE
        Qt6::Widgets Qt6::Network Qt6::Multimedia)
    target_compile_definitions(BlopAssistantSandbox PRIVATE BLOP_HAS_MULTIMEDIA)
    find_package(Qt6 OPTIONAL_COMPONENTS TextToSpeech)
    if(Qt6TextToSpeech_FOUND)
        target_link_libraries(BlopAssistantSandbox PRIVATE Qt6::TextToSpeech)
        target_compile_definitions(BlopAssistantSandbox PRIVATE BLOP_HAS_TEXTTOSPEECH)
    endif()
    if(BLOP_DESKTOP_WEBENGINE)
        target_link_libraries(BlopAssistantSandbox PRIVATE Qt6::WebEngineWidgets)
        target_compile_definitions(BlopAssistantSandbox PRIVATE BLOP_HAS_WEBENGINE)
    endif()
    if(WIN32)
        set_target_properties(BlopAssistantSandbox PROPERTIES WIN32_EXECUTABLE TRUE)
    endif()
endif()

# --- Additive automation (benchmarks, future headless tools): never linked into Blop ---
option(BLOP_BUILD_AUTOMATION "Register headless tooling targets (e.g. blop_benchmark_math); does not change Blop behavior" OFF)
if(BLOP_BUILD_AUTOMATION AND NOT ANDROID)
    add_subdirectory(benchmarks)
elseif(BLOP_BUILD_AUTOMATION AND ANDROID)
    message(STATUS "BLOP_BUILD_AUTOMATION=ON: skipping benchmarks subdirectory on Android toolchain (desktop CI only)")
endif()

# Eigene App im Blop-Ökosystem. Nicht in Blop.exe gelinkt.
# Bauen: cmake --build build-check --target BlopAssistent
add_subdirectory(assistant)

# Forcing CMake refresh for AUTOMOC
