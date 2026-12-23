// =============================================================================
// E1003 Smart Home Panel - interfejs (rysowanie + dotyk + stan nawigacji)
// Ekran: 1872 x 1404 (poziomo), 16 odcieni szarości.
// Plik nie zależy od id() ESPHome - dane wpisują do S[] lambdy z ha_entities.yaml.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cctype>
#include <cstdlib>
#include <string>
#include <vector>
#include "esphome/core/hal.h"
#include "esphome/core/time.h"
#include "esphome/components/display/display.h"
#include "entities_gen.h"
#include "icons_gen.h"

namespace ui {

using esphome::Color;
using esphome::display::BaseFont;
using esphome::display::Display;
using esphome::display::TextAlign;

// ---------- geometria ----------
constexpr int W = 1872, H = 1404, M = 32, G = 24;
constexpr int FOOT_H = 60;
constexpr uint32_t PENDING_TIMEOUT_MS = 30000;
constexpr uint32_t IDLE_HOME_MS = 180000;

// ---------- kolory (16 poziomów szarości) ----------
// Motyw JASNY (ePaper): białe tło, czarne/ciemnoszare elementy.
static const Color C_BG(255, 255, 255);
static const Color C_ACT(0, 0, 0);           // aktywny kafelek: czarne wypełnienie
static const Color C_INACT(255, 255, 255);   // nieaktywny: białe tło + obramowanie
static const Color C_NAV(255, 255, 255);     // nawigacja / kafelki informacyjne: białe + obramowanie
static const Color C_BORDER(30, 30, 30);     // obramowanie
static const Color C_BORDER_DIM(140, 140, 140);  // obramowanie elementu niedostępnego
static const Color C_BAR(60, 60, 60);        // paski komunikatów w stopce
static const Color C_TXT_ACT(255, 255, 255); // tekst na czarnym tle
static const Color C_TXT_INACT(0, 0, 0);
static const Color C_TXT_DIM(105, 105, 105); // tekst pomocniczy / wyłączony (ciemnoszary)
static const Color C_WHITE(255, 255, 255);
static const Color C_BLACK(0, 0, 0);
static const Color C_FG(0, 0, 0);            // domyślny kolor tekstu i ikon

struct Fonts {
  BaseFont *clock, *xl, *l, *m, *s, *xs, *ic_l, *ic_m, *ic_s, *temp;
};

// ---------- dane z HA ----------
enum Field { F_POS, F_CUR, F_TGT, F_NUM, F_TMIN, F_TMAX, F_TSTEP, F_FEAT };
enum TextField { T_ACTION, T_FAN, T_LEVEL, T_ADVICE, T_MODES, T_UNIT };
struct EntState {
  std::string state;
  float pos = NAN, cur = NAN, tgt = NAN, num = NAN, tmin = NAN, tmax = NAN, tstep = NAN, feat = NAN;
  std::string action, fan;
  std::string level, advice, modes, unit;  // Airly: level/advice; climate: hvac_modes; sensor: unit_of_measurement
  bool got = false;
};
inline EntState S[ENT_COUNT];

// ---------- stan UI ----------
enum Page {
  P_HOME, P_SALON, P_SYPIALNIA, P_BIANKA, P_MILENA, P_LAZIENKA, P_OGROD, P_GOSP,
  P_COVERS, P_ACS, P_COVER_DETAIL, P_CLIMATE_DETAIL, P_CONFIRM, P_VAC_DETAIL, P_DIAG,
  P_WIENIA, P_AIR   // iteracja 5: termostat Wienia, jakość powietrza Airly
};
inline Page page = P_HOME, back_page = P_HOME;
inline Ent detail_ent = ENT_COUNT, confirm_ent = ENT_COUNT, pending_ent = ENT_COUNT;
inline std::string confirm_label, pending_text;
inline uint32_t pending_ms = 0, last_touch_ms = 0;
inline bool ha_connected = false;

enum ActKind {
  A_NONE, A_NAV, A_BACK, A_OPEN_COVER, A_OPEN_CLIMATE, A_CONFIRM, A_CONFIRM_YES, A_CONFIRM_NO,
  A_TOGGLE, A_COVER_CMD, A_CLIMATE_TEMP, A_CLIMATE_POWER, A_OPEN_VAC, A_VAC_CMD, A_NOTICE, A_DIAG, A_CLIMATE_MODE
};
struct Act {
  ActKind kind = A_NONE;
  Ent ent = ENT_COUNT;
  int arg = 0;
  float val = 0;
  Page page = P_HOME;
  std::string label;
  ActKind inner = A_NONE;  // dla A_CONFIRM: akcja wykonywana po potwierdzeniu
  std::string title;       // dla A_CONFIRM: pytanie na ekranie potwierdzenia
  std::string mode;        // dla A_CLIMATE_MODE: hvac_mode HA (off / heat / heat_cool / auto)
};
struct Hit {
  int x, y, w, h;
  Act act;
};
inline std::vector<Hit> hits;
inline ActKind pending_kind = A_NONE;  // rodzaj akcji oczekującej na potwierdzenie z HA (patrz clear_pending / set_num)
inline Act confirm_act;  // akcja czekająca na potwierdzenie
inline std::string confirm_title;
inline int diag_x = -1, diag_y = -1;  // ostatni dotyk (po transformacji) na ekranie diagnostycznym
inline int diag_rx = -1, diag_ry = -1;  // ten sam dotyk surowo (znormalizowany do 1872 x 1404, bez transformacji)

// ---- Transformacja osi dotyku (ustawiana w czasie pracy; zapisywana w pamięci urządzenia) ----
// Bity: 1 = swap_xy, 2 = mirror_x, 4 = mirror_y. Kolejność jak w ESPHome: najpierw swap, potem lustro.
// Tryb 0 = współrzędne GT911 bez zmian. Wartość domyślna ustawiana z YAML (substitution touch_mode_default).
inline int touch_mode = 0;
inline bool touch_mode_dirty = false;  // true -> YAML zapisuje touch_mode do pamięci (restore_value)
// Kalibracja z ekranu diagnostyki: 0 = czekam na LG, 1 = czekam na PG, 2 = zakończona, 3 = nieudana
inline int cal_stage = 0;
inline float cal_fx1 = 0, cal_fy1 = 0;  // surowy ułamek pierwszego punktu (LG)
inline void map_touch(int rx, int ry, int &x, int &y, int mode = -1) {
  if (mode < 0) mode = touch_mode;
  float fx = (float) rx / (float) W, fy = (float) ry / (float) H;
  if (mode & 1) std::swap(fx, fy);
  if (mode & 2) fx = 1.0f - fx;
  if (mode & 4) fy = 1.0f - fy;
  x = std::min(W - 1, std::max(0, (int) (fx * W)));
  y = std::min(H - 1, std::max(0, (int) (fy * H)));
}
inline std::string touch_mode_str(int m) {
  return std::string("swap_xy=") + ((m & 1) ? "true" : "false") + "  mirror_x=" + ((m & 2) ? "true" : "false") +
         "  mirror_y=" + ((m & 4) ? "true" : "false");
}
// Dwa dotknięcia (LG, PG) wystarczą do wyznaczenia swap_xy / mirror_x / mirror_y. Zwraca -1 gdy odczyt jest niespójny.
inline int calibrate_from(float ax, float ay, float bx, float by) {
  float dx = std::fabs(bx - ax), dy = std::fabs(by - ay);
  bool swap = dy > dx;
  float p1 = swap ? ay : ax, p2 = swap ? by : bx;  // oś, która po transformacji stanie się osią X
  float q1 = swap ? ax : ay, q2 = swap ? bx : by;  // oś Y
  if (std::fabs(p2 - p1) < 0.4f || std::fabs(q2 - q1) > 0.3f) return -1;
  int mode = swap ? 1 : 0;
  if (p1 > p2) mode |= 2;  // LG ma mieć mniejsze X niż PG
  if (q1 > 0.5f) mode |= 4;  // górny róg ma mieć małe Y
  return mode;
}

inline bool pending_active() { return pending_ent != ENT_COUNT; }

// ---------- filtr odświeżeń ePaper dla danych widocznych tylko na wybranych ekranach (iteracja 5) ----------
// set_state / set_num / set_text zawsze zapisują nowe dane, ale zwracają true (=> odświeżenie ekranu) tylko wtedy, gdy zmiana
// jest widoczna na aktualnym ekranie. Dzięki temu np. ciśnienie z Airly nie wymusza pełnego odświeżenia ePaper na HOME.
// Po wejściu na ekran szczegółów nawigacja odświeża ekran od razu i rysuje już zapisane dane.
// field: -1 = stan/liczba, w przeciwnym razie wartość TextField.
inline bool summer();
inline bool refresh_relevant(Ent e, int field) {
  switch (e) {
    case E_AIR_PM1: case E_AIR_PM10: case E_AIR_TEMP: case E_AIR_HUM: case E_AIR_PRESS: return page == P_AIR;
    case E_AIR_CAQI: return field == T_ADVICE ? page == P_AIR : (page == P_HOME || page == P_AIR);
    case E_ENERGY_MONTH: return page == P_HOME && !summer();   // tylko kafelek "Pobór mocy" (ukryty w sezonie basenu)
    case E_TEMP_WIENIA: return page == P_HOME || page == P_WIENIA;
    case E_WIENIA: return field == T_MODES ? page == P_WIENIA : (page == P_HOME || page == P_WIENIA);
    default: return true;
  }
}

// ---------- polityka odświeżania ePaper ----------
// Każde odświeżenie w trybie szarości to pełny GC16 (miganie ~1-2 s), więc zmiany w tle są ograniczane:
//  - "szybkie" (zmiana stanu urządzenia, potwierdzenie polecenia, nastawa): min. FAST_MIN_MS od ostatniego odświeżenia,
//  - "wolne" (odczyty czujników, pozycje, moc): min. SLOW_MIN_MS od ostatniego odświeżenia.
// Dotyk i nawigacja odświeżają od razu (poza tą polityką).
constexpr uint32_t FAST_MIN_MS = 15000, SLOW_MIN_MS = 180000, BG_SETTLE_MS = 5000;
inline bool fast_pending = false;
inline uint32_t last_refresh_ms = 0;
inline uint32_t bg_refresh_delay() {
  uint32_t now = millis();
  uint32_t min_gap = fast_pending ? FAST_MIN_MS : SLOW_MIN_MS;
  uint32_t due = last_refresh_ms == 0 ? now + BG_SETTLE_MS : last_refresh_ms + min_gap;
  uint32_t d = (int32_t) (due - now) > 0 ? due - now : 0;
  return d < BG_SETTLE_MS ? BG_SETTLE_MS : d;
}

// komunikaty krótkotrwałe (np. blokada sterowania) pokazywane w stopce
inline std::string notice_text;
inline uint32_t notice_ms = 0;
inline void notice(const std::string &t) { notice_text = t; notice_ms = millis(); }
inline bool notice_active() { return !notice_text.empty() && millis() - notice_ms < 8000; }
inline bool wifi_ok = true;

inline long iso_to_epoch(const std::string &s);

inline void clear_pending(Ent e, bool state_change) {
  if (e != pending_ent) return;
  if (e == E_VACUUM && !state_change) return;  // robot: potwierdza dopiero zmiana STANU (nie bateria/atrybuty)
  pending_ent = ENT_COUNT;
  pending_kind = A_NONE;
  pending_text.clear();
  fast_pending = true;  // potwierdzenie z HA -> szybkie odświeżenie
}
inline bool set_state(Ent e, const std::string &v) {
  EntState &s = S[e];
  bool ch = !s.got || s.state != v;
  if (e == E_PRALKA_REMAINING && s.got && ch) {  // data końca prania dryfuje o sekundy - ignoruj zmiany < 2 min
    long a = iso_to_epoch(s.state), b = iso_to_epoch(v);
    if (a > 0 && b > 0 && std::labs(a - b) < 120) ch = false;
  }
  s.got = true;
  if (ch || s.state.empty()) s.state = v;
  if (ch) {
    fast_pending = true;
    if (!(e == pending_ent && pending_kind == A_CLIMATE_TEMP)) clear_pending(e, true);
  }
  return ch && refresh_relevant(e, -1);
}
inline bool set_num(Ent e, Field f, float x, float eps) {
  EntState &s = S[e];
  float &d = f == F_POS ? s.pos : f == F_CUR ? s.cur : f == F_TGT ? s.tgt : f == F_TMIN ? s.tmin : f == F_TMAX ? s.tmax
           : f == F_TSTEP ? s.tstep : f == F_FEAT ? s.feat : s.num;
  bool ch = (std::isnan(d) != std::isnan(x)) || (!std::isnan(x) && std::fabs(d - x) >= eps);
  if (ch || std::isnan(d)) d = x;  // drobne zmiany nie nadpisują wartości - brak "pełzania" poniżej progu eps
  if (ch) {
    if (f == F_TGT) fast_pending = true;
    // Nastawę temperatury potwierdza WYŁĄCZNIE zmiana atrybutu 'temperature' (F_TGT) z HA, a zmianę trybu - zmiana stanu
    // encji. Zmiana odczytu (current_temperature) lub zakresu nie jest potwierdzeniem polecenia.
    bool not_confirming = e == pending_ent && ((pending_kind == A_CLIMATE_TEMP && f != F_TGT) || pending_kind == A_CLIMATE_MODE);
    if (!not_confirming) clear_pending(e, false);
  }
  return ch && refresh_relevant(e, -1);
}

inline bool set_text(Ent e, TextField f, const std::string &v) {
  std::string &d = f == T_ACTION ? S[e].action : f == T_FAN ? S[e].fan : f == T_LEVEL ? S[e].level
                 : f == T_ADVICE ? S[e].advice : f == T_MODES ? S[e].modes : S[e].unit;
  bool ch = d != v;
  d = v;
  return ch && refresh_relevant(e, (int) f);
}

// ---------- sezon (basen), czas, kontekst rysowania ----------
inline int season_mode = 0;  // 0 = auto (maj-wrzesień), 1 = lato, 2 = zima (ręcznie z encji select na panelu)
inline int cur_month = 1;
inline long now_ts = 0;
inline Display *g_it = nullptr;
inline const struct Fonts *g_F = nullptr;
inline bool summer() { return season_mode == 1 || (season_mode == 0 && cur_month >= 5 && cur_month <= 9); }

// ISO 8601 ("2026-11-23T15:30:00+00:00", z 'Z' lub ułamkiem sekund) -> epoch UTC; -1 gdy błąd.
inline long iso_to_epoch(const std::string &s) {
  int Y, Mo, D, h, mi, se, n = 0;
  if (sscanf(s.c_str(), "%d-%d-%dT%d:%d:%d%n", &Y, &Mo, &D, &h, &mi, &se, &n) < 6 || n == 0) return -1;
  const char *p = s.c_str() + n;
  if (*p == '.') { p++; while (*p >= '0' && *p <= '9') p++; }
  long off = 0;
  if (*p == '+' || *p == '-') {
    int oh = 0, om = 0;
    if (sscanf(p + 1, "%d:%d", &oh, &om) < 1) return -1;
    off = (oh * 3600L + om * 60L) * (*p == '-' ? -1 : 1);
  }
  // days_from_civil (Howard Hinnant)
  int y = Y - (Mo <= 2);
  long era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = (unsigned) (y - era * 400);
  unsigned doy = (153 * (Mo + (Mo > 2 ? -3 : 9)) + 2) / 5 + D - 1;
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  long days = era * 146097 + (long) doe - 719468;
  return days * 86400L + h * 3600L + mi * 60L + se - off;
}

// ---------- pomocnicze ----------
inline bool configured(Ent e) { return e != ENT_COUNT && ENT_ID[e][0] != '\0'; }
inline bool st_ok(Ent e) {
  const EntState &s = S[e];
  return s.got && !s.state.empty() && s.state != "unavailable" && s.state != "unknown";
}
inline bool is_on(Ent e) {
  if (!st_ok(e)) return false;
  const std::string &s = S[e].state;
  return s != "off" && s != "standby" && s != "idle";
}
inline std::string fnum(float v, int dec, const char *suffix = "") {
  if (std::isnan(v)) return "—";
  char b[32];
  snprintf(b, sizeof b, "%.*f%s", dec, v, suffix);
  for (char *p = b; *p; p++)
    if (*p == '.') *p = ',';
  return b;
}
inline std::string fit(Display &it, BaseFont *f, std::string t, int maxw) {
  int x1, y1, w, h;
  it.get_text_bounds(0, 0, t.c_str(), f, TextAlign::TOP_LEFT, &x1, &y1, &w, &h);
  if (w <= maxw) return t;
  while (t.size() > 1) {
    // usuń ostatni znak UTF-8 w całości: bajty kontynuacji (10xxxxxx) razem z bajtem wiodącym
    while (!t.empty()) {
      uint8_t c = static_cast<uint8_t>(t.back());
      t.pop_back();
      if ((c & 0xC0) != 0x80) break;
    }
    std::string c = t + "…";
    it.get_text_bounds(0, 0, c.c_str(), f, TextAlign::TOP_LEFT, &x1, &y1, &w, &h);
    if (w <= maxw) return c;
  }
  return t;
}
inline void add_hit(int x, int y, int w, int h, Act a) { hits.push_back({x, y, w, h, std::move(a)}); }

inline void rrect(Display &it, int x, int y, int w, int h, int r, Color c) {
  it.filled_rectangle(x + r, y, w - 2 * r, h, c);
  it.filled_rectangle(x, y + r, w, h - 2 * r, c);
  it.filled_circle(x + r, y + r, r, c);
  it.filled_circle(x + w - r - 1, y + r, r, c);
  it.filled_circle(x + r, y + h - r - 1, r, c);
  it.filled_circle(x + w - r - 1, y + h - r - 1, r, c);
}
inline void rrect_border(Display &it, int x, int y, int w, int h, int r, int b, Color border, Color fill) {
  rrect(it, x, y, w, h, r, border);
  rrect(it, x + b, y + b, w - 2 * b, h - 2 * b, std::max(r - b, 2), fill);
}

enum class Look { ACTIVE, INACTIVE, NAV, UNAVAIL, ERROR };
struct TileText {
  std::string name, status, value, info1, info2;  // info1/info2: dodatkowe dane w prawym górnym rogu dużego kafelka
  const char *icon = ICON_HELP_CIRCLE_OUTLINE;
  Look look = Look::INACTIVE;
};
inline void look_colors(Look l, Color &fill, Color &fg, Color &dim) {
  switch (l) {
    case Look::ACTIVE: fill = C_ACT; fg = C_TXT_ACT; dim = Color(205, 205, 205); break;
    case Look::NAV: fill = C_NAV; fg = C_FG; dim = Color(75, 75, 75); break;
    case Look::UNAVAIL: fill = C_INACT; fg = C_TXT_DIM; dim = C_TXT_DIM; break;
    case Look::ERROR: fill = C_INACT; fg = C_FG; dim = Color(60, 60, 60); break;
    default: fill = C_INACT; fg = C_FG; dim = Color(75, 75, 75); break;
  }
}

// Karta kafelka: ACTIVE = pełna czerń bez ramki; pozostałe = białe tło + ramka (ERROR: gruba ramka, UNAVAIL: szara).
inline void card(Display &it, int x, int y, int w, int h, int r, Look l, Color fill) {
  switch (l) {
    case Look::ACTIVE: rrect(it, x, y, w, h, r, fill); break;
    case Look::UNAVAIL: rrect_border(it, x, y, w, h, r, 4, C_BORDER_DIM, fill); break;
    case Look::ERROR: rrect_border(it, x, y, w, h, r, 9, C_BORDER, fill); break;
    default: rrect_border(it, x, y, w, h, r, 4, C_BORDER, fill); break;
  }
}

inline bool fits(Display &it, BaseFont *f, const std::string &t, int maxw) {
  int x1, y1, w, h;
  it.get_text_bounds(0, 0, t.c_str(), f, TextAlign::TOP_LEFT, &x1, &y1, &w, &h);
  return w <= maxw;
}

inline BaseFont *pick(Display &it, BaseFont *big, BaseFont *small, const std::string &t, int maxw) {
  return fits(it, big, t, maxw) ? big : small;
}

// Mały kafelek (ekran HOME) 434 x ~258
inline void tile_small(Display &it, const Fonts &F, int x, int y, int w, int h, const TileText &t) {
  Color fill, fg, dim;
  look_colors(t.look, fill, fg, dim);
  card(it, x, y, w, h, 22, t.look, fill);
  it.print(x + 26, y + 18, F.ic_m, fg, TextAlign::TOP_LEFT, t.icon);
  if (!t.value.empty()) it.print(x + w - 26, y + 22, F.l, fg, TextAlign::TOP_RIGHT, fit(it, F.l, t.value, w - 140).c_str());
  it.print(x + 26, y + h - 20 - 32 - 8, F.m, fg, TextAlign::BOTTOM_LEFT, fit(it, F.m, t.name, w - 52).c_str());
  std::string st = t.status;
  if (!t.info1.empty() && fits(it, F.s, st + " · " + t.info1, w - 52)) st += " · " + t.info1;
  it.print(x + 26, y + h - 18, F.s, dim, TextAlign::BOTTOM_LEFT, fit(it, F.s, st, w - 52).c_str());
}

// Kafelek pomieszczenia na HOME: ikona (lewy góra), dodatkowa wartość (prawy góra), duża temperatura, nazwa.
inline void tile_room(Display &it, const Fonts &F, int x, int y, int w, int h, const char *name, const char *icon,
                      const std::string &temp, const std::string &sec_val, const std::string &sec_label) {
  card(it, x, y, w, h, 22, Look::NAV, C_NAV);
  it.print(x + 26, y + 16, F.ic_m, C_FG, TextAlign::TOP_LEFT, icon);
  if (!sec_val.empty()) {
    it.print(x + w - 26, y + 12, F.m, C_FG, TextAlign::TOP_RIGHT, fit(it, F.m, sec_val, w - 150).c_str());
    it.print(x + w - 26, y + 58, F.xs, Color(75, 75, 75), TextAlign::TOP_RIGHT, sec_label.c_str());
  }
  if (!temp.empty()) it.print(x + 26, y + h - 72, F.temp, C_FG, TextAlign::BOTTOM_LEFT, temp.c_str());
  it.print(x + 26, y + h - 18, F.m, C_FG, TextAlign::BOTTOM_LEFT, fit(it, F.m, name, w - 52).c_str());
}

// Duży kafelek (strony pomieszczeń) 586 x 554
inline void tile_big(Display &it, const Fonts &F, int x, int y, int w, int h, const TileText &t) {
  Color fill, fg, dim;
  look_colors(t.look, fill, fg, dim);
  card(it, x, y, w, h, 30, t.look, fill);
  it.print(x + 32, y + 28, F.ic_l, fg, TextAlign::TOP_LEFT, t.icon);
  if (!t.info1.empty()) it.print(x + w - 32, y + 36, F.m, fg, TextAlign::TOP_RIGHT, fit(it, F.m, t.info1, w - 190).c_str());
  if (!t.info2.empty()) it.print(x + w - 32, y + 96, F.m, dim, TextAlign::TOP_RIGHT, fit(it, F.m, t.info2, w - 190).c_str());
  if (!t.value.empty()) {  // długa wartość (np. PM2.5 "62 µg/m³" w sezonie smogowym) spada na mniejszy font zamiast być ucinana (f_xl nie ma "…")
    BaseFont *vf = pick(it, F.xl, F.l, t.value, w - 64);
    it.print(x + 32, y + (vf == F.xl ? 175 : 200), vf, fg, TextAlign::TOP_LEFT, fit(it, vf, t.value, w - 64).c_str());
  }
  BaseFont *nf = pick(it, F.l, F.m, t.name, w - 64);
  BaseFont *sf = pick(it, F.m, F.s, t.status, w - 64);
  it.print(x + 32, y + h - 28 - 44 - 10, nf, fg, TextAlign::BOTTOM_LEFT, fit(it, nf, t.name, w - 64).c_str());
  it.print(x + 32, y + h - 24, sf, dim, TextAlign::BOTTOM_LEFT, fit(it, sf, t.status, w - 64).c_str());
}

// ---------- teksty stanu ----------
inline std::string mode_pl(const std::string &s) {
  if (s == "off") return "Wyłączona";
  if (s == "cool") return "Chłodzenie";
  if (s == "heat") return "Grzanie";
  if (s == "auto" || s == "heat_cool") return "Auto";
  if (s == "dry") return "Osuszanie";
  if (s == "fan_only") return "Wentylator";
  return s;
}
inline std::string cover_text(Ent e) {
  if (!st_ok(e)) return "Niedostępna";
  const std::string &s = S[e].state;
  if (s == "open") return (!std::isnan(S[e].pos) && S[e].pos < 99.5f) ? "Otwarta " + fnum(S[e].pos, 0, "%") : "Otwarta";
  if (s == "closed") return "Zamknięta";
  if (s == "opening") return "Otwiera się…";
  if (s == "closing") return "Zamyka się…";
  return s;
}
inline bool cover_open(Ent e) { return st_ok(e) && (S[e].state == "open" || S[e].state == "opening"); }

struct Lim { float lo, hi, step; };
inline Lim lim_for(Ent e) {
  if (e == E_HEATING) return {10, 30, 0.5f};
  if (e == E_DHW) return {30, 65, 1};
  if (e == E_WIENIA) return {5, 30, 0.5f};   // domyślny krok 0,5°C; nadpisywany atrybutami min_temp/max_temp/target_temp_step z HA
  return {16, 30, 1};
}
inline std::string climate_status(Ent e) {
  if (!st_ok(e)) return "Niedostępna";
  std::string s = mode_pl(S[e].state);
  if (S[e].state != "off" && !std::isnan(S[e].tgt)) s += " → " + fnum(S[e].tgt, 0, "°");
  return s;
}

// ---------- pralka (LG ThinQ) ----------
struct Washer {
  bool running = false, paused = false, known = false;
  std::string stage;
  int remain_min = -1;  // -1 = brak / nieaktualne
};
inline Washer washer_info(Ent power, Ent status, Ent remaining) {
  Washer w;
  const std::string &st = S[status].state;
  bool sok = st_ok(status);
  static const char *const ACTIVE[][2] = {
      {"running", "Pranie"}, {"prewash", "Pranie wstępne"}, {"soaking", "Moczenie"}, {"rinsing", "Płukanie"},
      {"rinse_hold", "Płukanie (przerwa)"}, {"spinning", "Wirowanie"}, {"drying", "Suszenie"}, {"detecting", "Ważenie prania"},
      {"dispensing", "Dozowanie"}, {"detergent_amount", "Dozowanie"}, {"steam_softening", "Para"}, {"refreshing", "Odświeżanie"},
      {"add_drain", "Spust wody"}, {"cool_down", "Chłodzenie"}};
  if (sok) {
    w.known = true;
    for (auto &a : ACTIVE)
      if (st == a[0]) { w.running = true; w.stage = a[1]; }
    if (st == "pause") { w.paused = true; w.stage = "Pauza"; }
    else if (st == "end") w.stage = "Zakończone";
    else if (st == "error") w.stage = "Błąd";
    else if (st == "reserved") w.stage = "Zaprogramowane";
    else if (st == "power_off" || st == "initial") w.stage = "Nie pracuje";
    else if (!w.running && w.stage.empty()) w.stage = st;
  } else if (!std::isnan(S[power].num) && S[power].num > 5.0f) {
    w.running = true;  // brak statusu z LG - ocena po poborze mocy
    w.stage = "Pracuje";
  } else {
    w.stage = "Nie pracuje";
  }
  // czas do końca: tylko gdy pralka pracuje/pauza i data jest w przyszłości (maks. 24 h)
  if ((w.running || w.paused) && st_ok(remaining) && now_ts > 0) {
    long end = iso_to_epoch(S[remaining].state);
    if (end > 0) {
      long d = end - now_ts;
      if (d > 0 && d <= 24 * 3600L) w.remain_min = (int) ((d + 59) / 60);
    }
  }
  return w;
}
inline std::string fmt_remaining(int m) {
  if (m < 0) return "";
  char b[24];
  if (m < 60) snprintf(b, sizeof b, "%d min", m);
  else snprintf(b, sizeof b, "%d:%02d h", m / 60, m % 60);
  return b;
}
struct Wx { const char *icon; const char *pl; };
inline Wx weather_map(const std::string &s) {
  if (s == "sunny") return {ICON_WEATHER_SUNNY, "Słonecznie"};
  if (s == "clear-night") return {ICON_WEATHER_NIGHT, "Pogodnie"};
  if (s == "partlycloudy") return {ICON_WEATHER_PARTLY_CLOUDY, "Częściowe zachmurzenie"};
  if (s == "cloudy") return {ICON_WEATHER_CLOUDY, "Pochmurno"};
  if (s == "fog") return {ICON_WEATHER_FOG, "Mgła"};
  if (s == "hail") return {ICON_WEATHER_HAIL, "Grad"};
  if (s == "lightning") return {ICON_WEATHER_LIGHTNING, "Burza"};
  if (s == "lightning-rainy") return {ICON_WEATHER_LIGHTNING_RAINY, "Burza z deszczem"};
  if (s == "pouring") return {ICON_WEATHER_POURING, "Ulewa"};
  if (s == "rainy") return {ICON_WEATHER_RAINY, "Deszcz"};
  if (s == "snowy") return {ICON_WEATHER_SNOWY, "Śnieg"};
  if (s == "snowy-rainy") return {ICON_WEATHER_SNOWY_RAINY, "Deszcz ze śniegiem"};
  if (s == "windy" || s == "windy-variant") return {ICON_WEATHER_WINDY, "Wietrznie"};
  return {ICON_ALERT_CIRCLE_OUTLINE, s.c_str()};
}

// ---------- teksty z HA: czyszczenie pod kątem glifów fontu ----------
// Font panelu zawiera tylko określony zestaw znaków (patrz tools/gen.py). Znaki spoza zestawu zamieniamy na '?'
// (cudzysłowy typograficzne pomijamy), żeby nie powstawały puste miejsca/„tofu” w tekstach z HA (porada Airly, jednostki).
inline bool glyph_ok(uint32_t cp) {
  if (cp >= 0x20 && cp <= 0x7E) {
    switch (cp) {
      case '"': case '\'': case '$': case '^': case '`': case '{': case '|': case '}': case '~': case '\\': return false;
      default: return true;
    }
  }
  switch (cp) {
    case 0xB0: case 0xB5: case 0xB3: case 0xB7: case 0x2013: case 0x2014: case 0x2026: case 0x2022: case 0x2192:
    case 0x104: case 0x105: case 0x106: case 0x107: case 0x118: case 0x119: case 0x141: case 0x142: case 0x143: case 0x144:
    case 0xD3: case 0xF3: case 0x15A: case 0x15B: case 0x179: case 0x17A: case 0x17B: case 0x17C: return true;
    default: return false;
  }
}
inline std::string sanitize(const std::string &in) {
  std::string out;
  for (size_t i = 0; i < in.size();) {
    unsigned char c = (unsigned char) in[i];
    int n = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
    if (i + n > in.size()) n = (int) (in.size() - i);
    uint32_t cp = c;
    if (n == 2) cp = ((c & 0x1F) << 6) | (in[i + 1] & 0x3F);
    else if (n == 3) cp = ((c & 0x0F) << 12) | ((in[i + 1] & 0x3F) << 6) | (in[i + 2] & 0x3F);
    else if (n == 4) cp = ((c & 0x07) << 18) | ((in[i + 1] & 0x3F) << 12) | ((in[i + 2] & 0x3F) << 6) | (in[i + 3] & 0x3F);
    if (cp == '\n' || cp == '\r' || cp == '\t') out += ' ';
    else if (cp >= 0x2018 && cp <= 0x201F) { /* cudzysłowy typograficzne - pomijane */ }
    else if (n == 1 && cp < 0x20) { /* znaki sterujące - pomijane */ }
    else if (glyph_ok(cp)) out.append(in, i, n);
    else out += '?';
    i += n;
  }
  return out;
}
// Zawijanie tekstu do szerokości maxw (po słowach; słowo dłuższe niż linia jest dzielone w granicach znaków UTF-8).
inline std::vector<std::string> wrap_text(Display &it, BaseFont *f, const std::string &text, int maxw) {
  std::vector<std::string> lines;
  std::string cur;
  auto fits_w = [&](const std::string &t) {
    int x1, y1, w, h;
    it.get_text_bounds(0, 0, t.c_str(), f, TextAlign::TOP_LEFT, &x1, &y1, &w, &h);
    return w <= maxw;
  };
  size_t i = 0;
  while (i < text.size()) {
    while (i < text.size() && text[i] == ' ') i++;
    size_t j = i;
    while (j < text.size() && text[j] != ' ') j++;
    if (j == i) break;
    std::string word = text.substr(i, j - i);
    i = j;
    std::string cand = cur.empty() ? word : cur + " " + word;
    if (fits_w(cand)) { cur = cand; continue; }
    if (!cur.empty()) { lines.push_back(cur); cur.clear(); }
    std::string piece;
    for (size_t pos = 0; pos < word.size();) {
      unsigned char c = (unsigned char) word[pos];
      size_t n = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : 4;
      if (pos + n > word.size()) n = word.size() - pos;
      std::string t = piece + word.substr(pos, n);
      if (!fits_w(t) && !piece.empty()) { lines.push_back(piece); piece.clear(); continue; }
      piece = t;
      pos += n;
    }
    cur = piece;
  }
  if (!cur.empty()) lines.push_back(cur);
  return lines;
}

// ---------- jakość powietrza (Airly CAQI) ----------
// Skala Airly CAQI: 0-25 bardzo niski, 25-50 niski, 50-75 średni, 75-100 wysoki, 100-125 bardzo wysoki, >125 ekstremalny.
enum AirCat { AQ_VERY_LOW, AQ_LOW, AQ_MEDIUM, AQ_HIGH, AQ_VERY_HIGH, AQ_EXTREME };
inline bool caqi_valid(float v) { return !std::isnan(v) && v >= 0.0f && v <= 999.0f; }
inline int caqi_cat_value(float v) {
  return v <= 25 ? AQ_VERY_LOW : v <= 50 ? AQ_LOW : v <= 75 ? AQ_MEDIUM : v <= 100 ? AQ_HIGH : v <= 125 ? AQ_VERY_HIGH : AQ_EXTREME;
}
// Atrybut 'level' integracji Airly ("very low", "low", "medium", "high", "very high", "extreme"); -1 = brak / nieznany.
inline int caqi_cat_level(std::string l) {
  for (auto &c : l) c = c == '_' ? ' ' : (char) std::tolower((unsigned char) c);
  if (l == "very low") return AQ_VERY_LOW;
  if (l == "low") return AQ_LOW;
  if (l == "medium") return AQ_MEDIUM;
  if (l == "high") return AQ_HIGH;
  if (l == "very high") return AQ_VERY_HIGH;
  if (l == "extreme") return AQ_EXTREME;
  return -1;
}
// Kategoria do wyświetlenia; -1 = brak danych (unknown/unavailable/ujemna/absurdalna wartość) - nigdy "dobra" przy braku odczytu.
// Gdy wartość i atrybut 'level' się rozjeżdżają (np. chwilowo po aktualizacji), wybieramy GORSZĄ kategorię.
inline int air_cat() {
  float v = S[E_AIR_CAQI].num;
  if (!caqi_valid(v)) return -1;
  int c = caqi_cat_value(v), l = caqi_cat_level(S[E_AIR_CAQI].level);
  return l > c ? l : c;
}
inline const char *air_name(int cat) {
  static const char *const N[] = {"Bardzo dobra", "Dobra", "Umiarkowana", "Zła", "Bardzo zła", "Ekstremalna"};
  return cat >= 0 && cat <= AQ_EXTREME ? N[cat] : "Brak danych";
}
inline bool air_bad(int cat) { return cat >= AQ_HIGH; }  // CAQI > 75: czarne tło, biała grafika

// ---------- energia miesięczna ----------
// Jednostka pochodzi z atrybutu unit_of_measurement encji (oczekiwane kWh). Brak jednostki => brak wartości na ekranie;
// panel NIGDY nie przelicza jednostek - pokazuje liczbę z jednostką dokładnie taką, jaką zgłasza HA.
inline std::string energy_month_text() {
  const EntState &s = S[E_ENERGY_MONTH];
  const std::string &u = s.unit;
  if (std::isnan(s.num) || s.num < 0 || u.empty() || u == "unknown" || u == "unavailable" || u == "None") return "";
  std::string su = sanitize(u);
  return fnum(s.num, s.num < 10 ? 1 : 0, (" " + su).c_str());
}

// ---------- Wienia (climate.termostat, Tuya) ----------
inline bool has_hvac_mode(const std::string &list, const char *m) {  // lista z HA jako tekst: ['off', 'heat'] / ["off","heat"]
  return list.find(std::string("'") + m + "'") != std::string::npos || list.find(std::string("\"") + m + "\"") != std::string::npos;
}
struct ModeOpt { const char *mode, *label, *icon; };
// Przyciski trybu pokazujemy tylko dla trybów, które termostat deklaruje w atrybucie hvac_modes (maks. 3).
inline int wienia_modes(ModeOpt out[3]) {
  int n = 0;
  const std::string &m = S[E_WIENIA].modes;
  if (m.empty()) return 0;
  if (has_hvac_mode(m, "off")) out[n++] = {"off", "Wył.", ICON_POWER};
  if (has_hvac_mode(m, "heat")) out[n++] = {"heat", "Grzanie", ICON_RADIATOR};
  if (has_hvac_mode(m, "heat_cool")) out[n++] = {"heat_cool", "Auto", ICON_THERMOMETER};
  else if (has_hvac_mode(m, "auto")) out[n++] = {"auto", "Auto", ICON_THERMOMETER};
  return n;
}
// Krótki stan ogrzewania (kafelek HOME): hvac_action, a gdy go brak - tryb pracy.
inline std::string wienia_state_short() {
  if (!st_ok(E_WIENIA)) return "—";
  const EntState &s = S[E_WIENIA];
  if (s.state == "off") return "Wył.";
  if (s.action == "heating") return "Grzeje";
  if (s.action == "idle") return "Czuwa";
  if (s.action == "cooling") return "Chłodzi";
  return mode_pl(s.state);
}

// ---------- elementy stron ----------
struct Item {
  enum T { COVER, CLIMATE, TOGGLE, SENSOR, INFO, APPLIANCE, WEATHER } t;
  Ent e, e2, e3;
  const char *name;
  const char *icon;
  const char *unit;
  int dec;
  bool confirm;
};
inline Item mk(Item::T t, Ent e, const char *name, const char *icon, Ent e2 = ENT_COUNT, const char *unit = "", int dec = 1,
               bool confirm = false, Ent e3 = ENT_COUNT) {
  return Item{t, e, e2, e3, name, icon, unit, dec, confirm};
}

inline std::vector<Item> items_for(Page p) {
  using T = Item::T;
  switch (p) {
    case P_SALON:
      return {mk(T::SENSOR, E_TEMP_SALON, "Temperatura", ICON_THERMOMETER, E_HUM_SALON, "°C", 1, false, E_CO2_SALON),
              mk(T::CLIMATE, E_AC_SALON, "Klimatyzacja", ICON_AIR_CONDITIONER),
              mk(T::COVER, E_COVER_SALON, "Roleta", ICON_WINDOW_SHUTTER),
              mk(T::TOGGLE, E_LIGHT_SALON, "Światło", ICON_LIGHTBULB),
              mk(T::TOGGLE, E_LIGHT_SPOT_SALON, "Spoty", ICON_LIGHTBULB),
              mk(T::INFO, E_TV_SALON, "Telewizor", ICON_TELEVISION)};
    case P_SYPIALNIA:
      return {mk(T::SENSOR, E_TEMP_SYPIALNIA, "Temperatura", ICON_THERMOMETER, E_HUM_SYPIALNIA, "°C", 1, false, E_CO2_SYPIALNIA),
              mk(T::COVER, E_COVER_SYPIALNIA, "Roleta", ICON_WINDOW_SHUTTER),
              mk(T::TOGGLE, E_LIGHT_SYPIALNIA, "Światło", ICON_LIGHTBULB)};
    case P_BIANKA:
      return {mk(T::SENSOR, E_TEMP_BIANKA, "Temperatura", ICON_THERMOMETER, E_HUM_BIANKA, "°C", 1, false, E_CO2_BIANKA),
              mk(T::CLIMATE, E_AC_BIANKA, "Klimatyzacja", ICON_AIR_CONDITIONER),
              mk(T::COVER, E_COVER_BIANKA, "Roleta", ICON_WINDOW_SHUTTER)};
    case P_MILENA:
      return {mk(T::SENSOR, E_TEMP_MILA, "Temperatura", ICON_THERMOMETER, E_HUM_MILA, "°C"),
              mk(T::CLIMATE, E_AC_MILA, "Klimatyzacja", ICON_AIR_CONDITIONER),
              mk(T::COVER, E_COVER_MILA, "Roleta", ICON_WINDOW_SHUTTER)};
    case P_LAZIENKA:
      return {mk(T::SENSOR, E_TEMP_LAZIENKA, "Temperatura", ICON_THERMOMETER, E_HUM_LAZIENKA, "°C"),
              mk(T::TOGGLE, E_WENTYLATOR, "Wentylator", ICON_FAN),
              mk(T::COVER, E_COVER_LAZIENKA, "Roleta", ICON_WINDOW_SHUTTER)};
    case P_OGROD:
      return {mk(T::SENSOR, E_TEMP_TARAS, "Temp. taras", ICON_THERMOMETER, E_HUM_TARAS, "°C"),
              mk(T::WEATHER, E_WEATHER, "Pogoda", ICON_WEATHER_PARTLY_CLOUDY),
              mk(T::SENSOR, E_TEMP_BASEN, "Basen", ICON_POOL, ENT_COUNT, "°C"),
              mk(T::SENSOR, E_PM25_OUT, "Powietrze PM2.5", ICON_WEATHER_DUST, ENT_COUNT, " µg/m³", 0),
              mk(T::TOGGLE, E_POMPA, "Pompa basenu", ICON_POOL),
              mk(T::TOGGLE, E_SKIMMER, "Skimmer", ICON_WAVES)};
    case P_GOSP:
      return {mk(T::APPLIANCE, E_POWER_PRALKA, "Pralka", ICON_WASHING_MACHINE, E_STATUS_PRALKA, "", 0, false, E_PRALKA_REMAINING),
              mk(T::APPLIANCE, E_POWER_SUSZARKA, "Suszarka", ICON_TUMBLE_DRYER),
              mk(T::CLIMATE, E_DHW, "Ciepła woda (CWU)", ICON_WATER_BOILER),
              mk(T::CLIMATE, E_HEATING, "Ogrzewanie", ICON_RADIATOR),
              mk(T::TOGGLE, E_ZAWOR_WODY, "Zawór wody (odcięcie)", ICON_VALVE, ENT_COUNT, "", 0, true)};
    case P_COVERS:
      return {mk(T::COVER, E_COVER_SALON, "Salon", ICON_WINDOW_SHUTTER),
              mk(T::COVER, E_COVER_KUCHNIA, "Kuchnia", ICON_WINDOW_SHUTTER),
              mk(T::COVER, E_COVER_SYPIALNIA, "Sypialnia", ICON_WINDOW_SHUTTER),
              mk(T::COVER, E_COVER_BIANKA, "Bianka", ICON_WINDOW_SHUTTER),
              mk(T::COVER, E_COVER_MILA, "Milena", ICON_WINDOW_SHUTTER),
              mk(T::COVER, E_COVER_LAZIENKA, "Łazienka", ICON_WINDOW_SHUTTER)};
    case P_ACS:
      return {mk(T::CLIMATE, E_AC_SALON, "Salon", ICON_AIR_CONDITIONER),
              mk(T::CLIMATE, E_AC_BIANKA, "Bianka", ICON_AIR_CONDITIONER),
              mk(T::CLIMATE, E_AC_MILA, "Milena", ICON_AIR_CONDITIONER)};
    default:
      return {};
  }
}
inline const char *page_title(Page p) {
  switch (p) {
    case P_SALON: return "SALON";
    case P_SYPIALNIA: return "SYPIALNIA";
    case P_BIANKA: return "BIANKA";
    case P_MILENA: return "MILENA";
    case P_LAZIENKA: return "ŁAZIENKA";
    case P_OGROD: return "OGRÓD / TARAS";
    case P_GOSP: return "POM. GOSPODARCZE";
    case P_COVERS: return "ROLETY";
    case P_ACS: return "KLIMATYZACJA";
    case P_COVER_DETAIL: return "ROLETA";
    case P_CLIMATE_DETAIL: return "TEMPERATURA";
    case P_VAC_DETAIL: return "ROBOT";
    case P_DIAG: return "DIAGNOSTYKA DOTYKU";
    case P_WIENIA: return "WIENIA";
    case P_AIR: return "JAKOŚĆ POWIETRZA";
    case P_CONFIRM: return "POTWIERDŹ";
    default: return "";
  }
}

// Buduje opis kafelka dla elementu (wspólne dla HOME i stron pokoi).
inline TileText describe(const Item &i) {
  TileText t;
  t.name = i.name;
  t.icon = i.icon;
  using T = Item::T;
  switch (i.t) {
    case T::COVER:
      if (!st_ok(i.e)) { t.look = Look::UNAVAIL; t.status = "NIEDOSTĘPNA"; t.value = "—"; break; }
      t.look = cover_open(i.e) ? Look::ACTIVE : Look::INACTIVE;
      t.icon = cover_open(i.e) ? ICON_WINDOW_SHUTTER_OPEN : ICON_WINDOW_SHUTTER;
      t.status = cover_text(i.e);
      t.value = std::isnan(S[i.e].pos) ? "" : fnum(S[i.e].pos, 0, "%");
      break;
    case T::CLIMATE:
      if (!st_ok(i.e)) { t.look = Look::UNAVAIL; t.status = "NIEDOSTĘPNA"; t.value = "—"; break; }
      {
        bool ac = i.e == E_AC_SALON || i.e == E_AC_BIANKA || i.e == E_AC_MILA;
        bool off = S[i.e].state == "off";
        t.look = off ? Look::INACTIVE : Look::ACTIVE;
        t.status = climate_status(i.e);
        if (i.e == E_DHW) t.status = "CWU: " + t.status;  // ciepła woda użytkowa - nie zawór odcinający
        if (ac) {
          // current_temperature klimatyzatora to odczyt WŁASNEGO czujnika jednostki (nie czujnika pokojowego,
          // nie nastawa). Gdy wyłączona: pokazujemy "Wył." a odczyt jawnie podpisany jako czujnik AC.
          t.value = off ? "Wył." : fnum(S[i.e].cur, 1, "°C");
          t.info1 = "Czujnik AC";
          t.info2 = std::isnan(S[i.e].cur) ? "" : fnum(S[i.e].cur, 1, "°C");
          if (!off) t.info2.clear();
        } else {
          t.value = fnum(S[i.e].cur, 1, "°C");
        }
      }
      break;
    case T::TOGGLE:
    case T::INFO:
      if (!st_ok(i.e)) { t.look = Look::UNAVAIL; t.status = "NIEDOSTĘPNE"; t.value = "—"; break; }
      t.look = is_on(i.e) ? Look::ACTIVE : Look::INACTIVE;
      t.status = i.t == T::INFO ? (is_on(i.e) ? "Włączony" : "Wyłączony") : (is_on(i.e) ? "Włączone" : "Wyłączone");
      if (std::string(i.icon) == ICON_LIGHTBULB && !is_on(i.e)) t.icon = ICON_LIGHTBULB_OUTLINE;
      break;
    case T::SENSOR: {
      if (std::isnan(S[i.e].num)) { t.look = Look::UNAVAIL; t.status = "BRAK DANYCH"; t.value = "—"; break; }
      t.look = Look::INACTIVE;
      t.value = fnum(S[i.e].num, i.dec, i.unit);
      std::string co2, hum;
      // CO2: pokazuj tylko prawdziwe wartości (nigdy 0 ppm dla unavailable/unknown)
      if (i.e3 != ENT_COUNT && configured(i.e3)) co2 = !std::isnan(S[i.e3].num) && S[i.e3].num > 0 ? "CO2 " + fnum(S[i.e3].num, 0, " ppm") : "CO2 —";
      if (i.e2 != ENT_COUNT) hum = "Wilgotność " + (std::isnan(S[i.e2].num) ? std::string("—") : fnum(S[i.e2].num, 0, "%"));
      if (!co2.empty()) { t.info1 = co2; t.info2 = hum; }
      else t.info1 = hum;
      break;
    }
    case T::APPLIANCE: {
      bool is_washer = i.e3 != ENT_COUNT;
      float p = S[i.e].num;
      if (is_washer) {
        Washer w = washer_info(i.e, i.e2, i.e3);
        t.look = w.running ? Look::ACTIVE : Look::INACTIVE;
        std::string power = std::isnan(p) ? "" : fnum(p, 0, " W");
        if (w.remain_min >= 0) { t.value = fmt_remaining(w.remain_min); t.info1 = power; }
        else t.value = power.empty() ? "—" : power;
        t.status = w.stage;
        if (!w.known && std::isnan(p)) { t.look = Look::UNAVAIL; t.status = "BRAK DANYCH"; t.value = "—"; }
        break;
      }
      if (std::isnan(p)) { t.look = Look::UNAVAIL; t.status = "BRAK DANYCH"; t.value = "—"; break; }
      bool run = p > 5.0f;  // suszarka: tylko pomiar mocy - brak informacji o czasie do końca
      t.look = run ? Look::ACTIVE : Look::INACTIVE;
      t.value = fnum(p, 0, " W");
      t.status = run ? "Pracuje" : "Nie pracuje";
      break;
    }
    case T::WEATHER: {
      if (!st_ok(i.e)) { t.look = Look::UNAVAIL; t.status = "BRAK DANYCH"; t.value = "—"; break; }
      Wx w = weather_map(S[i.e].state);
      t.look = Look::INACTIVE;
      t.icon = w.icon;
      t.status = w.pl;
      t.value = fnum(S[i.e].num, 1, "°C");
      break;
    }
  }
  return t;
}

// Rejestruje obszar dotykowy dla elementu.
inline void hit_for(const Item &i, int x, int y, int w, int h) {
  using T = Item::T;
  Act a;
  a.ent = i.e;
  a.label = i.name;
  if (i.t == T::COVER && st_ok(i.e)) { a.kind = A_OPEN_COVER; }
  else if (i.t == T::CLIMATE && st_ok(i.e)) { a.kind = A_OPEN_CLIMATE; }
  else if (i.t == T::TOGGLE && st_ok(i.e)) {
    a.kind = i.confirm ? A_CONFIRM : A_TOGGLE;
    if (i.confirm) { a.inner = A_TOGGLE; a.title = "Czy na pewno przełączyć?"; }
  }
  else return;
  add_hit(x, y, w, h, a);
}

// ---------- robot MOVA (vacuum.p50_pro_ultra, integracja dreame_vacuum) ----------
// Bity VacuumEntityFeature w atrybucie supported_features (HA): PAUSE=4, RETURN_HOME=16, START=8192.
constexpr int VF_PAUSE = 4, VF_RETURN = 16, VF_START = 8192;
inline bool vac_feat(int bit) { return !std::isnan(S[E_VACUUM].feat) && (((int) S[E_VACUUM].feat) & bit) != 0; }
inline bool vac_charging() { return st_ok(E_VAC_CHARGING) && S[E_VAC_CHARGING].state == "on"; }
inline std::string vac_status_pl() {
  if (!st_ok(E_VACUUM)) return "Niedostępny";
  const std::string &st = S[E_VACUUM].state;
  if (st == "cleaning") return "Sprząta";
  if (st == "returning") return "Wraca do stacji";
  if (st == "docked") return vac_charging() ? "Ładuje" : "W stacji";
  if (st == "idle") return "Bezczynny";
  if (st == "paused") return "Wstrzymany";
  if (st == "error") return "Błąd";
  return st;
}
// Zwraca powód blokady polecenia (nullptr = dozwolone). cmd: 0 = start/wznów, 1 = pauza, 2 = powrót do stacji.
inline const char *vac_block_reason(int cmd) {
  if (!ha_connected) return "brak połączenia z HA";
  if (!st_ok(E_VACUUM)) return "robot niedostępny";
  if (std::isnan(S[E_VACUUM].feat)) return "brak informacji o funkcjach robota";
  if (pending_ent == E_VACUUM && millis() - pending_ms < PENDING_TIMEOUT_MS) return "poprzednie polecenie czeka na HA";
  const std::string &st = S[E_VACUUM].state;
  if (cmd == 0) {
    if (!vac_feat(VF_START)) return "robot nie obsługuje startu";
    if (!(st == "docked" || st == "idle" || st == "paused")) return "start niedostępny w tym stanie";
  } else if (cmd == 1) {
    if (!vac_feat(VF_PAUSE)) return "robot nie obsługuje pauzy";
    if (!(st == "cleaning" || st == "returning")) return "pauza niedostępna w tym stanie";
  } else if (cmd == 2) {
    if (!vac_feat(VF_RETURN)) return "robot nie obsługuje powrotu do stacji";
    if (!(st == "cleaning" || st == "paused" || st == "idle")) return "powrót niedostępny w tym stanie";
  }
  return nullptr;
}
inline Act vac_act(int cmd) {
  Act a;
  a.kind = A_VAC_CMD;
  a.ent = E_VACUUM;
  a.arg = cmd;
  a.label = cmd == 0 ? (S[E_VACUUM].state == "paused" ? "MOVA: wznów sprzątanie" : "MOVA: start sprzątania")
          : cmd == 1 ? "MOVA: pauza" : "MOVA: powrót do stacji";
  return a;
}

// Kafelek robota na HOME: tap = ekran szczegółów, osobny przycisk START/WZNÓW = (potwierdzone) uruchomienie.
inline void tile_vac(Display &it, const Fonts &F, int x, int y, int w, int h) {
  TileText t;
  t.name = "MOVA";
  t.icon = ICON_ROBOT_VACUUM;
  t.status = vac_status_pl();
  bool ok = st_ok(E_VACUUM);
  const std::string &st = S[E_VACUUM].state;
  t.look = !ok ? Look::UNAVAIL : st == "error" ? Look::ERROR : (st == "cleaning" || st == "returning") ? Look::ACTIVE : Look::INACTIVE;
  float b = S[E_VAC_BATTERY].num;
  if (ok && !std::isnan(b)) t.value = fnum(b, 0, "%");  // poziom baterii w rogu (gdy dostępny)
  if (!ok) t.status = "NIEDOSTĘPNY";
  if (st == "error") t.status = "BŁĄD";
  bool btn = vac_block_reason(0) == nullptr;
  bool paused = st == "paused";
  Color fill, fg, dim;
  look_colors(t.look, fill, fg, dim);
  card(it, x, y, w, h, 22, t.look, fill);
  it.print(x + 26, y + 18, F.ic_m, fg, TextAlign::TOP_LEFT, t.icon);
  if (!t.value.empty()) it.print(x + w - 26, y + 22, F.m, fg, TextAlign::TOP_RIGHT, t.value.c_str());
  it.print(x + 26, y + h - 20 - 32 - 8, F.m, fg, TextAlign::BOTTOM_LEFT, t.name.c_str());
  int sw = btn ? w - 52 - 170 : w - 52;
  BaseFont *sf = pick(it, F.s, F.xs, t.status, sw);
  it.print(x + 26, y + h - 18, sf, dim, TextAlign::BOTTOM_LEFT, fit(it, sf, t.status, sw).c_str());
  Act nav; nav.kind = A_OPEN_VAC; nav.ent = E_VACUUM;
  add_hit(x, y, w, h, nav);
  if (btn) {
    int bw = 150, bh = 84, bx = x + w - 26 - bw, by = y + h - 24 - bh;
    rrect(it, bx, by, bw, bh, 18, C_ACT);
    it.print(bx + bw / 2, by + bh / 2, F.s, C_WHITE, TextAlign::CENTER, paused ? "WZNÓW" : "START");
    Act a; a.kind = A_CONFIRM; a.inner = A_VAC_CMD; a.ent = E_VACUUM; a.arg = 0;
    a.label = vac_act(0).label;
    a.title = paused ? "Wznowić sprzątanie?" : "Uruchomić sprzątanie?";
    add_hit(bx - 10, by - 10, bw + 20, bh + 20, a);  // przycisk ma pierwszeństwo przed kafelkiem (sprawdzany jako pierwszy)
  }
}

// ---------- czas ----------
inline std::string date_pl(const esphome::ESPTime &t) {
  static const char *const D[] = {"", "Niedziela", "Poniedziałek", "Wtorek", "Środa", "Czwartek", "Piątek", "Sobota"};
  static const char *const Mo[] = {"", "stycznia", "lutego", "marca", "kwietnia", "maja", "czerwca", "lipca",
                                   "sierpnia", "września", "października", "listopada", "grudnia"};
  char b[64];
  snprintf(b, sizeof b, "%s, %d %s", D[t.day_of_week % 8], t.day_of_month, Mo[t.month % 13]);
  return b;
}
inline std::string clock_str(const esphome::ESPTime &t) {
  if (!t.is_valid()) return "--:--";
  char b[8];
  snprintf(b, sizeof b, "%02d:%02d", t.hour, t.minute);
  return b;
}

// ---------- elementy wspólne ----------
inline void button(Display &it, const Fonts &F, int x, int y, int w, int h, const char *icon, const char *label, bool active,
                   bool enabled, Act a, bool touchable = true) {
  Look lk = !enabled ? Look::UNAVAIL : active ? Look::ACTIVE : Look::NAV;
  Color fill = !enabled ? C_INACT : active ? C_ACT : C_NAV;
  Color fg = !enabled ? C_TXT_DIM : active ? C_TXT_ACT : C_FG;
  card(it, x, y, w, h, 28, lk, fill);
  if (icon && label) {
    it.print(x + w / 2, y + h / 2 - 46, F.ic_l, fg, TextAlign::CENTER, icon);
    it.print(x + w / 2, y + h - 56, F.l, fg, TextAlign::CENTER, label);
  } else if (icon) {
    it.print(x + w / 2, y + h / 2, F.ic_l, fg, TextAlign::CENTER, icon);
  } else if (label) {
    it.print(x + w / 2, y + h / 2, F.l, fg, TextAlign::CENTER, label);
  }
  if (enabled && touchable) add_hit(x, y, w, h, a);
}

inline void header_sub(Display &it, const Fonts &F, const esphome::ESPTime &now, const char *title) {
  Act back;
  back.kind = A_BACK;
  card(it, M, 24, 260, 120, 28, Look::NAV, C_NAV);
  it.print(M + 54, 84, F.ic_m, C_FG, TextAlign::CENTER, ICON_ARROW_LEFT);
  it.print(M + 100, 84, F.m, C_FG, TextAlign::CENTER_LEFT, page == P_CLIMATE_DETAIL || page == P_COVER_DETAIL ? "Wróć" : "Home");
  add_hit(M, 24, 260, 120, back);
  it.print(M + 260 + 40, 84, F.l, C_FG, TextAlign::CENTER_LEFT, title);
  it.print(W - M, 84, F.l, C_TXT_INACT, TextAlign::CENTER_RIGHT, clock_str(now).c_str());
}

inline void footer(Display &it, const Fonts &F, int batt_pct) {
  int y = H - FOOT_H;
  if (!wifi_ok || !ha_connected) {
    it.filled_rectangle(0, y, W, FOOT_H, C_BLACK);
    it.print(M, y + FOOT_H / 2, F.s, C_WHITE, TextAlign::CENTER_LEFT,
             !wifi_ok ? "BRAK Wi-Fi — sterowanie zablokowane, wyświetlane dane mogą być nieaktualne"
                      : "BRAK POŁĄCZENIA Z HOME ASSISTANT — sterowanie zablokowane, dane mogą być nieaktualne");
    return;
  }
  if (notice_active()) {
    it.filled_rectangle(0, y, W, FOOT_H, C_BAR);
    it.print(M, y + FOOT_H / 2, F.s, C_WHITE, TextAlign::CENTER_LEFT, notice_text.c_str());
    return;
  }
  if (pending_active()) {
    uint32_t el = millis() - pending_ms;
    if (el < PENDING_TIMEOUT_MS) {
      std::string t = "Oczekiwanie na HA: " + pending_text + " ...";
      it.print(M, y + FOOT_H / 2, F.s, C_FG, TextAlign::CENTER_LEFT, fit(it, F.s, t, W - 2 * M - 160).c_str());
    } else {
      it.filled_rectangle(0, y, W, FOOT_H, C_BAR);
      std::string t = "Brak potwierdzenia z HA (30 s): " + pending_text;
      it.print(M, y + FOOT_H / 2, F.s, C_WHITE, TextAlign::CENTER_LEFT, fit(it, F.s, t, W - 2 * M).c_str());
    }
  }
  if (batt_pct >= 0) {
    char b[24];
    snprintf(b, sizeof b, "%d%%", batt_pct);
    it.print(W - M, y + FOOT_H / 2, F.s, C_TXT_DIM, TextAlign::CENTER_RIGHT, b);
    it.print(W - M - 90, y + FOOT_H / 2, F.ic_s, C_TXT_DIM, TextAlign::CENTER_RIGHT,
             batt_pct > 15 ? ICON_BATTERY : ICON_BATTERY_OUTLINE);
  }
}

// ---------- twarz jakości powietrza (rysowana prymitywami - bez emoji i bez zależności od fontu) ----------
inline void thick_curve(Display &it, float x0, float y0, float cx, float cy, float x1, float y1, int th, Color c) {
  const int N = 40;
  int rr = std::max(2, th / 2);
  for (int i = 0; i <= N; i++) {
    float t = (float) i / N, u = 1 - t;
    it.filled_circle((int) std::lround(u * u * x0 + 2 * u * t * cx + t * t * x1),
                     (int) std::lround(u * u * y0 + 2 * u * t * cy + t * t * y1), rr, c);
  }
}
// cat: AirCat. 0-1 uśmiech, 2 neutralna, 3 smutna, 4 smutna + zmarszczone brwi, 5 oczy X + otwarte usta (alarm).
// fg: kolor rysunku, bg: kolor wnętrza twarzy (czarne tło kafelka => fg biały, bg czarny).
inline void draw_face(Display &it, int cx, int cy, int r, int cat, Color fg, Color bg) {
  int ring = std::max(5, r / 9), th = std::max(5, r / 8);
  it.filled_circle(cx, cy, r, fg);
  it.filled_circle(cx, cy, r - ring, bg);
  const float R = (float) r;
  const float ex = 0.36f * R, ey = -0.20f * R, er = std::max(4.0f, 0.10f * R);
  auto line = [&](float x0, float y0, float x1, float y1) {
    thick_curve(it, cx + x0, cy + y0, cx + (x0 + x1) / 2, cy + (y0 + y1) / 2, cx + x1, cy + y1, th, fg);
  };
  for (int sg = -1; sg <= 1; sg += 2) {
    if (cat == AQ_EXTREME) {
      float d = 0.11f * R;
      line(sg * ex - d, ey - d, sg * ex + d, ey + d);
      line(sg * ex - d, ey + d, sg * ex + d, ey - d);
    } else {
      it.filled_circle(cx + (int) (sg * ex), cy + (int) ey, (int) er, fg);
    }
    if (cat == AQ_VERY_HIGH) line(sg * (ex + 0.20f * R), ey - 0.34f * R, sg * (ex - 0.16f * R), ey - 0.14f * R);
  }
  auto mouth = [&](float y0, float depth) {  // krzywa symetryczna; depth > 0 uśmiech, < 0 smutek
    thick_curve(it, cx - 0.48f * R, cy + y0 * R, cx, cy + (y0 + 2 * depth) * R, cx + 0.48f * R, cy + y0 * R, th, fg);
  };
  switch (cat) {
    case AQ_VERY_LOW: mouth(0.14f, 0.30f); break;
    case AQ_LOW: mouth(0.22f, 0.16f); break;
    case AQ_MEDIUM: line(-0.40f * R, 0.38f * R, 0.40f * R, 0.38f * R); break;
    case AQ_HIGH: mouth(0.50f, -0.20f); break;
    case AQ_VERY_HIGH: mouth(0.54f, -0.26f); break;
    default: it.filled_circle(cx, cy + (int) (0.40f * R), (int) (0.20f * R), fg); break;
  }
}

// Kafelek HOME "Powietrze" (Airly CAQI): twarz, nazwa jakości, wartość CAQI. CAQI > 75 => czarne tło + biała grafika.
inline void tile_air(Display &it, const Fonts &F, int x, int y, int w, int h) {
  int cat = air_cat();
  bool ok = cat >= 0;
  Look lk = !ok ? Look::UNAVAIL : air_bad(cat) ? Look::ACTIVE : Look::NAV;
  Color fill, fg, dim;
  look_colors(lk, fill, fg, dim);
  card(it, x, y, w, h, 22, lk, fill);
  const int fr = 38, fcx = x + 26 + fr + 2, fcy = y + 18 + fr;   // średnica zbliżona do ikon innych kafelków, odstęp od dużej liczby
  if (ok) draw_face(it, fcx, fcy, fr, cat, fg, fill);
  else it.print(x + 26, y + 16, F.ic_m, fg, TextAlign::TOP_LEFT, ICON_HELP_CIRCLE_OUTLINE);
  int avail = (x + w - 26) - (x + 26 + 2 * fr + 18);
  std::string q = air_name(cat);
  BaseFont *qf = pick(it, F.m, F.s, q, avail);
  it.print(x + w - 26, y + 24, qf, fg, TextAlign::TOP_RIGHT, fit(it, qf, q, avail).c_str());
  std::string num = ok ? std::to_string((int) std::lround(S[E_AIR_CAQI].num)) : "—";
  it.print(x + 26, y + h - 72, F.temp, fg, TextAlign::BOTTOM_LEFT, num.c_str());
  if (ok) {
    int x1, y1, tw, th;
    it.get_text_bounds(0, 0, num.c_str(), F.temp, TextAlign::TOP_LEFT, &x1, &y1, &tw, &th);
    it.print(x + 26 + tw + 14, y + h - 80, F.s, dim, TextAlign::BOTTOM_LEFT, "CAQI");
  }
  it.print(x + 26, y + h - 18, F.m, fg, TextAlign::BOTTOM_LEFT, "Powietrze");
}

// Kafelek HOME "Wienia": temperatura z czujnika Wi-Fi + krótki stan ogrzewania (climate.termostat).
inline void tile_wienia(Display &it, const Fonts &F, int x, int y, int w, int h) {
  const EntState &c = S[E_WIENIA];
  std::string sl;
  if (!st_ok(E_WIENIA)) sl = "brak danych";
  else if (c.state != "off" && !std::isnan(c.tgt)) sl = "nastawa " + fnum(c.tgt, 1, "°C");
  tile_room(it, F, x, y, w, h, "Wienia", ICON_RADIATOR, fnum(S[E_TEMP_WIENIA].num, 1, "°C"), wienia_state_short(), sl);
}

// ---------- strony ----------
inline void draw_home(Display &it, const Fonts &F, const esphome::ESPTime &now) {
  constexpr int CW = (W - 2 * M - 3 * G) / 4;
  constexpr int RY0 = 236;
  constexpr int RH = (H - FOOT_H - RY0 - 3 * G - 8) / 4;
  auto cx = [](int c) { return M + c * (CW + G); };
  auto ry = [](int r) { return RY0 + r * (RH + G); };

  // nagłówek: zegar, data, pogoda
  it.print(M, 14, F.clock, C_FG, TextAlign::TOP_LEFT, clock_str(now).c_str());
  if (now.is_valid()) {
    std::string d = date_pl(now);
    size_t c = d.find(',');
    it.print(690, 44, F.l, C_FG, TextAlign::TOP_LEFT, d.substr(0, c).c_str());
    if (c != std::string::npos) it.print(690, 124, F.l, C_TXT_INACT, TextAlign::TOP_LEFT, d.substr(c + 2).c_str());
  }
  if (st_ok(E_WEATHER)) {
    Wx w = weather_map(S[E_WEATHER].state);
    it.print(1240, 120, F.ic_l, C_FG, TextAlign::CENTER_LEFT, w.icon);
    it.print(1390, 14, F.xl, C_FG, TextAlign::TOP_LEFT, fnum(S[E_WEATHER].num, 1, "°C").c_str());
    it.print(1390, 150, F.s, C_TXT_INACT, TextAlign::TOP_LEFT, fit(it, F.s, w.pl, W - M - 1390).c_str());
  } else {
    it.print(1240, 120, F.ic_l, C_TXT_DIM, TextAlign::CENTER_LEFT, ICON_HELP_CIRCLE_OUTLINE);
    it.print(1390, 100, F.m, C_TXT_DIM, TextAlign::TOP_LEFT, "Pogoda niedostępna");
  }

  // wiersz 0: statusy
  {
    TileText t;
    t.name = "Taras";
    t.icon = ICON_THERMOMETER;
    if (std::isnan(S[E_TEMP_TARAS].num)) { t.look = Look::UNAVAIL; t.value = "—"; t.status = "BRAK DANYCH"; }
    else {
      t.look = Look::INACTIVE;
      t.value = fnum(S[E_TEMP_TARAS].num, 1, "°C");
      t.status = std::isnan(S[E_HUM_TARAS].num) ? "" : "Wilgotność " + fnum(S[E_HUM_TARAS].num, 0, "%");
    }
    tile_small(it, F, cx(0), ry(0), CW, RH, t);
    Act a; a.kind = A_NAV; a.page = P_OGROD;
    add_hit(cx(0), ry(0), CW, RH, a);
  }
  {
    Item ih = mk(Item::CLIMATE, E_HEATING, "Ogrzewanie", ICON_RADIATOR);
    tile_small(it, F, cx(1), ry(0), CW, RH, describe(ih));
    hit_for(ih, cx(1), ry(0), CW, RH);
    Item iw = mk(Item::CLIMATE, E_DHW, "Ciepła woda", ICON_WATER_BOILER);
    tile_small(it, F, cx(2), ry(0), CW, RH, describe(iw));
    hit_for(iw, cx(2), ry(0), CW, RH);
  }
  if (summer()) {  // sezon letni: temperatura basenu zamiast poboru mocy (bez dodatkowego kafelka)
    TileText t;
    t.name = "Basen";
    t.icon = ICON_POOL;
    if (std::isnan(S[E_TEMP_BASEN].num)) { t.look = Look::UNAVAIL; t.value = "—"; t.status = "BRAK DANYCH"; }
    else { t.look = Look::INACTIVE; t.value = fnum(S[E_TEMP_BASEN].num, 1, "°C"); t.status = "Temp. wody"; }
    tile_small(it, F, cx(3), ry(0), CW, RH, t);
    Act a; a.kind = A_NAV; a.page = P_OGROD;
    add_hit(cx(3), ry(0), CW, RH, a);
  } else {
    TileText t;
    t.name = "Pobór mocy";
    t.icon = ICON_FLASH;
    std::string em = energy_month_text();  // miesięczne zużycie z rzeczywistą jednostką z HA (bez przeliczeń)
    if (std::isnan(S[E_POWER_DOM].num)) { t.look = Look::UNAVAIL; t.value = "—"; t.status = em.empty() ? "BRAK DANYCH" : "Miesiąc: " + em; }
    else { t.look = Look::INACTIVE; t.value = fnum(S[E_POWER_DOM].num, 0, " W"); t.status = "Miesiąc: " + (em.empty() ? std::string("—") : em); }
    tile_small(it, F, cx(3), ry(0), CW, RH, t);
  }

  // wiersz 1: podsumowania + pralnia
  {
    const Ent cv[] = {E_COVER_SALON, E_COVER_KUCHNIA, E_COVER_SYPIALNIA, E_COVER_BIANKA, E_COVER_MILA, E_COVER_LAZIENKA};
    int open = 0, av = 0;
    for (Ent e : cv) { if (st_ok(e)) av++; if (cover_open(e)) open++; }
    TileText t;
    t.name = "Rolety";
    t.icon = open ? ICON_WINDOW_SHUTTER_OPEN : ICON_WINDOW_SHUTTER;
    t.look = av == 0 ? Look::UNAVAIL : open ? Look::ACTIVE : Look::INACTIVE;
    char b[24]; snprintf(b, sizeof b, "%d/6", open);
    t.value = av == 0 ? "—" : b;
    t.status = av == 6 ? "otwartych" : "otwartych (brak: " + std::to_string(6 - av) + ")";
    tile_small(it, F, cx(0), ry(1), CW, RH, t);
    Act a; a.kind = A_NAV; a.page = P_COVERS;
    add_hit(cx(0), ry(1), CW, RH, a);
  }
  {
    const Ent ac[] = {E_AC_SALON, E_AC_BIANKA, E_AC_MILA};
    int on = 0, av = 0;
    for (Ent e : ac) { if (st_ok(e)) av++; if (st_ok(e) && S[e].state != "off") on++; }
    TileText t;
    t.name = "Klimatyzacja";
    t.icon = ICON_AIR_CONDITIONER;
    t.look = av == 0 ? Look::UNAVAIL : on ? Look::ACTIVE : Look::INACTIVE;
    char b[24]; snprintf(b, sizeof b, "%d/3", on);
    t.value = av == 0 ? "—" : b;
    t.status = av == 3 ? "włączonych" : "włączonych (brak: " + std::to_string(3 - av) + ")";
    tile_small(it, F, cx(1), ry(1), CW, RH, t);
    Act a; a.kind = A_NAV; a.page = P_ACS;
    add_hit(cx(1), ry(1), CW, RH, a);
  }
  {
    Item ip = mk(Item::APPLIANCE, E_POWER_PRALKA, "Pralka", ICON_WASHING_MACHINE, E_STATUS_PRALKA, "", 0, false, E_PRALKA_REMAINING);
    tile_small(it, F, cx(2), ry(1), CW, RH, describe(ip));
    Act a; a.kind = A_NAV; a.page = P_GOSP;
    add_hit(cx(2), ry(1), CW, RH, a);
    Item isz = mk(Item::APPLIANCE, E_POWER_SUSZARKA, "Suszarka", ICON_TUMBLE_DRYER);
    tile_small(it, F, cx(3), ry(1), CW, RH, describe(isz));
    add_hit(cx(3), ry(1), CW, RH, a);
  }

  // wiersze 2-3: pomieszczenia
  struct Room { const char *name; const char *icon; Page p; Ent temp, co2, hum; };
  const Room rooms[] = {
      {"Salon", ICON_SOFA, P_SALON, E_TEMP_SALON, E_CO2_SALON, E_HUM_SALON},
      {"Sypialnia", ICON_BED, P_SYPIALNIA, E_TEMP_SYPIALNIA, E_CO2_SYPIALNIA, E_HUM_SYPIALNIA},
      {"Bianka", ICON_TEDDY_BEAR, P_BIANKA, E_TEMP_BIANKA, E_CO2_BIANKA, E_HUM_BIANKA},
      {"Milena", ICON_TEDDY_BEAR, P_MILENA, E_TEMP_MILA, ENT_COUNT, E_HUM_MILA},
      {"Łazienka", ICON_SHOWER, P_LAZIENKA, E_TEMP_LAZIENKA, ENT_COUNT, E_HUM_LAZIENKA},
      {"Wienia", ICON_RADIATOR, P_WIENIA, E_TEMP_WIENIA, ENT_COUNT, ENT_COUNT},   // zamiast "Ogród / taras" (Taras jest w wierszu 0)
      {"Powietrze", ICON_WEATHER_DUST, P_AIR, E_AIR_CAQI, ENT_COUNT, ENT_COUNT},   // zamiast "Gospodarcze" (Pralka/Suszarka -> P_GOSP w wierszu 1)
  };
  for (int i = 0; i < 7; i++) {
    const Room &r = rooms[i];
    int c = i % 4, rw = 2 + i / 4;
    if (r.p == P_AIR) tile_air(it, F, cx(c), ry(rw), CW, RH);
    else if (r.p == P_WIENIA) tile_wienia(it, F, cx(c), ry(rw), CW, RH);
    else {
      std::string temp = fnum(S[r.temp].num, 1, "°C"), sv, sl;
      if (r.co2 != ENT_COUNT && configured(r.co2)) {  // CO2 tylko prawdziwe (nigdy 0 ppm dla unavailable)
        bool ok = !std::isnan(S[r.co2].num) && S[r.co2].num > 0;
        sv = ok ? fnum(S[r.co2].num, 0, " ppm") : "—";
        sl = "CO2";
      } else if (r.hum != ENT_COUNT) {
        sv = std::isnan(S[r.hum].num) ? "—" : fnum(S[r.hum].num, 0, "%");
        sl = "wilg.";
      }
      tile_room(it, F, cx(c), ry(rw), CW, RH, r.name, r.icon, temp, sv, sl);
    }
    Act a; a.kind = A_NAV; a.page = r.p;
    add_hit(cx(c), ry(rw), CW, RH, a);
  }
  // ostatni kafelek: robot sprzątający MOVA (zamiast światła w salonie)
  tile_vac(it, F, cx(3), ry(3), CW, RH);
}

inline void draw_room(Display &it, const Fonts &F, const esphome::ESPTime &now) {
  header_sub(it, F, now, page_title(page));
  constexpr int TW = (W - 2 * M - 2 * G) / 3;
  constexpr int TY0 = 184;
  constexpr int TH = (H - FOOT_H - TY0 - G - 8) / 2;
  auto items = items_for(page);
  for (size_t k = 0; k < items.size() && k < 6; k++) {
    int x = M + (k % 3) * (TW + G), y = TY0 + (k / 3) * (TH + G);
    tile_big(it, F, x, y, TW, TH, describe(items[k]));
    hit_for(items[k], x, y, TW, TH);
  }
}

// Okno z żaluzją: pozycja 100 % = otwarta (pełne okno), 0 % = zamknięta (żaluzja zasłania całe okno).
inline void shutter_graphic(Display &it, int x, int y, int w, int h, float pos) {
  rrect(it, x, y, w, h, 18, C_BORDER);
  int ix = x + 14, iy = y + 14, iw = w - 28, ih = h - 28;
  it.filled_rectangle(ix, iy, iw, ih, Color(236, 236, 236));  // otwór okna (szyba)
  if (std::isnan(pos)) return;
  int cover = (int) (ih * (100.0f - std::min(100.0f, std::max(0.0f, pos))) / 100.0f);
  for (int yy = iy; yy < iy + cover; yy += 16)  // listwy żaluzji
    it.filled_rectangle(ix, yy, iw, std::min(12, iy + cover - yy), Color(40, 40, 40));
  if (cover > 0 && cover < ih) it.filled_rectangle(ix, iy + cover - 6, iw, 6, Color(255, 255, 255));
}

inline void draw_cover_detail(Display &it, const Fonts &F, const esphome::ESPTime &now) {
  Ent e = detail_ent;
  header_sub(it, F, now, "ROLETA");
  bool ok = e != ENT_COUNT && st_ok(e);
  std::string name = e == E_COVER_SALON ? "Salon" : e == E_COVER_KUCHNIA ? "Kuchnia" : e == E_COVER_SYPIALNIA ? "Sypialnia"
                   : e == E_COVER_BIANKA ? "Bianka" : e == E_COVER_MILA ? "Milena" : e == E_COVER_LAZIENKA ? "Łazienka" : "";
  it.print(M, 200, F.l, C_TXT_INACT, TextAlign::TOP_LEFT, ("Roleta — " + name).c_str());
  it.print(M, 290, F.xl, C_FG, TextAlign::TOP_LEFT, ok && !std::isnan(S[e].pos) ? fnum(S[e].pos, 0, "%").c_str() : "—");
  it.print(M + 520, 330, F.l, ok ? C_FG : C_TXT_DIM, TextAlign::TOP_LEFT, ok ? cover_text(e).c_str() : "NIEDOSTĘPNA");
  shutter_graphic(it, W - M - 440, 196, 440, 250, ok ? S[e].pos : NAN);
  constexpr int BW = (W - 2 * M - 2 * G) / 3;
  constexpr int BY = 470, BH = H - FOOT_H - BY - 16;
  const char *ic[] = {ICON_ARROW_UP, ICON_STOP, ICON_ARROW_DOWN};
  const char *lb[] = {"Otwórz", "Stop", "Zamknij"};
  for (int i = 0; i < 3; i++) {
    Act a; a.kind = A_COVER_CMD; a.ent = e; a.arg = i; a.label = name + ": " + lb[i];
    button(it, F, M + i * (BW + G), BY, BW, BH, ic[i], lb[i], false, ok, a);
  }
}

inline std::string action_pl(const std::string &a) {
  if (a == "cooling") return "chłodzi";
  if (a == "heating") return "grzeje";
  if (a == "idle") return "bezczynna";
  if (a == "off") return "wyłączona";
  if (a == "drying") return "osusza";
  if (a == "fan") return "wentylator";
  return a;
}
inline std::string fan_pl(std::string a) {
  for (auto &c : a) c = (char) std::tolower((unsigned char) c);
  if (a == "auto") return "auto";
  if (a == "low") return "niski";
  if (a == "medium") return "średni";
  if (a == "high") return "wysoki";
  if (a == "silent") return "cichy";
  return a;
}
inline Lim lim_eff(Ent e) {  // zakres/krok z atrybutów HA, jeśli dostępne; inaczej wartości domyślne
  Lim l = lim_for(e);
  if (!std::isnan(S[e].tmin)) l.lo = S[e].tmin;
  if (!std::isnan(S[e].tmax)) l.hi = S[e].tmax;
  if (!std::isnan(S[e].tstep) && S[e].tstep > 0) l.step = S[e].tstep;
  return l;
}

inline void draw_climate_detail(Display &it, const Fonts &F, const esphome::ESPTime &now) {
  Ent e = detail_ent;
  header_sub(it, F, now, "TEMPERATURA");
  bool ok = e != ENT_COUNT && st_ok(e);
  std::string name = e == E_AC_SALON ? "Klimatyzacja — Salon" : e == E_AC_BIANKA ? "Klimatyzacja — Bianka"
                   : e == E_AC_MILA ? "Klimatyzacja — Milena" : e == E_HEATING ? "Ogrzewanie" : e == E_DHW ? "Ciepła woda" : "";
  Lim lim = e == ENT_COUNT ? Lim{16, 30, 1} : lim_eff(e);
  bool have_tgt = ok && !std::isnan(S[e].tgt) && S[e].state != "off";
  float t = have_tgt ? S[e].tgt : NAN;
  int dec = lim.step < 1 ? 1 : 0;
  it.print(M, 200, F.l, C_TXT_INACT, TextAlign::TOP_LEFT, name.c_str());

  // --- panele z danymi ---
  constexpr int PW = (W - 2 * M - 2 * G) / 3, PY = 292, PH = 280;
  card(it, M, PY, PW, PH, 24, Look::NAV, C_NAV);
  bool is_ac = e == E_AC_SALON || e == E_AC_BIANKA || e == E_AC_MILA;
  it.print(M + 28, PY + 20, F.s, C_TXT_DIM, TextAlign::TOP_LEFT, is_ac ? "Odczyt czujnika klimatyzatora" : "Temperatura aktualna");
  it.print(M + 28, PY + 90, F.xl, C_FG, TextAlign::TOP_LEFT, ok ? fnum(S[e].cur, 1, "°C").c_str() : "—");
  int x2 = M + PW + G;
  card(it, x2, PY, PW, PH, 24, Look::NAV, C_NAV);
  it.print(x2 + 28, PY + 20, F.s, C_TXT_DIM, TextAlign::TOP_LEFT, "Nastawa");
  it.print(x2 + 28, PY + 90, F.xl, C_FG, TextAlign::TOP_LEFT, have_tgt ? fnum(t, dec, "°C").c_str() : "—");
  int x3 = M + 2 * (PW + G);
  card(it, x3, PY, PW, PH, 24, Look::NAV, C_NAV);
  it.print(x3 + 28, PY + 20, F.s, C_TXT_DIM, TextAlign::TOP_LEFT, "Stan urządzenia");
  int ly = PY + 62;
  auto line = [&](const std::string &l) {
    it.print(x3 + 28, ly, F.m, C_FG, TextAlign::TOP_LEFT, fit(it, F.m, l, PW - 56).c_str());
    ly += 50;
  };
  line(ok ? "Tryb: " + mode_pl(S[e].state) : "NIEDOSTĘPNA");
  if (ok && !S[e].action.empty() && S[e].action != "unknown") line("Praca: " + action_pl(S[e].action));
  if (ok && !S[e].fan.empty() && S[e].fan != "unknown") line("Wentylator: " + fan_pl(S[e].fan));
  Ent room = e == E_AC_SALON ? E_TEMP_SALON : e == E_AC_BIANKA ? E_TEMP_BIANKA : e == E_AC_MILA ? E_TEMP_MILA : ENT_COUNT;
  if (room != ENT_COUNT && !std::isnan(S[room].num)) line("Pokój (czujnik): " + fnum(S[room].num, 1, "°C"));

  // --- sterowanie nastawą: mniejsze przyciski +/- ---
  constexpr int SY = PY + PH + G, SH = 300, SW = 420;
  Act dn; dn.kind = A_CLIMATE_TEMP; dn.ent = e; dn.label = name + ": temperatura";
  Act up = dn;
  dn.val = std::max(lim.lo, t - lim.step);
  up.val = std::min(lim.hi, t + lim.step);
  button(it, F, M, SY, SW, SH, ICON_MINUS, nullptr, false, have_tgt && t > lim.lo, dn);
  button(it, F, W - M - SW, SY, SW, SH, ICON_PLUS, nullptr, false, have_tgt && t < lim.hi, up);
  it.print(W / 2, SY + 70, F.s, C_TXT_DIM, TextAlign::CENTER, "Ustaw temperaturę");
  it.print(W / 2, SY + 165, F.xl, C_FG, TextAlign::CENTER, have_tgt ? fnum(t, dec, "°C").c_str() : "—");
  it.print(W / 2, SY + 255, F.xs, C_TXT_DIM, TextAlign::CENTER, ("zakres " + fnum(lim.lo, 0) + "–" + fnum(lim.hi, 0, "°C") + " · krok " + fnum(lim.step, dec, "°C")).c_str());

  // --- włącz / wyłącz ---
  constexpr int PY2 = SY + SH + G;
  int PH2 = H - FOOT_H - PY2 - 16, PW2 = (W - 2 * M - G) / 2;
  Act on; on.kind = A_CLIMATE_POWER; on.ent = e; on.arg = 1; on.label = name + ": włącz";
  Act off = on; off.arg = 0; off.label = name + ": wyłącz";
  button(it, F, M, PY2, PW2, PH2, ICON_POWER, "Włącz", ok && S[e].state != "off", ok, on);
  button(it, F, M + PW2 + G, PY2, PW2, PH2, ICON_POWER, "Wyłącz", ok && S[e].state == "off", ok, off);
}

inline void draw_vac_detail(Display &it, const Fonts &F, const esphome::ESPTime &now) {
  header_sub(it, F, now, "ROBOT");
  bool ok = st_ok(E_VACUUM);
  it.print(M, 200, F.l, C_TXT_INACT, TextAlign::TOP_LEFT, "MOVA P50 Pro Ultra");
  constexpr int PW = (W - 2 * M - 2 * G) / 3, PY = 292, PH = 200;
  card(it, M, PY, PW, PH, 24, Look::NAV, C_NAV);
  it.print(M + 28, PY + 20, F.s, C_TXT_DIM, TextAlign::TOP_LEFT, "Stan");
  std::string stt = ok ? vac_status_pl() : "NIEDOSTĘPNY";
  BaseFont *sf = pick(it, F.l, F.m, stt, PW - 56);
  it.print(M + 28, PY + 100, sf, S[E_VACUUM].state == "error" ? C_FG : C_FG, TextAlign::TOP_LEFT, fit(it, sf, stt, PW - 56).c_str());
  int x2 = M + PW + G;
  card(it, x2, PY, PW, PH, 24, Look::NAV, C_NAV);
  it.print(x2 + 28, PY + 20, F.s, C_TXT_DIM, TextAlign::TOP_LEFT, "Bateria");
  float b = S[E_VAC_BATTERY].num;
  it.print(x2 + 28, PY + 60, F.xl, C_FG, TextAlign::TOP_LEFT, ok && !std::isnan(b) ? fnum(b, 0, "%").c_str() : "—");
  int x3 = M + 2 * (PW + G);
  card(it, x3, PY, PW, PH, 24, Look::NAV, C_NAV);
  it.print(x3 + 28, PY + 20, F.s, C_TXT_DIM, TextAlign::TOP_LEFT, "Ładowanie");
  std::string stn = !ok || !st_ok(E_VAC_CHARGING) ? "—" : vac_charging() ? "Trwa" : "Nie";
  it.print(x3 + 28, PY + 100, F.l, C_FG, TextAlign::TOP_LEFT, fit(it, F.l, stn, PW - 56).c_str());
  const char *conn = !ha_connected ? "brak połączenia z HA" : !ok ? "robot niedostępny" : std::isnan(S[E_VACUUM].feat) ? "brak informacji o funkcjach robota" : nullptr;
  if (conn) it.print(M, PY + PH + 14, F.s, C_FG, TextAlign::TOP_LEFT, (std::string("Sterowanie zablokowane: ") + conn).c_str());
  constexpr int BW = (W - 2 * M - 2 * G) / 3, BY = 570;
  int BH = H - FOOT_H - BY - 16;
  bool paused = S[E_VACUUM].state == "paused";
  bool start_ok = vac_block_reason(0) == nullptr && !paused;
  Act a0 = vac_act(0);
  a0.label = "MOVA: start sprzątania";
  button(it, F, M, BY, BW, BH, ICON_PLAY, "Start", false, start_ok, a0);
  Act a1 = paused ? vac_act(0) : vac_act(1);
  bool pr_ok = paused ? vac_block_reason(0) == nullptr : vac_block_reason(1) == nullptr;
  button(it, F, M + BW + G, BY, BW, BH, paused ? ICON_PLAY : ICON_PAUSE, paused ? "Wznów" : "Pauza", false, pr_ok, a1);
  button(it, F, M + 2 * (BW + G), BY, BW, BH, ICON_HOME_IMPORT_OUTLINE, "Do stacji", false, vac_block_reason(2) == nullptr, vac_act(2));
}

// Ekran szczegółów Wieni: temperatura z czujnika, nastawa, tryb/praca termostatu, sterowanie nastawą i (jeśli obsługiwane) trybem.
inline void draw_wienia(Display &it, const Fonts &F, const esphome::ESPTime &now) {
  const Ent e = E_WIENIA;
  header_sub(it, F, now, "WIENIA");
  bool ok = st_ok(e);
  const std::string name = "Wienia";
  Lim lim = lim_eff(e);
  bool have_tgt = ok && !std::isnan(S[e].tgt) && S[e].state != "off";
  float t = have_tgt ? S[e].tgt : NAN;
  int dec = lim.step < 1 ? 1 : 0;
  it.print(M, 200, F.l, C_TXT_INACT, TextAlign::TOP_LEFT, "Ogrzewanie — Wienia");

  // --- panele z danymi ---
  constexpr int PW = (W - 2 * M - 2 * G) / 3, PY = 292, PH = 280;
  card(it, M, PY, PW, PH, 24, Look::NAV, C_NAV);
  it.print(M + 28, PY + 20, F.s, C_TXT_DIM, TextAlign::TOP_LEFT, "Temperatura (czujnik)");
  it.print(M + 28, PY + 90, F.xl, C_FG, TextAlign::TOP_LEFT, fnum(S[E_TEMP_WIENIA].num, 1, "°C").c_str());
  int x2 = M + PW + G;
  card(it, x2, PY, PW, PH, 24, Look::NAV, C_NAV);
  it.print(x2 + 28, PY + 20, F.s, C_TXT_DIM, TextAlign::TOP_LEFT, "Nastawa");
  it.print(x2 + 28, PY + 90, F.xl, C_FG, TextAlign::TOP_LEFT, have_tgt ? fnum(t, dec, "°C").c_str() : "—");
  int x3 = M + 2 * (PW + G);
  card(it, x3, PY, PW, PH, 24, Look::NAV, C_NAV);
  it.print(x3 + 28, PY + 20, F.s, C_TXT_DIM, TextAlign::TOP_LEFT, "Stan urządzenia");
  int ly = PY + 62;
  auto line = [&](const std::string &l) {
    it.print(x3 + 28, ly, F.m, C_FG, TextAlign::TOP_LEFT, fit(it, F.m, l, PW - 56).c_str());
    ly += 50;
  };
  line(ok ? "Tryb: " + mode_pl(S[e].state) : "NIEDOSTĘPNY");
  if (ok && !S[e].action.empty() && S[e].action != "unknown") line("Praca: " + action_pl(S[e].action));
  if (ok && !std::isnan(S[e].cur)) line("Termostat: " + fnum(S[e].cur, 1, "°C"));

  // --- sterowanie nastawą: - / + (krok z termostatu, domyślnie 0,5°C) ---
  constexpr int SY = PY + PH + G, SH = 300, SW = 420;
  Act dn; dn.kind = A_CLIMATE_TEMP; dn.ent = e;
  Act up = dn;
  dn.val = std::max(lim.lo, t - lim.step);
  up.val = std::min(lim.hi, t + lim.step);
  dn.label = name + ": nastawa " + fnum(dn.val, dec, "°C");
  up.label = name + ": nastawa " + fnum(up.val, dec, "°C");
  button(it, F, M, SY, SW, SH, ICON_MINUS, nullptr, false, have_tgt && t > lim.lo, dn);
  button(it, F, W - M - SW, SY, SW, SH, ICON_PLUS, nullptr, false, have_tgt && t < lim.hi, up);
  it.print(W / 2, SY + 70, F.s, C_TXT_DIM, TextAlign::CENTER, "Ustaw temperaturę");
  it.print(W / 2, SY + 165, F.xl, C_FG, TextAlign::CENTER, have_tgt ? fnum(t, dec, "°C").c_str() : "—");
  it.print(W / 2, SY + 255, F.xs, C_TXT_DIM, TextAlign::CENTER, ("zakres " + fnum(lim.lo, 0) + "–" + fnum(lim.hi, 0, "°C") + " · krok " + fnum(lim.step, dec, "°C")).c_str());

  // --- tryb pracy (tylko tryby zgłoszone przez termostat w hvac_modes) ---
  constexpr int PY2 = SY + SH + G;
  int PH2 = H - FOOT_H - PY2 - 16;
  ModeOpt mo[3];
  int n = ok ? wienia_modes(mo) : 0;
  if (n == 0) {
    card(it, M, PY2, W - 2 * M, PH2, 24, Look::NAV, C_NAV);
    it.print(W / 2, PY2 + PH2 / 2 - 30, F.m, C_TXT_DIM, TextAlign::CENTER,
             ok ? "Zmiana trybu niedostępna" : "Termostat niedostępny");
    it.print(W / 2, PY2 + PH2 / 2 + 36, F.s, C_TXT_DIM, TextAlign::CENTER,
             ok ? "termostat nie zgłasza obsługiwanych trybów (hvac_modes)" : "sterowanie zablokowane");
  } else {
    int bw = (W - 2 * M - (n - 1) * G) / n;
    for (int i = 0; i < n; i++) {
      bool active = S[e].state == mo[i].mode;
      Act a; a.kind = A_CLIMATE_MODE; a.ent = e; a.mode = mo[i].mode;
      a.label = name + ": tryb " + mo[i].label;
      button(it, F, M + i * (bw + G), PY2, bw, PH2, mo[i].icon, mo[i].label, active, true, a, !active);  // aktywny tryb: bez dotyku
    }
  }
}

// Ekran szczegółów jakości powietrza (Airly, integracja HA): CAQI + kategoria, porada, PM1/PM2.5/PM10, temperatura, wilgotność, ciśnienie.
inline void draw_air(Display &it, const Fonts &F, const esphome::ESPTime &now) {
  header_sub(it, F, now, "JAKOŚĆ POWIETRZA");
  int cat = air_cat();
  bool ok = cat >= 0;
  constexpr int Y0 = 184, HW = 760, HH = 420;
  // --- główna karta: twarz + CAQI + kategoria ---
  Look lk = !ok ? Look::UNAVAIL : air_bad(cat) ? Look::ACTIVE : Look::NAV;
  Color fill, fg, dim;
  look_colors(lk, fill, fg, dim);
  card(it, M, Y0, HW, HH, 30, lk, fill);
  const int fr = 140, fcx = M + 36 + fr, fcy = Y0 + HH / 2;
  if (ok) draw_face(it, fcx, fcy, fr, cat, fg, fill);
  else it.print(fcx, fcy, F.ic_l, fg, TextAlign::CENTER, ICON_HELP_CIRCLE_OUTLINE);
  const int tx = M + 36 + 2 * fr + 36, tw = M + HW - 28 - tx;
  it.print(tx, Y0 + 28, F.s, dim, TextAlign::TOP_LEFT, "Airly · indeks CAQI");
  std::string num = ok ? std::to_string((int) std::lround(S[E_AIR_CAQI].num)) : "—";
  it.print(tx, Y0 + 205, F.xl, fg, TextAlign::BASELINE_LEFT, num.c_str());
  if (ok) {
    int x1, y1, nw, nh;
    it.get_text_bounds(0, 0, num.c_str(), F.xl, TextAlign::TOP_LEFT, &x1, &y1, &nw, &nh);
    it.print(tx + nw + 14, Y0 + 205, F.m, dim, TextAlign::BASELINE_LEFT, "CAQI");
  }
  std::string q = air_name(cat);
  BaseFont *qf = pick(it, F.l, F.m, q, tw);
  it.print(tx, Y0 + 262, qf, fg, TextAlign::TOP_LEFT, fit(it, qf, q, tw).c_str());

  // --- porada Airly (atrybut advice) - tylko gdy się mieści ---
  const int AX = M + HW + G, AW = W - M - AX;
  card(it, AX, Y0, AW, HH, 30, Look::NAV, C_NAV);
  it.print(AX + 32, Y0 + 24, F.s, C_TXT_DIM, TextAlign::TOP_LEFT, "Porada Airly");
  std::string adv = sanitize(S[E_AIR_CAQI].advice);
  while (!adv.empty() && adv.back() == ' ') adv.pop_back();
  bool have_adv = ok && !adv.empty() && adv != "unknown" && adv != "unavailable";
  const int textw = AW - 64;
  std::vector<std::string> lines;
  BaseFont *af = F.m;
  int lh = 56, maxl = 6;
  if (have_adv) {
    lines = wrap_text(it, F.m, adv, textw);
    if ((int) lines.size() > maxl) { af = F.s; lh = 44; maxl = 8; lines = wrap_text(it, F.s, adv, textw); }
  }
  if (have_adv && (int) lines.size() <= maxl) {
    for (size_t i = 0; i < lines.size(); i++) it.print(AX + 32, Y0 + 84 + (int) i * lh, af, C_FG, TextAlign::TOP_LEFT, lines[i].c_str());
  } else {
    it.print(AX + 32, Y0 + 100, F.m, C_TXT_DIM, TextAlign::TOP_LEFT,
             !ok ? "Brak danych z Airly" : have_adv ? "Porada zbyt długa do wyświetlenia" : "Brak porady z Airly");
  }

  // --- parametry: PM1, PM2.5, PM10, temperatura, wilgotność, ciśnienie ---
  constexpr int Y1 = Y0 + HH + G, MW = (W - 2 * M - 2 * G) / 3;
  const int MH = (H - FOOT_H - 16 - Y1 - G) / 2;
  struct Metric { const char *label; Ent e; int dec; const char *unit; bool inline_unit; };
  const Metric ms[6] = {{"PM1", E_AIR_PM1, 0, " µg/m³", false}, {"PM2.5", E_PM25_OUT, 0, " µg/m³", false},
                        {"PM10", E_AIR_PM10, 0, " µg/m³", false}, {"Temperatura", E_AIR_TEMP, 1, "°C", true},
                        {"Wilgotność", E_AIR_HUM, 0, "%", true}, {"Ciśnienie", E_AIR_PRESS, 0, " hPa", false}};
  for (int i = 0; i < 6; i++) {
    const Metric &m = ms[i];
    int mx = M + (i % 3) * (MW + G), my = Y1 + (i / 3) * (MH + G);
    bool has = !std::isnan(S[m.e].num);
    card(it, mx, my, MW, MH, 24, has ? Look::NAV : Look::UNAVAIL, C_NAV);
    it.print(mx + 28, my + 22, F.s, C_TXT_DIM, TextAlign::TOP_LEFT, m.label);
    int yb = my + MH - 56;
    std::string v = has ? fnum(S[m.e].num, m.dec, m.inline_unit ? m.unit : "") : "—";
    BaseFont *vf = fits(it, F.xl, v, MW - 56) ? F.xl : F.l;
    it.print(mx + 28, yb, vf, has ? C_FG : C_TXT_DIM, TextAlign::BASELINE_LEFT, v.c_str());
    if (has && !m.inline_unit) {
      int x1, y1, vw, vh;
      it.get_text_bounds(0, 0, v.c_str(), vf, TextAlign::TOP_LEFT, &x1, &y1, &vw, &vh);
      it.print(mx + 28 + vw + 8, yb, F.m, C_TXT_DIM, TextAlign::BASELINE_LEFT, m.unit);
    }
  }
}

// Diagnostyka dotyku (przycisk GPIO4): kreator kalibracji osi (2 dotknięcia) + współrzędne surowe i po transformacji.
inline void draw_diag(Display &it, const Fonts &F, const esphome::ESPTime &now) {
  header_sub(it, F, now, "DIAGNOSTYKA DOTYKU");
  const int S4 = 160;
  const int cx_[4] = {M, W - M - S4, M, W - M - S4}, cy_[4] = {200, 200, H - FOOT_H - 16 - S4, H - FOOT_H - 16 - S4};
  const char *nm_[4] = {"LG", "PG", "LD", "PD"};
  int target = cal_stage == 0 ? 0 : cal_stage == 1 ? 1 : -1;
  for (int i = 0; i < 4; i++) {
    if (i == target) {
      rrect(it, cx_[i], cy_[i], S4, S4, 20, C_ACT);
      it.print(cx_[i] + S4 / 2, cy_[i] + S4 / 2, F.l, C_TXT_ACT, TextAlign::CENTER, nm_[i]);
    } else {
      rrect_border(it, cx_[i], cy_[i], S4, S4, 20, 6, C_BORDER, C_BG);
      it.print(cx_[i] + S4 / 2, cy_[i] + S4 / 2, F.l, C_FG, TextAlign::CENTER, nm_[i]);
    }
  }
  const int TXW = W - 2 * (M + S4 + 30);
  std::string head = cal_stage == 0 ? "Krok 1/2: dotknij czarny róg LG"
                   : cal_stage == 1 ? "Krok 2/2: dotknij czarny róg PG"
                   : cal_stage == 2 ? "Kalibracja zakończona i zapisana" : "Kalibracja nieudana - spróbuj ponownie";
  it.print(W / 2, 330, F.l, C_FG, TextAlign::CENTER, fit(it, F.l, head, TXW).c_str());
  it.print(W / 2, 430, F.m, C_FG, TextAlign::CENTER, fit(it, F.m, "Tryb: " + touch_mode_str(touch_mode), TXW).c_str());
  char b[96];
  if (diag_x >= 0) snprintf(b, sizeof b, "Surowo: x=%d y=%d   →   po transformacji: x=%d y=%d", diag_rx, diag_ry, diag_x, diag_y);
  else snprintf(b, sizeof b, "Ostatni dotyk: brak");
  it.print(W / 2, 520, F.m, C_FG, TextAlign::CENTER, fit(it, F.m, b, TXW).c_str());
  it.print(W / 2, 610, F.s, C_TXT_DIM, TextAlign::CENTER,
           fit(it, F.s, "Krzyż i kropka = pozycja po transformacji; powinna trafiać w dotknięte miejsce", TXW).c_str());
  it.print(W / 2, 670, F.s, C_TXT_DIM, TextAlign::CENTER,
           fit(it, F.s, "Lewy biały przycisk: kolejny tryb osi (0-7) + nowa kalibracja · zielony: HOME", TXW).c_str());
  if (diag_x >= 0) {
    it.filled_rectangle(0, diag_y - 1, W, 3, C_TXT_DIM);
    it.filled_rectangle(diag_x - 1, 0, 3, H - FOOT_H, C_TXT_DIM);
    it.filled_circle(diag_x, diag_y, 18, C_BLACK);
  }
}

inline void draw_confirm(Display &it, const Fonts &F, const esphome::ESPTime &now) {
  header_sub(it, F, now, "POTWIERDŹ");
  it.print(W / 2, 330, F.l, C_FG, TextAlign::CENTER, (confirm_title.empty() ? "Czy na pewno przełączyć?" : confirm_title).c_str());
  it.print(W / 2, 470, F.l, C_FG, TextAlign::CENTER, fit(it, F.l, confirm_label, W - 2 * M).c_str());
  std::string st = confirm_ent == E_VACUUM ? "Aktualny stan: " + vac_status_pl()
                 : confirm_ent != ENT_COUNT && st_ok(confirm_ent) ? "Aktualny stan: " + S[confirm_ent].state : "Stan nieznany";
  it.print(W / 2, 590, F.m, C_TXT_INACT, TextAlign::CENTER, st.c_str());
  constexpr int BW = (W - 2 * M - G) / 2, BY = 700, BH = 460;
  Act no; no.kind = A_CONFIRM_NO;
  Act yes; yes.kind = A_CONFIRM_YES;
  button(it, F, M, BY, BW, BH, ICON_CLOSE, "Anuluj", false, true, no);
  button(it, F, M + BW + G, BY, BW, BH, ICON_CHECK, "Potwierdź", true, true, yes);
}

// Główna funkcja rysująca - wywoływana z lambdy display.
inline void draw(Display &it, const Fonts &F, const esphome::ESPTime &now, int batt_pct) {
  g_it = &it;
  g_F = &F;
  last_refresh_ms = millis();  // polityka odświeżeń: patrz bg_refresh_delay()
  fast_pending = false;
  cur_month = now.is_valid() ? now.month : cur_month;
  now_ts = now.is_valid() ? (long) now.timestamp : 0;
  hits.clear();
  it.fill(C_BG);
  switch (page) {
    case P_HOME: draw_home(it, F, now); break;
    case P_COVER_DETAIL: draw_cover_detail(it, F, now); break;
    case P_CLIMATE_DETAIL: draw_climate_detail(it, F, now); break;
    case P_CONFIRM: draw_confirm(it, F, now); break;
    case P_VAC_DETAIL: draw_vac_detail(it, F, now); break;
    case P_DIAG: draw_diag(it, F, now); break;
    case P_WIENIA: draw_wienia(it, F, now); break;
    case P_AIR: draw_air(it, F, now); break;
    default: draw_room(it, F, now); break;
  }
  footer(it, F, batt_pct);
}

// ---------- dotyk ----------
// Powód blokady polecenia sterującego HA (nullptr = dozwolone). Sprawdzane przy rysowaniu ORAZ w momencie dotyku.
inline const char *block_reason(const Act &a) {
  switch (a.kind) {
    case A_TOGGLE: case A_COVER_CMD: case A_CLIMATE_TEMP: case A_CLIMATE_POWER: case A_CLIMATE_MODE:
      if (!ha_connected) return "brak połączenia z HA";
      if (a.ent == ENT_COUNT || !st_ok(a.ent)) return "urządzenie niedostępne";
      return nullptr;
    case A_VAC_CMD: return vac_block_reason(a.arg);
    default: return nullptr;
  }
}
inline Act blocked(const char *reason) {
  notice(std::string("Sterowanie zablokowane: ") + reason);
  Act n;
  n.kind = A_NOTICE;
  return n;
}
inline void set_pending(const Act &a, uint32_t now) {
  pending_ent = a.ent;
  pending_kind = a.kind;
  pending_text = a.label;
  pending_ms = now;
}

// Zwraca akcję do wykonania w HA (A_TOGGLE / A_COVER_CMD / A_CLIMATE_* / A_VAC_CMD), nawigację albo A_NOTICE
// (komunikat o blokadzie) - w każdym z tych przypadków wystarczy odświeżyć ekran / wywołać usługę.
inline Act touch(int x, int y) {
  uint32_t now = millis();
  if (last_touch_ms != 0 && now - last_touch_ms < 900) return Act{};  // antydrganie / dotyk w trakcie odświeżania
  if (page == P_DIAG) {
    int rx = x, ry = y;  // z YAML przychodzą współrzędne surowe (GT911 znormalizowane do rozmiaru ekranu)
    float fx = (float) rx / W, fy = (float) ry / H;
    if (cal_stage == 0) { cal_fx1 = fx; cal_fy1 = fy; cal_stage = 1; }
    else if (cal_stage == 1) {
      int m = calibrate_from(cal_fx1, cal_fy1, fx, fy);
      if (m >= 0) { touch_mode = m; touch_mode_dirty = true; cal_stage = 2; }
      else cal_stage = 3;
    }
    diag_rx = rx; diag_ry = ry;
    map_touch(rx, ry, x, y);
    diag_x = x; diag_y = y;
  } else {
    int rx = x, ry = y;
    map_touch(rx, ry, x, y);
  }
  for (auto it = hits.rbegin(); it != hits.rend(); ++it) {
    if (x < it->x || x >= it->x + it->w || y < it->y || y >= it->y + it->h) continue;
    last_touch_ms = now;
    Act a = it->act;
    switch (a.kind) {
      case A_NAV: back_page = P_HOME; page = a.page; break;
      case A_BACK: page = back_page; back_page = P_HOME; break;
      case A_OPEN_COVER: back_page = page; detail_ent = a.ent; page = P_COVER_DETAIL; break;
      case A_OPEN_CLIMATE: back_page = page; detail_ent = a.ent; page = P_CLIMATE_DETAIL; break;
      case A_OPEN_VAC: back_page = page; page = P_VAC_DETAIL; break;
      case A_CONFIRM: {
        Act in = a;
        in.kind = a.inner;
        if (const char *r = block_reason(in)) return blocked(r);
        back_page = page;
        confirm_act = in;
        confirm_ent = a.ent;
        confirm_label = a.label;
        confirm_title = a.title;
        page = P_CONFIRM;
        break;
      }
      case A_CONFIRM_NO: page = back_page; back_page = P_HOME; break;
      case A_CONFIRM_YES: {
        Act c = confirm_act;
        page = back_page;
        back_page = P_HOME;
        if (const char *r = block_reason(c)) return blocked(r);  // stan mógł się zmienić podczas potwierdzania
        set_pending(c, now);
        return c;
      }
      case A_TOGGLE: case A_COVER_CMD: case A_CLIMATE_TEMP: case A_CLIMATE_POWER: case A_CLIMATE_MODE: case A_VAC_CMD:
        if (const char *r = block_reason(a)) return blocked(r);
        set_pending(a, now);
        break;
      default: break;
    }
    return a;
  }
  if (page == P_DIAG) { last_touch_ms = now; Act d; d.kind = A_DIAG; return d; }
  return Act{};
}

// Powrót na HOME po bezczynności - zwraca true, jeśli trzeba odświeżyć ekran.
inline bool idle_check() {
  if (page == P_HOME) return false;
  if (millis() - last_touch_ms < IDLE_HOME_MS) return false;
  page = P_HOME;
  back_page = P_HOME;
  return true;
}

}  // namespace ui
