# Astro AutoSwitcher

A Windows desktop application that **automatically switches audio** (output and microphone) to connected **wireless headsets**, and switches it back to the speakers when you take them off. It works with multiple headsets (Xbox, Bluetooth, Astro A50, and others) and displays a notification every time a switch occurs.

> Inspired by [xAle33x/Logitech-Astro-AutoSwitcher](https://github.com/xAle33x/Logitech-Astro-AutoSwitcher): the same idea, rewritten from scratch as a native C++ app (no PowerShell, no `.bat` files).

## Features

- **Multiple wireless headsets** (up to 3), each with dedicated output, microphone, and detection settings.
- **Preferred headset**: if more than one headset is connected, the selected one takes priority.
- **Microphone** that follows the active headset (optional).
- **Overlay notification** on every switch, showing the device before and after.
- **Start with Windows**, optionally minimized to the system tray or with the window open.
- **System tray** with a menu and configurable close behavior (minimize to tray / exit).
- **Light/dark theme** that follows the Windows theme.
- Single executable, no installation and no dependencies.

## How connected headsets are detected

| Headset type | Detection method |
| --- | --- |
| Xbox, Bluetooth, and generally headsets whose audio device only appears when powered on | **Presence**: the audio device simply needs to be active in Windows |
| Astro A50 and Logitech headsets with a base station/dongle that is always visible | **G HUB Dock**: reads the "docked / in use" status from the Logitech G HUB database |

With the G HUB dock, missing or too old data (with a configurable threshold) means "unknown status": the app does not change anything until fresh data becomes available.

> Headsets from other brands with USB dongles whose audio device remains visible even when the headset is powered off cannot be distinguished using these two methods: the app always considers them connected.

## Quick start

1. Download `AstroAutoSwitcher.exe` from the [Releases](../../releases) page and run it.
2. Select **Output without headset** (your speakers).
3. In the **Wireless headsets** section, choose a card and set its output; for A50 headsets, the G HUB dock is detected automatically.
4. If you want, enable **Also set microphone** and **Start with Windows**.

Settings are automatically saved to `%APPDATA%\AstroAutoSwitcher\settings.ini`.

## Building from source

Requirements: CMake ≥ 3.16 and a C++17 compiler. The app uses Windows APIs; the core and tests are portable.

```bash
# Core tests (Linux, macOS, or Windows)
cmake --preset test
cmake --build --preset test
ctest --preset test

# Windows app, cross-compiled from Linux (Ubuntu/Debian)
sudo apt install g++-mingw-w64-x86-64-posix cmake
cmake --preset windows-mingw
cmake --build --preset windows-mingw
# -> build/windows/AstroAutoSwitcher.exe
```

The CI (`.github/workflows/build.yml`) runs the same steps on every push and publishes the executable as an artifact; a `v*` tag also creates a release.

## Architecture

Layered architecture with dependencies pointing toward the core. Details in [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

```mermaid
flowchart LR
  subgraph UI["ui/  (view)"]
    MW[MainWindow] --- W[Widget...]
    TW[ToastWindow]
    TI[TrayIcon]
  end
  subgraph APP["app/"]
    A[Application<br/>controller]
  end
  subgraph WIN["win/  (Windows adapters)"]
    AU[WasapiAudioService]
    GH[GHubDatabase]
    RS[RegistryStartup]
    IR[IniSettingsRepository]
    ER[EngineRunner]
  end
  subgraph CORE["core/ + ghub/  (portable, tested)"]
    SE[SwitchEngine]
    CS[IConnectionStrategy]
    SP[ISelectionPolicy]
    IF[(Interfaces)]
  end
  A --> MW & TW & TI
  A --> ER --> SE
  SE --> CS & SP
  SE -.uses.-> IF
  AU & GH & RS & IR -.implement.-> IF
```

### Design patterns used

| Pattern | Where | Why |
| --- | --- | --- |
| **Strategy** | `IConnectionStrategy` (`PresenceStrategy`, `DockStrategy`), `ISelectionPolicy` | add a headset detection method or selection rule without modifying the engine |
| **Factory** | `MakeStrategy()` | selects the appropriate strategy for each profile |
| **Observer** | `IEngineObserver` | the engine notifies about status, logs, and switches; the UI listens without the engine knowing about it |
| **Adapter / Facade** | `src/win/*` | hide COM, the registry, files, and threads behind simple interfaces |
| **Dependency Injection** | `SwitchEngine::Deps` | the engine receives audio, dock, clock, and observer dependencies; tests use fakes |
| **Repository** | `ISettingsRepository` → `IniSettingsRepository` | replaceable persistence layer |
| **Command** | `CommandIds.h` + table in `Application` | each widget emits a command, and a single handler executes it |
| **Template Method / Composite** | `Widget` hierarchy | each control knows how to draw itself; the window treats them all in the same way |
| **Composition root** | `Application` | the single place that knows all concrete classes |

## Project structure

```
src/
  core/    model, interfaces, strategies, selection policy, SwitchEngine   (portable)
  ghub/    G HUB battery data parser                                        (portable)
  win/     Windows implementations: audio, registry, INI, G HUB, threads
  ui/      theme, graphics, widgets, window, notification, tray
  app/     Application (controller), resources
tests/     core tests with fake interface implementations
assets/    icons and logo
docs/      documentation
```

## Extending the application

**Adding a new headset detection method** (e.g. another manufacturer's API):

1. implement `IConnectionStrategy` in `src/core/` (or in `src/win/` if Windows is required);
2. add the corresponding case to `MakeStrategy()`;
3. write a test in `tests/test_engine.cpp` using a fake `IDockSource`/`IAudioService`.

**Adding a new selection rule** (e.g. time-based priority): implement `ISelectionPolicy` and pass it to the `SwitchEngine` constructor.

## Notes and limitations

- Switching the default device uses the **undocumented** COM interface `IPolicyConfig` (the same one used by many third-party tools): a Windows update could break it.
- Notifications do not appear over games running in *exclusive* fullscreen mode.
- Detection runs at intervals (1 s by default): there is no instant event for Bluetooth/Xbox headsets.

## License

This project is licensed under the **MIT License**. See the [LICENSE](LICENSE) file for details.
