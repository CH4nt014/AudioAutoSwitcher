#include "ghub/GHubParser.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace aas::ghub {

namespace {

long long DaysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const long long era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + static_cast<long long>(doe) - 719468;
}

// Oggetto JSON con graffe bilanciate che inizia dopo `from` (massimo 2000 caratteri).
bool JsonBlock(const std::string& raw, size_t from, std::string& out) {
  const size_t open = raw.find('{', from);
  if (open == std::string::npos) return false;
  int depth = 0;
  const size_t limit = std::min(raw.size(), open + 2000);
  for (size_t i = open; i < limit; i++) {
    if (raw[i] == '{') depth++;
    else if (raw[i] == '}' && --depth == 0) { out = raw.substr(open, i - open + 1); return true; }
  }
  return false;
}

bool Field(const std::string& block, const char* name, std::string& value) {
  size_t p = block.find(std::string("\"") + name + "\"");
  if (p == std::string::npos) return false;
  p = block.find(':', p);
  if (p == std::string::npos) return false;
  p++;
  while (p < block.size() && std::isspace(static_cast<unsigned char>(block[p]))) p++;
  if (p < block.size() && block[p] == '"') p++;
  size_t e = p;
  while (e < block.size() && !std::strchr("\",}", block[e])) e++;
  value = block.substr(p, e - p);
  return !value.empty();
}

bool IsCharging(const std::string& block) {
  size_t p = block.find("\"isCharging\"");
  if (p == std::string::npos) return false;
  p = block.find(':', p);
  if (p == std::string::npos) return false;
  p++;
  while (p < block.size() && std::isspace(static_cast<unsigned char>(block[p]))) p++;
  return block.compare(p, 4, "true") == 0;
}

}  // namespace

bool ParseTime(std::string v, double& t) {
  const size_t a = v.find_first_not_of(" \t"), b = v.find_last_not_of(" \t");
  if (a == std::string::npos) return false;
  v = v.substr(a, b - a + 1);

  bool digits = v.size() >= 9 && v.size() <= 13;
  for (char c : v) if (!std::isdigit(static_cast<unsigned char>(c))) digits = false;
  if (digits) {
    long long n = std::strtoll(v.c_str(), nullptr, 10);
    if (n > 99999999999LL) n /= 1000;   // millisecondi
    t = static_cast<double>(n);
    return true;
  }

  int Y, M, D, h = 0, mi = 0;
  double s = 0;
  if (std::sscanf(v.c_str(), "%d-%d-%d%*[T ]%d:%d:%lf", &Y, &M, &D, &h, &mi, &s) < 3) return false;
  double offset = 0;
  const size_t tp = v.find_first_of("T ");
  if (tp != std::string::npos) {
    const size_t z = v.find_first_of("+-", tp + 1);
    if (z != std::string::npos) {   // fuso orario +HH:MM / -HHMM
      int oh = 0, om = 0;
      std::sscanf(v.c_str() + z + 1, "%d:%d", &oh, &om);
      if (om == 0 && v.size() - z - 1 == 4) { om = oh % 100; oh /= 100; }
      offset = (oh * 3600 + om * 60) * (v[z] == '-' ? -1 : 1);
    }
  }
  t = static_cast<double>(DaysFromCivil(Y, static_cast<unsigned>(M), static_cast<unsigned>(D))) * 86400 + h * 3600 + mi * 60 + s - offset;
  return true;
}

void ExtractSamples(const std::string& raw, const std::string& key, int rank, std::vector<Sample>& out) {
  const std::string needle = "\"" + key + "\"";
  size_t p = 0;
  while ((p = raw.find(needle, p)) != std::string::npos) {
    std::string block, timeText;
    double t = 0;
    if (JsonBlock(raw, p, block) && Field(block, "time", timeText) && ParseTime(timeText, t))
      out.push_back({t, rank, p, IsCharging(block)});
    p += needle.size();
  }
}

bool Latest(const std::vector<Sample>& samples, Sample& winner) {
  if (samples.empty()) return false;
  winner = *std::max_element(samples.begin(), samples.end(), [](const Sample& a, const Sample& b) {
    if (a.time != b.time) return a.time < b.time;
    if (a.rank != b.rank) return a.rank < b.rank;
    return a.offset < b.offset;
  });
  return true;
}

void ExtractBatteryKeys(const std::string& raw, std::set<std::string>& keys) {
  const std::string suffix = "/percentage";
  size_t p = 0;
  while ((p = raw.find("battery/", p)) != std::string::npos) {
    size_t e = p + 8;
    while (e < raw.size() && (std::isalnum(static_cast<unsigned char>(raw[e])) || std::strchr("_-./", raw[e]))) e++;
    const std::string key = raw.substr(p, e - p);
    if (key.size() > 19 && key.compare(key.size() - suffix.size(), suffix.size(), suffix) == 0) keys.insert(key);
    p = e;
  }
}

bool JsonGet(const std::string& t, const char* key, std::string& v) {
  size_t p = t.find(std::string("\"") + key + "\"");
  if (p == std::string::npos) return false;
  p = t.find(':', p);
  if (p == std::string::npos) return false;
  p++;
  while (p < t.size() && std::isspace(static_cast<unsigned char>(t[p]))) p++;
  v.clear();
  if (p < t.size() && t[p] == '"') {
    for (p++; p < t.size() && t[p] != '"'; p++) { if (t[p] == '\\' && p + 1 < t.size()) p++; v += t[p]; }
  } else {
    while (p < t.size() && !std::strchr(",}\r\n", t[p])) v += t[p++];
    while (!v.empty() && std::isspace(static_cast<unsigned char>(v.back()))) v.pop_back();
  }
  return true;
}

}  // namespace aas::ghub
