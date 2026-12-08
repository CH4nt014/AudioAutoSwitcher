#include "core/SelectionPolicy.h"
#include "core/Text.h"
#include "ghub/GHubParser.h"
#include "mini_test.h"

using namespace aas;

TEST(short_name_extracts_parentheses) {
  CHECK(ShortName(L"Headset Earphone (Xbox Wireless Headset)") == L"Xbox Wireless Headset");
  CHECK(ShortName(L"Speakers (Realtek(R) Audio)") == L"Realtek(R) Audio");
  CHECK(ShortName(L"Astro A50 Voice") == L"Astro A50 Voice");
}

TEST(battery_name_is_readable) {
  CHECK(BatteryName(L"battery/a50/percentage") == L"A50");
  CHECK(BatteryName(L"battery/g_pro_x/percentage") == L"G Pro X");
}

TEST(device_matching_prefers_exact_then_substring) {
  std::vector<AudioDevice> l = {{L"1", L"Astro A50 Game"}, {L"2", L"Astro A50 Voice"}};
  AudioDevice d;
  CHECK(FindDevice(l, L"astro a50 voice", &d) && d.id == L"2");
  CHECK(FindDevice(l, L"A50 Game", &d) && d.id == L"1");
  CHECK(!FindDevice(l, L"Xbox", &d));
  CHECK(ResolveName(l, L"A50 Game") == L"Astro A50 Game");
  CHECK(ResolveName(l, L"Sconosciuto") == L"Sconosciuto");
}

TEST(selection_no_headset_means_speakers_or_waiting) {
  PreferredHeadsetPolicy p;
  CHECK(p.Choose({0, false, 0, {}}) == Target::Speakers());
  CHECK(p.Choose({0, true, 0, {}}) == Target::Waiting());
}

TEST(selection_single_headset_wins) {
  PreferredHeadsetPolicy p;
  CHECK(p.Choose({0b010, false, 0, {}}) == Target::Headset(1));
  CHECK(p.Choose({0b010, true, 0, {}}) == Target::Headset(1));   // dati mancanti altrove non bloccano
}

TEST(selection_multiple_uses_preferred_then_previous_then_first) {
  PreferredHeadsetPolicy p;
  CHECK(p.Choose({0b011, false, 1, {}}) == Target::Headset(1));
  CHECK(p.Choose({0b110, false, 0, Target::Headset(2)}) == Target::Headset(2));
  CHECK(p.Choose({0b110, false, 0, {}}) == Target::Headset(1));
}

TEST(ghub_parse_time_all_formats) {
  double t = 0;
  CHECK(ghub::ParseTime("2026-09-19T13:03:48Z", t)); CHECK_EQ((long long)t, 1789823028LL);
  CHECK(ghub::ParseTime("2026-09-19T15:03:48+02:00", t)); CHECK_EQ((long long)t, 1789823028LL);
  CHECK(ghub::ParseTime("2026-09-19T13:03:48.1234567Z", t)); CHECK_EQ((long long)t, 1789823028LL);
  CHECK(ghub::ParseTime("1789823028", t)); CHECK_EQ((long long)t, 1789823028LL);
  CHECK(ghub::ParseTime("1789823028123", t)); CHECK_EQ((long long)t, 1789823028LL);
  CHECK(!ghub::ParseTime("niente", t));
}

TEST(ghub_samples_and_latest) {
  const std::string db = "x\"battery/a50/percentage\":{\"percentage\":90,\"time\":\"2026-09-19T13:00:00Z\"}";
  const std::string wal = "y\"battery/a50/percentage\":{\"percentage\":89,\"time\":\"2026-09-19T13:05:00Z\",\"isCharging\":true}";
  std::vector<ghub::Sample> s;
  ghub::ExtractSamples(db, "battery/a50/percentage", 1, s);
  ghub::ExtractSamples(wal, "battery/a50/percentage", 2, s);
  CHECK_EQ(s.size(), 2u);
  ghub::Sample w;
  CHECK(ghub::Latest(s, w));
  CHECK(w.charging);
  CHECK_EQ(w.rank, 2);
  CHECK(!s[0].charging);
}

TEST(ghub_battery_keys_found) {
  std::set<std::string> keys;
  ghub::ExtractBatteryKeys("zz battery/a50/percentage zz battery/g915/percentage \"battery/short\"", keys);
  CHECK_EQ(keys.size(), 2u);
  CHECK(keys.count("battery/a50/percentage"));
}

TEST(json_get_reads_strings_numbers_bools) {
  const std::string j = "{ \"SpeakerName\": \"Speakers (X)\", \"PollSeconds\": 2, \"SwitchMicrophone\": true }";
  std::string v;
  CHECK(ghub::JsonGet(j, "SpeakerName", v) && v == "Speakers (X)");
  CHECK(ghub::JsonGet(j, "PollSeconds", v) && v == "2");
  CHECK(ghub::JsonGet(j, "SwitchMicrophone", v) && v == "true");
  CHECK(!ghub::JsonGet(j, "Manca", v));
}
