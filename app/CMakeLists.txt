juce_add_gui_app (Tremoloop
    PRODUCT_NAME "TREMOLOOP"
    COMPANY_NAME "Tremoloop"
    BUNDLE_ID "com.tremoloop.app"
    VERSION ${PROJECT_VERSION}
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "TREMOLOOP слушает домру через аудиоинтерфейс, чтобы записывать петли."
    # иконка своя, из tools/gen.py: JUCE пересчитал бы её из одной картинки со сглаживанием
    PLIST_TO_MERGE "<plist><dict><key>CFBundleIconFile</key><string>AppIcon</string></dict></plist>")

# пиксельная иконка всех размеров macOS — в Contents/Resources бандла
target_sources (Tremoloop PRIVATE Resources/AppIcon.icns)
set_source_files_properties (Resources/AppIcon.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)

target_sources (Tremoloop PRIVATE
    Source/Main.cpp
    Source/MainComponent.cpp
    Source/song/Setlist.cpp
    Source/ui/Theme.cpp
    Source/ui/DjangoStage.cpp
    Source/ui/IntroView.cpp
    Source/ui/StageView.cpp
    Source/ui/TutorialView.cpp
    Source/ui/Widgets.cpp
    Source/ui/EditorView.cpp
    Source/ui/GameStrip.cpp
    Source/ui/AudioView.cpp
    Source/audio/Devices.cpp)

target_include_directories (Tremoloop PRIVATE Source)

target_compile_definitions (Tremoloop PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:Tremoloop,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:Tremoloop,JUCE_VERSION>")

# Шрифты брендбука (Google Fonts, лицензия OFL) скачиваются при настройке сборки.
# Нет сети — приложение соберётся с системным моноширинным шрифтом.
set (TL_FONT_DIR "${CMAKE_BINARY_DIR}/fonts")
set (TL_FONTS "")
function (tl_fetch_font file url)
    set (dst "${TL_FONT_DIR}/${file}")
    if (NOT EXISTS "${dst}")
        file (DOWNLOAD "${url}" "${dst}" STATUS st TLS_VERIFY ON)
        list (GET st 0 code)
        if (NOT code EQUAL 0)
            file (REMOVE "${dst}")
            message (WARNING "Шрифт ${file} не скачался (${st}), будет системный")
            return()
        endif()
    endif()
    set (TL_FONTS ${TL_FONTS} "${dst}" PARENT_SCOPE)
endfunction()
tl_fetch_font (PressStart2P.ttf "https://github.com/google/fonts/raw/main/ofl/pressstart2p/PressStart2P-Regular.ttf")
tl_fetch_font (PlexMono.ttf "https://github.com/google/fonts/raw/main/ofl/ibmplexmono/IBMPlexMono-Medium.ttf")
tl_fetch_font (PlexMonoBold.ttf "https://github.com/google/fonts/raw/main/ofl/ibmplexmono/IBMPlexMono-SemiBold.ttf")
list (LENGTH TL_FONTS tl_font_count)
if (tl_font_count EQUAL 3)
    juce_add_binary_data (TremoloopFonts SOURCES ${TL_FONTS})
    target_link_libraries (Tremoloop PRIVATE TremoloopFonts)
    target_compile_definitions (Tremoloop PRIVATE TL_HAS_FONTS=1)
endif()

target_link_libraries (Tremoloop
    PRIVATE
        tremoloop_engine
        tremoloop_game
        juce::juce_audio_utils
        juce::juce_data_structures
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
