#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <cstring>
#include "helper/Theme.h"   // Mode

// Persistent high-score store on LittleFS. Each game gets its OWN file under
// /cs3-arcade (e.g. /cs3-arcade/speed_tap.txt) holding that game's top-5 single
// and top-5 multiplayer scores. Multiplayer keeps BOTH players' scores (s1, s2)
// but ranks by their combined total. The leaderboard reads one game at a time.
//
// File format (first line = display name, then one entry per line):
//   Speed Tap
//   S 14
//   M 13 12
struct ScoreEntry {
  char game[20] = {0};
  int  s1   = 0;        // player 1 (single player uses only this)
  int  s2   = 0;        // player 2 (multiplayer only)
  bool used = false;
  int  total() const { return s1 + s2; }
};

namespace ScoreBoard {

inline constexpr int TOP = 5;
inline const char*   DIR = "/cs3-arcade";

struct GameFile {
  ScoreEntry single[TOP]; int ns = 0;
  ScoreEntry multi[TOP];  int nm = 0;
};

inline bool& mounted() { static bool m = false; return m; }

// --- helpers ---------------------------------------------------------------
inline void keyFromTitle(const char* title, char* out, size_t n) {
  size_t j = 0;
  for (size_t i = 0; title[i] && j < n - 1; i++) {
    char c = title[i];
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) out[j++] = c;
    else if (c == ' ' || c == '-') out[j++] = '_';
  }
  out[j] = 0;
}

inline void pathFor(const char* title, char* out, size_t n) {
  char key[24];
  keyFromTitle(title, key, sizeof(key));
  snprintf(out, n, "%s/%s.txt", DIR, key);
}

inline void insertTop(ScoreEntry* arr, int& n, const ScoreEntry& e) {
  if (n < TOP) { arr[n++] = e; return; }
  int lo = 0;                                          // replace the weakest if beaten
  for (int i = 1; i < TOP; i++) if (arr[i].total() < arr[lo].total()) lo = i;
  if (e.total() > arr[lo].total()) arr[lo] = e;
}

inline void sortDesc(ScoreEntry* a, int n) {
  for (int i = 1; i < n; i++) {
    ScoreEntry k = a[i];
    int j = i - 1;
    while (j >= 0 && a[j].total() < k.total()) { a[j + 1] = a[j]; j--; }
    a[j + 1] = k;
  }
}

inline void parse(File& f, GameFile& gf, char* nameOut, size_t nlen) {
  gf.ns = gf.nm = 0;
  if (nameOut) nameOut[0] = 0;
  if (!f) return;
  String first = f.readStringUntil('\n'); first.trim();
  if (nameOut) { strncpy(nameOut, first.c_str(), nlen - 1); nameOut[nlen - 1] = 0; }
  while (f.available()) {
    String line = f.readStringUntil('\n'); line.trim();
    if (line.length() < 2) continue;
    ScoreEntry e;
    e.used = true;
    if (nameOut) { strncpy(e.game, nameOut, sizeof(e.game) - 1); e.game[sizeof(e.game) - 1] = 0; }
    if (line[0] == 'S')      { e.s1 = atoi(line.c_str() + 2);                   if (gf.ns < TOP) gf.single[gf.ns++] = e; }
    else if (line[0] == 'M') { sscanf(line.c_str() + 2, "%d %d", &e.s1, &e.s2); if (gf.nm < TOP) gf.multi[gf.nm++]  = e; }
  }
}

inline void begin() {
  static bool done = false;
  if (done) return;
  done = true;
  mounted() = LittleFS.begin(true);          // format on first use if needed
  if (!mounted()) return;
  if (!LittleFS.exists(DIR)) LittleFS.mkdir(DIR);
}

// --- public API ------------------------------------------------------------
// Record a result for one game, updating only that game's file.
inline void record(Mode m, const char* title, int s1, int s2 = 0) {
  begin();
  if (!mounted()) return;

  char path[64];
  pathFor(title, path, sizeof(path));

  GameFile gf;
  char name[20] = {0};
  { File f = LittleFS.open(path, "r"); if (f) { parse(f, gf, name, sizeof(name)); f.close(); } }
  if (name[0] == 0) { strncpy(name, title, sizeof(name) - 1); name[sizeof(name) - 1] = 0; }

  ScoreEntry e;
  e.used = true; e.s1 = s1; e.s2 = s2;
  strncpy(e.game, name, sizeof(e.game) - 1); e.game[sizeof(e.game) - 1] = 0;
  if (m == Mode::Single) insertTop(gf.single, gf.ns, e);
  else                   insertTop(gf.multi,  gf.nm, e);

  File f = LittleFS.open(path, "w");
  if (!f) return;
  f.printf("%s\n", name);
  for (int i = 0; i < gf.ns; i++) f.printf("S %d\n", gf.single[i].s1);
  for (int i = 0; i < gf.nm; i++) f.printf("M %d %d\n", gf.multi[i].s1, gf.multi[i].s2);
  f.close();
}

// Top scores for one game + category, sorted by combined total, high -> low.
// Returns 0 when that game has no scores yet (caller shows an empty state).
inline int topForGame(const char* gameName, Mode m, ScoreEntry* out) {
  begin();
  if (!mounted()) return 0;
  char path[64];
  pathFor(gameName, path, sizeof(path));
  GameFile gf;
  char name[20];
  File f = LittleFS.open(path, "r");
  if (!f) return 0;
  parse(f, gf, name, sizeof(name));
  f.close();
  ScoreEntry* src = (m == Mode::Single) ? gf.single : gf.multi;
  int n           = (m == Mode::Single) ? gf.ns     : gf.nm;
  for (int i = 0; i < n; i++) out[i] = src[i];
  sortDesc(out, n);
  return n;
}

}  // namespace ScoreBoard
