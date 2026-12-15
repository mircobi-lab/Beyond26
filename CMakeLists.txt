cmake_minimum_required(VERSION 3.22)

project(Beyond26 VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
# Per compilare con una copia locale di JUCE: -DFETCHCONTENT_SOURCE_DIR_JUCE=/percorso/JUCE
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.15
    GIT_SHALLOW    TRUE)

# libusb: serve solo per il display del Push 2, compilata statica dentro l'app
set(LIBUSB_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(LIBUSB_INSTALL_TARGETS OFF CACHE BOOL "" FORCE)
set(LIBUSB_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(LIBUSB_BUILD_TESTING OFF CACHE BOOL "" FORCE)
FetchContent_Declare(libusb
    GIT_REPOSITORY https://github.com/libusb/libusb-cmake.git
    GIT_TAG        v1.0.30-0
    GIT_SHALLOW    TRUE)

# La meta' che parla col Push 2 viene dal campionatore, presa dal suo repository
# invece che copiata qui dentro: display USB, protocollo, stile e marchio sono
# gia' collaudati li', e una correzione si fa una volta sola.
FetchContent_Declare(rebirth
    GIT_REPOSITORY https://github.com/mircobi-lab/Old_Machine_Rebirth.git
    GIT_TAG        main
    GIT_SHALLOW    TRUE)

FetchContent_MakeAvailable(JUCE libusb)
FetchContent_GetProperties(rebirth)
if(NOT rebirth_POPULATED)
    FetchContent_Populate(rebirth)
endif()

set(REBIRTH_DIR ${rebirth_SOURCE_DIR})

# Sorgenti condivisi fra app e test: i moduli JUCE sono librerie INTERFACE,
# quindi la lista si condivide invece di fare una libreria statica.
set(BEYOND_CORE_SOURCES
    Source/mcu/Mcu.cpp
    Source/mcu/Mixer.cpp
    Source/surface/Surface.cpp
    Source/surface/PushLink.cpp
    Source/ui/MixerScreen.cpp
    ${REBIRTH_DIR}/Source/push2/Push2Protocol.cpp
    ${REBIRTH_DIR}/Source/push2/Push2Display.cpp
    ${REBIRTH_DIR}/Source/ui/MBStudioLookAndFeel.cpp)

set(BEYOND_INCLUDES Source ${REBIRTH_DIR}/Source)

set(BEYOND_MODULES
    juce::juce_audio_devices
    juce::juce_gui_extra)

juce_add_binary_data(Beyond26Assets SOURCES
    ${REBIRTH_DIR}/Assets/Fonts/BebasNeue-Regular.ttf
    ${REBIRTH_DIR}/Assets/brand/mbstudio91_wordmark.png)

# ---------------------------------------------------------------- app
juce_add_gui_app(Beyond26
    PRODUCT_NAME "Beyond26"
    COMPANY_NAME "MBStudio91"
    BUNDLE_ID com.mbstudio91.beyond26
    VERSION ${PROJECT_VERSION}
    NEEDS_CURL FALSE
    NEEDS_WEB_BROWSER FALSE
    ICON_BIG "${REBIRTH_DIR}/Assets/brand/icon.png")

target_sources(Beyond26 PRIVATE
    Source/Main.cpp
    Source/ui/MainComponent.cpp
    ${BEYOND_CORE_SOURCES})

target_include_directories(Beyond26 PRIVATE ${BEYOND_INCLUDES})
target_compile_definitions(Beyond26 PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:Beyond26,JUCE_PRODUCT_NAME>")
target_link_libraries(Beyond26 PRIVATE
    usb-1.0
    Beyond26Assets
    ${BEYOND_MODULES}
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------- test
file(GLOB BEYOND_TEST_SOURCES CONFIGURE_DEPENDS Tests/*.cpp)
juce_add_console_app(Beyond26Tests PRODUCT_NAME "Beyond26Tests")

target_sources(Beyond26Tests PRIVATE ${BEYOND_TEST_SOURCES} ${BEYOND_CORE_SOURCES})
target_include_directories(Beyond26Tests PRIVATE ${BEYOND_INCLUDES} Tests)
target_compile_definitions(Beyond26Tests PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_APPLICATION_NAME_STRING="Beyond26Tests")
target_link_libraries(Beyond26Tests PRIVATE
    usb-1.0
    Beyond26Assets
    ${BEYOND_MODULES}
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

enable_testing()
add_test(NAME Beyond26Tests
         COMMAND $<TARGET_FILE:Beyond26Tests>)
