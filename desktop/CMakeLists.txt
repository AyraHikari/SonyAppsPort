cmake_minimum_required(VERSION 3.16)
project(sony_music_desktop LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(Qt6 QUIET COMPONENTS DBus)

add_executable(sony-music-desktop
    src/main.cpp
    src/ui/shell/MainWindow.cpp
    src/ui/shell/ToolbarMenuModel.cpp
    src/ui/shell/ToolbarScrollController.cpp
    src/ui/shell/SearchToolbarHost.cpp
    src/ui/shell/LibraryToolbarActionsController.cpp
    src/ui/shell/NavigationDrawerController.cpp
    src/ui/shell/PlaybackUiCoordinator.cpp
    src/ui/common/SonyTheme.cpp
    src/ui/common/TouchGestureFilter.cpp
    src/ui/landing/LandingPageView.cpp
    src/ui/library/LibraryView.cpp
    src/ui/library/FoldersView.cpp
    src/ui/library/LibraryPager.cpp
    src/ui/search/SearchView.cpp
    src/ui/queue/QueueView.cpp
    src/ui/player/PlayerView.cpp
    src/ui/common/GeneratedArtwork.cpp
    src/ui/common/PlayControlWidgets.cpp
    src/ui/player/SwipeView.cpp
    src/ui/player/ArtPagerView.cpp
    src/ui/player/BackPlateView.cpp
    src/ui/miniplayer/MiniPlayer.cpp
    src/ui/settings/SettingsView.cpp
    src/ui/settings/SettingsView_CategoryMusicQuality.cpp
    src/ui/settings/SettingsView_CategoryGeneral.cpp
    src/ui/settings/SettingsView_CategoryCustomize.cpp
    src/ui/settings/SettingsView_CategoryMusicInformation.cpp
    src/ui/settings/SettingsView_CategoryServiceSettings.cpp
    src/ui/settings/SettingsView_CategoryAbout.cpp
    src/ui/settings/SettingsView_CategoryBeta.cpp
    src/ui/settings/SettingsView_CategoryAudaciousBackend.cpp
    src/assets/AssetManager.cpp
    src/model/library/LibraryModel.cpp
    src/model/library/LibraryCategoryModel.cpp
    src/backend/playback/PlaybackController.cpp
)

target_include_directories(sony-music-desktop PRIVATE src)
# Sumber aset: dekompilasi SonyMusic dari repo AppsPort ini (SonyMusic/res).
# Override dengan -DSONY_MUSIC_RES_DIR=/path/ke/res bila perlu.
if(NOT DEFINED SONY_MUSIC_RES_DIR)
    set(SONY_MUSIC_RES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../SonyMusic/res")
endif()
target_compile_definitions(sony-music-desktop PRIVATE
    SONY_MUSIC_RES_DIR="${SONY_MUSIC_RES_DIR}"
)
target_link_libraries(sony-music-desktop PRIVATE Qt6::Widgets)

# MPRIS desktop adaptation (Phase 4 foundation) — optional, non-conflicting module.
if(TARGET Qt6::DBus)
    target_sources(sony-music-desktop PRIVATE
        src/backend/mpris/MprisController.cpp
        src/ui/mpris/MprisWidget.cpp
    )
    target_link_libraries(sony-music-desktop PRIVATE Qt6::DBus)
    target_compile_definitions(sony-music-desktop PRIVATE SONY_MUSIC_HAVE_MPRIS=1)
endif()

# ADR-007/Wayland: icon + desktop file Sony (bukan default Wayland).
# Install ukuran hicolor nyata dari mipmap Sony (diverifikasi: hdpi=72x72,
# xhdpi=96x96, xxhdpi=144x144, xxxhdpi=192x192). Jangan klaim ukuran palsu.
install(TARGETS sony-music-desktop RUNTIME DESTINATION bin)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/com.sonyericsson.music.desktop
        DESTINATION share/applications)
install(FILES ${SONY_MUSIC_RES_DIR}/mipmap-hdpi/music_app_icon.png
        DESTINATION share/icons/hicolor/72x72/apps
        RENAME com.sonyericsson.music.png)
install(FILES ${SONY_MUSIC_RES_DIR}/mipmap-xhdpi/music_app_icon.png
        DESTINATION share/icons/hicolor/96x96/apps
        RENAME com.sonyericsson.music.png)
install(FILES ${SONY_MUSIC_RES_DIR}/mipmap-xxhdpi/music_app_icon.png
        DESTINATION share/icons/hicolor/144x144/apps
        RENAME com.sonyericsson.music.png)
install(FILES ${SONY_MUSIC_RES_DIR}/mipmap-xxxhdpi/music_app_icon.png
        DESTINATION share/icons/hicolor/192x192/apps
        RENAME com.sonyericsson.music.png)
