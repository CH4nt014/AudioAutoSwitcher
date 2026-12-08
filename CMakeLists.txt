cmake_minimum_required(VERSION 3.16)
project(AstroAutoSwitcher VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(AAS_BUILD_TESTS "Compila ed esegue i test del nucleo (nativi)" ON)
option(AAS_BUILD_APP   "Compila l'app Windows"                       ON)

# ---------------------------------------------------------------------------
# Nucleo portabile: modello, strategie, motore, parser G HUB. Nessuna API Windows.
# ---------------------------------------------------------------------------
add_library(aas_core STATIC
  src/core/Model.cpp
  src/core/Text.cpp
  src/core/SelectionPolicy.cpp
  src/core/ConnectionStrategy.cpp
  src/core/SwitchEngine.cpp
  src/ghub/GHubParser.cpp)
target_include_directories(aas_core PUBLIC src)
target_compile_features(aas_core PUBLIC cxx_std_17)
if(NOT MSVC)
  target_compile_options(aas_core PRIVATE -Wall -Wextra)
endif()

# ---------------------------------------------------------------------------
# Test (girano in nativo, anche su Linux: il nucleo non dipende da Windows)
# ---------------------------------------------------------------------------
if(AAS_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
  enable_testing()
  add_executable(aas_tests tests/main.cpp tests/test_core.cpp tests/test_engine.cpp)
  target_link_libraries(aas_tests PRIVATE aas_core)
  target_include_directories(aas_tests PRIVATE tests)
  add_test(NAME aas_tests COMMAND aas_tests)
endif()

# ---------------------------------------------------------------------------
# App Windows
# ---------------------------------------------------------------------------
if(AAS_BUILD_APP AND WIN32)
  enable_language(RC)
  set(CMAKE_RC_FLAGS "${CMAKE_RC_FLAGS} -I${CMAKE_SOURCE_DIR}/assets -I${CMAKE_SOURCE_DIR}/src/app")

  add_executable(AstroAutoSwitcher WIN32
    src/main.cpp
    src/app/Application.cpp
    src/app/app.rc
    src/ui/Gfx.cpp
    src/ui/MainWindow.cpp
    src/ui/Theme.cpp
    src/ui/ToastWindow.cpp
    src/ui/TrayIcon.cpp
    src/ui/Widget.cpp
    src/win/EngineRunner.cpp
    src/win/GHubDatabase.cpp
    src/win/IniSettingsRepository.cpp
    src/win/RegistryStartup.cpp
    src/win/WasapiAudioService.cpp
    src/win/WinUtil.cpp)
  target_include_directories(AstroAutoSwitcher PRIVATE src)
  target_compile_definitions(AstroAutoSwitcher PRIVATE UNICODE _UNICODE)
  target_link_libraries(AstroAutoSwitcher PRIVATE aas_core
    gdiplus ole32 uuid oleaut32 dwmapi shell32 uxtheme gdi32 shlwapi advapi32 user32)

  if(MINGW)
    # exe unico, senza DLL di runtime da distribuire
    target_link_options(AstroAutoSwitcher PRIVATE -municode -static -static-libgcc -static-libstdc++)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
      target_link_options(AstroAutoSwitcher PRIVATE -s)
    endif()
  endif()
endif()
