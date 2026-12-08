# Astro AutoSwitcher

Applicazione desktop per Windows che sposta **automaticamente l'audio** (uscita e microfono) sulle **cuffie wireless** collegate e lo riporta agli altoparlanti quando le togli. Funziona con più cuffie (Xbox, Bluetooth, Astro A50 e altre) e mostra una notifica a ogni cambio.

> Ispirata a [xAle33x/Logitech-Astro-AutoSwitcher](https://github.com/xAle33x/Logitech-Astro-AutoSwitcher): stessa idea, riscritta da zero come app nativa C++ (nessun PowerShell, nessun `.bat`).

## Funzionalità

- **Più cuffie wireless** (fino a 3), ognuna con uscita, microfono e rilevamento dedicati.
- **Cuffie predefinite**: se ne sono collegate più d'una, vince quella scelta.
- **Microfono** che segue la cuffia attiva (opzionale).
- **Notifica overlay** a ogni cambio, con dispositivo di prima e di dopo.
- **Avvio con Windows**, a scelta ridotto nel tray oppure con la finestra aperta.
- **Tray** con menu e chiusura configurabile (riduci nel tray / esci).
- **Tema chiaro/scuro** che segue quello di Windows.
- Exe singolo, senza installazione e senza dipendenze.

## Come riconosce le cuffie collegate

| Tipo di cuffie | Rilevamento |
| --- | --- |
| Xbox, Bluetooth e in genere cuffie il cui dispositivo audio compare solo da accese | **Presenza**: basta che il dispositivo audio sia attivo in Windows |
| Astro A50 e cuffie Logitech con base/dongle sempre visibile | **Dock G HUB**: legge lo stato "sulla base / in uso" dal database di Logitech G HUB |

Con il dock G HUB, un dato mancante o troppo vecchio (limite regolabile) significa "stato sconosciuto": l'app non cambia nulla finché non arrivano dati freschi.

> Cuffie con dongle USB di altre marche il cui dispositivo audio resta sempre visibile a cuffie spente non sono distinguibili con questi due metodi: l'app le considera sempre collegate.

## Uso rapido

1. Scarica `AstroAutoSwitcher.exe` dalla pagina [Releases](../../releases) e avvialo.
2. Scegli **Uscita senza cuffie** (i tuoi altoparlanti).
3. Nella sezione **Cuffie wireless** scegli una scheda e imposta l'uscita; per le A50 il dock G HUB viene associato in automatico.
4. Attiva, se vuoi, **Imposta anche il microfono** e **Avvia con Windows**.

Le impostazioni si salvano da sole in `%APPDATA%\AstroAutoSwitcher\settings.ini`.

## Compilare dai sorgenti

Requisiti: CMake ≥ 3.16 e un compilatore C++17. L'app usa API Windows; il nucleo e i test sono portabili.

```bash
# Test del nucleo (Linux, macOS o Windows)
cmake --preset test
cmake --build --preset test
ctest --preset test

# App Windows, cross-compilata da Linux (Ubuntu/Debian)
sudo apt install g++-mingw-w64-x86-64-posix cmake
cmake --preset windows-mingw
cmake --build --preset windows-mingw
# -> build/windows/AstroAutoSwitcher.exe
```

La CI (`.github/workflows/build.yml`) esegue gli stessi passi a ogni push e pubblica l'exe come artefatto; con un tag `v*` crea anche la release.

## Architettura

Architettura a strati con dipendenze che puntano verso il nucleo. Dettagli in [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

```mermaid
flowchart LR
  subgraph UI["ui/  (vista)"]
    MW[MainWindow] --- W[Widget...]
    TW[ToastWindow]
    TI[TrayIcon]
  end
  subgraph APP["app/"]
    A[Application<br/>controller]
  end
  subgraph WIN["win/  (adapter Windows)"]
    AU[WasapiAudioService]
    GH[GHubDatabase]
    RS[RegistryStartup]
    IR[IniSettingsRepository]
    ER[EngineRunner]
  end
  subgraph CORE["core/ + ghub/  (portabile, testato)"]
    SE[SwitchEngine]
    CS[IConnectionStrategy]
    SP[ISelectionPolicy]
    IF[(Interfacce)]
  end
  A --> MW & TW & TI
  A --> ER --> SE
  SE --> CS & SP
  SE -.usa.-> IF
  AU & GH & RS & IR -.implementano.-> IF
```

### Pattern utilizzati

| Pattern | Dove | Perché |
| --- | --- | --- |
| **Strategy** | `IConnectionStrategy` (`PresenceStrategy`, `DockStrategy`), `ISelectionPolicy` | aggiungere un modo di rilevare le cuffie o una regola di scelta senza toccare il motore |
| **Factory** | `MakeStrategy()` | sceglie la strategia giusta per ogni profilo |
| **Observer** | `IEngineObserver` | il motore notifica stato, log e cambi; la UI ascolta senza che il motore la conosca |
| **Adapter / Facade** | `src/win/*` | nascondono COM, registro, file e thread dietro interfacce semplici |
| **Dependency Injection** | `SwitchEngine::Deps` | il motore riceve audio, dock, orologio e osservatore: nei test sono finti |
| **Repository** | `ISettingsRepository` → `IniSettingsRepository` | persistenza sostituibile |
| **Command** | `CommandIds.h` + tabella in `Application` | ogni widget emette un comando, un solo handler lo esegue |
| **Template Method / Composite** | gerarchia `Widget` | ogni controllo sa disegnarsi; la finestra li tratta tutti allo stesso modo |
| **Composition root** | `Application` | unico punto che conosce tutte le classi concrete |

## Struttura

```
src/
  core/    modello, interfacce, strategie, politica di scelta, SwitchEngine   (portabile)
  ghub/    parser dei dati di batteria di G HUB                                (portabile)
  win/     implementazioni Windows: audio, registro, INI, G HUB, thread
  ui/      tema, grafica, widget, finestra, notifica, tray
  app/     Application (controller), risorse
tests/     test del nucleo con implementazioni finte delle interfacce
assets/    icone e logo
docs/      documentazione
```

## Estendere

**Nuovo modo di rilevare le cuffie** (es. un'altra API del produttore):

1. implementa `IConnectionStrategy` in `src/core/` (o in `src/win/` se serve Windows);
2. aggiungi il caso in `MakeStrategy()`;
3. scrivi un test in `tests/test_engine.cpp` con un finto `IDockSource`/`IAudioService`.

**Nuova regola di scelta** (es. priorità per orario): implementa `ISelectionPolicy` e passala al costruttore di `SwitchEngine`.

## Note e limiti

- Il cambio del dispositivo predefinito usa l'interfaccia COM **non documentata** `IPolicyConfig` (la stessa usata da molti strumenti di terze parti): un aggiornamento di Windows potrebbe romperla.
- Le notifiche non compaiono sopra i giochi in schermo intero *esclusivo*.
- Il rilevamento è a intervalli (1 s di default): non c'è un evento istantaneo per le cuffie Bluetooth/Xbox.

## Licenza

**Da definire prima di pubblicare.** Il progetto di partenza, [Logitech-Astro-AutoSwitcher](https://github.com/xAle33x/Logitech-Astro-AutoSwitcher), ha una licenza per uso personale non commerciale. Questo codice è una reimplementazione indipendente (nessun codice copiato), ma scegli una licenza consapevolmente e, se pubblichi, cita il progetto che ha ispirato l'idea.
