// Lettura dei dati di batteria di Logitech G HUB (settings.db / settings.db-wal).
// Solo parsing di testo: nessuna dipendenza da Windows.
#pragma once
#include <cstddef>
#include <set>
#include <string>
#include <vector>

namespace aas::ghub {

struct Sample {
  double time = 0;           // epoch UTC in secondi
  int rank = 0;              // 1 = settings.db, 2 = settings.db-wal (il WAL e' piu' recente)
  std::size_t offset = 0;    // posizione nel file: spareggio finale
  bool charging = false;     // "isCharging": true compare solo mentre la cuffia e' in carica
};

// G HUB scrive "time" come ISO 8601 oppure epoch Unix (secondi o millisecondi).
bool ParseTime(std::string value, double& epochSeconds);

// Aggiunge a `out` tutte le occorrenze della chiave (es. "battery/a50/percentage") con il loro blocco JSON.
void ExtractSamples(const std::string& raw, const std::string& key, int rank, std::vector<Sample>& out);

// Campione piu' recente: per tempo, poi WAL su DB, poi offset.
bool Latest(const std::vector<Sample>& samples, Sample& winner);

// Chiavi "battery/<dispositivo>/percentage" presenti nel testo.
void ExtractBatteryKeys(const std::string& raw, std::set<std::string>& keys);

// Lettura minimale di un valore da un JSON (usata per importare la vecchia configurazione dello script).
bool JsonGet(const std::string& text, const char* key, std::string& value);

}  // namespace aas::ghub
