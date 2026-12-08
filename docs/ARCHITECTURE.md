# Architettura

## Principio

Il **nucleo** (`src/core`, `src/ghub`) contiene tutta la logica di dominio e **non include nessuna API Windows**. Dipende solo da interfacce (`core/Interfaces.h`); le implementazioni reali sono in `src/win`, quelle finte nei test. Per questo il nucleo si compila e si testa anche su Linux.

## Classi principali

```mermaid
classDiagram
  class SwitchEngine {
    +Tick() Target
    +Diagnose() String
  }
  class ISelectionPolicy { <<interface>> +Choose(SelectionInput) Target }
  class PreferredHeadsetPolicy
  class IConnectionStrategy { <<interface>> +Evaluate(Profile, bool) Reading }
  class PresenceStrategy
  class DockStrategy
  class IAudioService { <<interface>> }
  class IDockSource { <<interface>> }
  class IClock { <<interface>> }
  class IEngineObserver { <<interface>> }
  class WasapiAudioService
  class GHubDatabase
  class Application
  class EngineRunner
  class MainWindow
  class Widget { <<abstract>> +Draw() }

  SwitchEngine --> ISelectionPolicy
  SwitchEngine --> IConnectionStrategy
  SwitchEngine --> IAudioService
  SwitchEngine --> IDockSource
  SwitchEngine --> IClock
  SwitchEngine --> IEngineObserver
  PreferredHeadsetPolicy ..|> ISelectionPolicy
  PresenceStrategy ..|> IConnectionStrategy
  DockStrategy ..|> IConnectionStrategy
  DockStrategy --> IDockSource
  WasapiAudioService ..|> IAudioService
  GHubDatabase ..|> IDockSource
  Application ..|> IEngineObserver
  Application --> EngineRunner
  Application --> MainWindow
  EngineRunner --> SwitchEngine
  MainWindow o-- Widget
```

## Flusso di una valutazione (`SwitchEngine::Tick`)

1. Elenca le uscite audio attive.
2. Per ogni cuffia configurata, la sua **strategia** dice `Connected / Disconnected / Unknown`.
3. La **politica di scelta** trasforma la maschera delle cuffie collegate in un `Target`: altoparlanti, una cuffia, oppure attesa.
4. Se lo stato è cambiato, lo comunica agli osservatori (`OnStatus`).
5. Se il `Target` è cambiato, imposta i dispositivi **solo se Windows non l'ha già fatto**, costruisce un `SwitchEvent` (prima/dopo) e lo comunica (`OnSwitch`).

La notifica dipende dal **cambio di stato**, non da chi ha spostato il dispositivo: Windows e i driver spesso spostano l'audio da soli.

## Thread

| Thread | Cosa fa |
| --- | --- |
| UI | finestra, widget, notifica, tray, menu; legge/scrive `AppState` |
| Motore (`EngineRunner`) | chiama `SwitchEngine::Tick` ogni N secondi e quando cambiano i file di G HUB |

Il motore non tocca mai la UI: invia gli eventi all'`Application`, che li porta sul thread UI con `MainWindow::Post` (coda protetta da mutex + messaggio Windows). Lo stato dell'interfaccia (`AppState`) è modificato solo dal thread UI.

## Decisioni

- **Interfacce piccole e a misura di test** invece di un framework di mock: bastano le classi `fake::*` in `tests/Fakes.h`.
- **Un solo `Application` come composition root**: è l'unico file che include tutti i tipi concreti.
- **Widget con binding a funzioni** (`TextFn`, `BoolFn`, `IntFn`) invece di ereditare stato: la finestra costruisce i controlli una volta e i controlli leggono `AppState` a ogni disegno.
- **Strutture dati semplici** (`Settings`, `Profile`, `Target`): niente gerarchie dove non servono.
- **Nessuna logica nei widget**: emettono un comando e basta.
