// Testy logiki UI (host, bez sprzętu). Kompilowane z -fsanitize=address,undefined przez tools/run_tests.sh.
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <random>
#include "esphome/core/hal.h"
#include "esphome/core/time.h"
#include "esphome/components/display/display.h"
#include "entities_gen.h"
#include "icons_gen.h"
#include "ui.h"
uint32_t g_millis = 1000000;
namespace esphome { namespace display { std::map<std::string, std::map<uint32_t,int>> g_widths; } }
using namespace ui;
static int fails = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)

static esphome::display::BaseFont f1{"f_l",64,false}, f2{"f_m",44,false}, f3{"f_s",32,false}, f4{"f_xl",120,false}, f5{"f_clock",190,false},
  f6{"f_xs",26,false}, i1{"f_ic_l",120,true}, i2{"f_ic_m",80,true}, i3{"f_ic_s",48,true}, f7{"f_temp",88,false};
static Fonts F{&f5,&f4,&f1,&f2,&f3,&f6,&i1,&i2,&i3,&f7};
static esphome::display::Display D;
static esphome::ESPTime T;

static void reset_all() {
  for (auto &s : S) s = EntState{};
  hits.clear(); page = P_HOME; back_page = P_HOME; pending_ent = ENT_COUNT; pending_text.clear(); notice_text.clear();
  ha_connected = true; wifi_ok = true; last_touch_ms = 0; fast_pending = false; last_refresh_ms = 0; season_mode = 0;
}
static void vac(const char *state, float feat = 31676, float batt = 80, bool charging = false) {
  set_state(E_VACUUM, state); set_num(E_VACUUM, F_FEAT, feat, .5f); set_num(E_VAC_BATTERY, F_NUM, batt, 1);
  set_state(E_VAC_CHARGING, charging ? "on" : "off");
}
static void render() { draw(D, F, T, 78); }
static Act tap(int x, int y) { g_millis += 2000; return touch(x, y); }
static bool find_hit(ActKind k, int arg, int &cx, int &cy) {
  for (auto &h : hits) if (h.act.kind == k && h.act.arg == arg) { cx = h.x + h.w / 2; cy = h.y + h.h / 2; return true; }
  return false;
}

int main() {
  T.hour = 14; T.minute = 35; T.day_of_month = 23; T.month = 11; T.day_of_week = 2; T.timestamp = 1795440900;
  esphome::display::g_quiet = true;
  std::setvbuf(stdout, nullptr, _IONBF, 0);

  now_ts = T.timestamp;  // czas "teraz" używany przez washer_info() (w firmware ustawia go draw())
  // --- ISO ---
  CHECK(iso_to_epoch("1970-01-01T00:00:00Z") == 0);
  CHECK(iso_to_epoch("2000-03-01T12:00:00+00:00") == 951912000);
  CHECK(iso_to_epoch("2026-11-23T14:35:00+01:00") == 1795440900);
  CHECK(iso_to_epoch("2026-11-23T13:35:00.123456+00:00") == 1795440900);
  CHECK(iso_to_epoch("unavailable") == -1);
  CHECK(iso_to_epoch("") == -1);

  // --- pralka ---
  reset_all();
  set_num(E_POWER_PRALKA, F_NUM, 400, 1); set_state(E_STATUS_PRALKA, "rinsing"); set_state(E_PRALKA_REMAINING, "2026-11-23T15:30:00+01:00");
  Washer w = washer_info(E_POWER_PRALKA, E_STATUS_PRALKA, E_PRALKA_REMAINING);
  CHECK(w.running && w.remain_min == 55);
  set_state(E_PRALKA_REMAINING, "2026-11-23T14:00:00+01:00");           // data w przeszłości -> brak czasu
  CHECK(washer_info(E_POWER_PRALKA, E_STATUS_PRALKA, E_PRALKA_REMAINING).remain_min == -1);
  set_state(E_PRALKA_REMAINING, "2026-11-25T14:00:00+01:00");           // > 24 h -> brak czasu
  CHECK(washer_info(E_POWER_PRALKA, E_STATUS_PRALKA, E_PRALKA_REMAINING).remain_min == -1);
  set_state(E_PRALKA_REMAINING, "unavailable");
  CHECK(washer_info(E_POWER_PRALKA, E_STATUS_PRALKA, E_PRALKA_REMAINING).remain_min == -1);
  set_state(E_STATUS_PRALKA, "end"); set_state(E_PRALKA_REMAINING, "2026-11-23T15:30:00+01:00");
  CHECK(!washer_info(E_POWER_PRALKA, E_STATUS_PRALKA, E_PRALKA_REMAINING).running);
  CHECK(washer_info(E_POWER_PRALKA, E_STATUS_PRALKA, E_PRALKA_REMAINING).remain_min == -1);  // po zakończeniu nie pokazuj czasu
  CHECK(fmt_remaining(55) == "55 min" && fmt_remaining(65) == "1:05 h" && fmt_remaining(-1) == "");
  // dryf daty końca < 2 min nie wywołuje odświeżenia
  set_state(E_PRALKA_REMAINING, "2026-11-23T15:30:00+01:00"); fast_pending = false;
  CHECK(!set_state(E_PRALKA_REMAINING, "2026-11-23T15:30:40+01:00"));
  CHECK(set_state(E_PRALKA_REMAINING, "2026-11-23T15:40:00+01:00"));

  // --- CO2 nigdy 0 ppm ---
  reset_all();
  Item it = mk(Item::SENSOR, E_TEMP_SALON, "Temperatura", ICON_THERMOMETER, E_HUM_SALON, "°C", 1, false, E_CO2_SALON);
  set_num(E_TEMP_SALON, F_NUM, 22, .1f);
  CHECK(describe(it).info1 == "CO2 —");
  set_num(E_CO2_SALON, F_NUM, 0, 1);
  CHECK(describe(it).info1 == "CO2 —");                                  // 0 -> traktowane jak brak
  set_num(E_CO2_SALON, F_NUM, NAN, 1);
  CHECK(describe(it).info1.find("0 ppm") == std::string::npos);
  set_num(E_CO2_SALON, F_NUM, 612, 1);
  CHECK(describe(it).info1 == "CO2 612 ppm");

  // --- klimatyzacja: wył. nie pokazuje odczytu jako temperatury pokoju ---
  reset_all();
  set_state(E_AC_MILA, "off"); set_num(E_AC_MILA, F_CUR, 21.8f, .1f);
  TileText ac = describe(mk(Item::CLIMATE, E_AC_MILA, "Klimatyzacja", ICON_AIR_CONDITIONER));
  CHECK(ac.value == "Wył." && ac.status == "Wyłączona" && ac.info1 == "Czujnik AC" && ac.info2 == "21,8°C" && ac.look == Look::INACTIVE);
  set_state(E_AC_MILA, "cool"); set_num(E_AC_MILA, F_TGT, 23, .1f);
  ac = describe(mk(Item::CLIMATE, E_AC_MILA, "Klimatyzacja", ICON_AIR_CONDITIONER));
  CHECK(ac.value == "21,8°C" && ac.status.find("23°") != std::string::npos && ac.look == Look::ACTIVE && ac.info1 == "Czujnik AC");
  set_state(E_DHW, "off"); set_num(E_DHW, F_CUR, 44, .1f);
  CHECK(describe(mk(Item::CLIMATE, E_DHW, "Ciepła woda (CWU)", ICON_WATER_BOILER)).status.rfind("CWU:", 0) == 0);

  // --- robot: macierz blokad ---
  reset_all();
  vac("docked");  CHECK(vac_block_reason(0) == nullptr && vac_block_reason(1) != nullptr && vac_block_reason(2) != nullptr);
  vac("cleaning"); CHECK(vac_block_reason(0) != nullptr && vac_block_reason(1) == nullptr && vac_block_reason(2) == nullptr);
  vac("returning"); CHECK(vac_block_reason(1) == nullptr && vac_block_reason(2) != nullptr && vac_block_reason(0) != nullptr);
  vac("paused"); CHECK(vac_block_reason(0) == nullptr && vac_block_reason(2) == nullptr && vac_block_reason(1) != nullptr);
  vac("idle");   CHECK(vac_block_reason(0) == nullptr && vac_block_reason(2) == nullptr);
  vac("error");  for (int c = 0; c < 3; c++) CHECK(vac_block_reason(c) != nullptr);
  vac("unavailable"); for (int c = 0; c < 3; c++) CHECK(vac_block_reason(c) != nullptr);
  vac("unknown"); for (int c = 0; c < 3; c++) CHECK(vac_block_reason(c) != nullptr);
  vac("docked", NAN); for (int c = 0; c < 3; c++) CHECK(vac_block_reason(c) != nullptr);        // brak informacji o funkcjach
  vac("docked", 31676 & ~VF_START); CHECK(vac_block_reason(0) != nullptr);                       // brak obsługi START
  vac("cleaning", 31676 & ~VF_PAUSE); CHECK(vac_block_reason(1) != nullptr);
  vac("cleaning", 31676 & ~VF_RETURN); CHECK(vac_block_reason(2) != nullptr);
  vac("docked"); ha_connected = false; for (int c = 0; c < 3; c++) CHECK(vac_block_reason(c) != nullptr);
  CHECK(vac_status_pl() == "W stacji");
  ha_connected = true; set_state(E_VAC_CHARGING, "on"); CHECK(vac_status_pl() == "Ładuje");

  // --- robot: przepływ dotyku HOME -> START -> potwierdzenie -> polecenie -> oczekiwanie na HA ---
  reset_all(); vac("docked"); render();
  int bx, by;
  CHECK(find_hit(A_CONFIRM, 0, bx, by));
  Act a = tap(bx, by);
  CHECK(a.kind == A_CONFIRM && page == P_CONFIRM && !pending_active());     // START nie wysyła od razu
  render();
  int yx, yy; CHECK(find_hit(A_CONFIRM_YES, 0, yx, yy));
  a = tap(yx, yy);
  CHECK(a.kind == A_VAC_CMD && a.arg == 0 && a.ent == E_VACUUM && pending_active() && page == P_HOME);
  set_num(E_VAC_BATTERY, F_NUM, 70, 1);                                      // zmiana baterii NIE potwierdza polecenia
  CHECK(pending_active());
  CHECK(set_state(E_VACUUM, "cleaning") && !pending_active());                // dopiero zmiana stanu
  // tap w kafelek (poza przyciskiem) otwiera szczegóły, nie uruchamia
  reset_all(); vac("docked"); render();
  Act n = tap(1420, 1100);
  CHECK(n.kind == A_OPEN_VAC && page == P_VAC_DETAIL && !pending_active());
  // HA offline w trakcie potwierdzania -> blokada
  reset_all(); vac("docked"); render(); find_hit(A_CONFIRM, 0, bx, by); tap(bx, by); render();
  find_hit(A_CONFIRM_YES, 0, yx, yy); ha_connected = false;
  a = tap(yx, yy);
  CHECK(a.kind == A_NOTICE && !pending_active() && notice_active());
  // szczegóły: przyciski zablokowane gdy offline (brak obszarów dotykowych)
  reset_all(); vac("docked"); ha_connected = false; page = P_VAC_DETAIL; render();
  CHECK(!find_hit(A_VAC_CMD, 0, bx, by) && !find_hit(A_VAC_CMD, 1, bx, by) && !find_hit(A_VAC_CMD, 2, bx, by));
  ha_connected = true; render(); CHECK(find_hit(A_VAC_CMD, 0, bx, by) && !find_hit(A_VAC_CMD, 1, bx, by));
  // podwójne polecenie podczas oczekiwania jest blokowane
  a = tap(bx, by); CHECK(a.kind == A_VAC_CMD && pending_active());
  render(); CHECK(!find_hit(A_VAC_CMD, 0, bx, by));

  // --- blokady innych urządzeń ---
  reset_all(); set_state(E_COVER_SALON, "unavailable"); page = P_COVERS; render();
  int cx, cy; CHECK(!find_hit(A_OPEN_COVER, 0, cx, cy));
  reset_all(); set_state(E_POMPA, "on"); page = P_OGROD; render();
  ha_connected = false; Act t = tap(M + 10, 184 + 2 * 0 + 554 + 24 + 10);
  CHECK(t.kind == A_NOTICE || t.kind == A_NONE);
  // zawór wody wymaga potwierdzenia
  reset_all(); set_state(E_ZAWOR_WODY, "on"); page = P_GOSP; render();
  CHECK(find_hit(A_CONFIRM, 0, cx, cy));
  Act c = tap(cx, cy); CHECK(c.kind == A_CONFIRM && page == P_CONFIRM && !pending_active());

  // --- polityka odświeżania ---
  reset_all(); g_millis = 1000000; render();                                   // draw() ustawia last_refresh_ms = teraz
  g_millis += 1000; set_num(E_TEMP_SALON, F_NUM, 22.0f, .2f);
  CHECK(!set_num(E_TEMP_SALON, F_NUM, 22.1f, .2f));                            // poniżej progu -> brak odświeżenia
  CHECK(set_num(E_TEMP_SALON, F_NUM, 22.5f, .2f));
  CHECK(bg_refresh_delay() >= 170000);                                         // odczyt czujnika: odstęp ~3 min
  set_state(E_AC_SALON, "cool");
  CHECK(bg_refresh_delay() <= 15000 && bg_refresh_delay() >= 5000);            // zmiana stanu: ~15 s

  // --- sezon ---
  reset_all(); cur_month = 7; CHECK(summer()); cur_month = 12; CHECK(!summer()); season_mode = 1; CHECK(summer()); season_mode = 2; cur_month = 7; CHECK(!summer());


  // ======================= iteracja 5: Wienia, Airly, energia miesięczna =======================
  auto has_text = [&](const char *needle) {
    for (auto &t : esphome::display::g_texts) if (t.text.find(needle) != std::string::npos) return true;
    return false;
  };
  auto render_rec = [&]() { esphome::display::g_texts.clear(); esphome::display::g_rects.clear(); esphome::display::g_record = true; render(); esphome::display::g_record = false; };
  auto find_temp_hit = [&](float val, int &hx, int &hy) {
    for (auto &h : hits) if (h.act.kind == A_CLIMATE_TEMP && std::fabs(h.act.val - val) < 0.001f) { hx = h.x + h.w / 2; hy = h.y + h.h / 2; return true; }
    return false;
  };
  auto find_mode_hit = [&](const char *mode, int &hx, int &hy) {
    for (auto &h : hits) if (h.act.kind == A_CLIMATE_MODE && h.act.mode == mode) { hx = h.x + h.w / 2; hy = h.y + h.h / 2; return true; }
    return false;
  };
  auto wienia_demo = [&]() {
    set_state(E_WIENIA, "heat_cool"); set_num(E_WIENIA, F_CUR, 19.5f, .2f); set_num(E_WIENIA, F_TGT, 20.0f, .1f);
    set_text(E_WIENIA, T_MODES, "['heat_cool', 'off']"); set_num(E_TEMP_WIENIA, F_NUM, 18.6f, .2f);
  };

  // --- Airly: klasyfikacja CAQI ---
  reset_all();
  CHECK(air_cat() == -1 && std::string(air_name(-1)) == "Brak danych");           // brak odczytu != dobra jakość
  struct { float v; int cat; } caqi[] = {{0, AQ_VERY_LOW}, {25, AQ_VERY_LOW}, {25.1f, AQ_LOW}, {50, AQ_LOW}, {50.1f, AQ_MEDIUM},
                                        {75, AQ_MEDIUM}, {75.1f, AQ_HIGH}, {100, AQ_HIGH}, {100.1f, AQ_VERY_HIGH}, {125, AQ_VERY_HIGH},
                                        {125.1f, AQ_EXTREME}, {400, AQ_EXTREME}, {999, AQ_EXTREME}};
  for (auto &c : caqi) { set_num(E_AIR_CAQI, F_NUM, c.v, .01f); CHECK(air_cat() == c.cat); CHECK(air_bad(air_cat()) == (c.v > 75)); }
  for (float bad : {NAN, -5.0f, 1000.0f, 99999.0f}) { set_num(E_AIR_CAQI, F_NUM, bad, .01f); CHECK(air_cat() == -1); }
  set_num(E_AIR_CAQI, F_NUM, 60, .1f); set_text(E_AIR_CAQI, T_LEVEL, "high");       // level gorszy od wartości -> gorsza kategoria
  CHECK(air_cat() == AQ_HIGH);
  set_num(E_AIR_CAQI, F_NUM, 80, .1f); set_text(E_AIR_CAQI, T_LEVEL, "very low");   // wartość gorsza od level -> gorsza kategoria
  CHECK(air_cat() == AQ_HIGH);
  set_text(E_AIR_CAQI, T_LEVEL, "VERY_HIGH"); CHECK(air_cat() == AQ_VERY_HIGH);    // normalizacja zapisu
  set_text(E_AIR_CAQI, T_LEVEL, "bzdura"); CHECK(air_cat() == AQ_HIGH);             // nieznany level jest ignorowany
  set_num(E_AIR_CAQI, F_NUM, NAN, .1f); set_text(E_AIR_CAQI, T_LEVEL, "very low"); CHECK(air_cat() == -1);  // level nie zastępuje odczytu

  // --- HOME: kolory kafelka Powietrze (dobre = biały, CAQI > 75 = czarny) i stan brak danych ---
  {
    constexpr int CW_ = (W - 2 * M - 3 * G) / 4, RH_ = (H - FOOT_H - 236 - 3 * G - 8) / 4;
    const int ax = M + 2 * (CW_ + G), ay = 236 + 3 * (RH_ + G);
    auto air_fill_black = [&]() {   // card(ACTIVE): rrect -> prostokąt (x+22, y, w-44, h) w kolorze 0
      for (auto &r : esphome::display::g_rects) if (r.x == ax + 22 && r.y == ay && r.w == CW_ - 44 && r.h == RH_) return r.c == 0;
      return false;
    };
    reset_all(); render_rec(); CHECK(has_text("Brak danych") && !air_fill_black() && has_text("Powietrze"));
    for (float v : {10.0f, 40.0f, 70.0f, 75.0f}) { reset_all(); set_num(E_AIR_CAQI, F_NUM, v, .1f); render_rec(); CHECK(!air_fill_black()); CHECK(!has_text("Brak danych")); }
    for (float v : {75.1f, 90.0f, 110.0f, 160.0f, 400.0f}) { reset_all(); set_num(E_AIR_CAQI, F_NUM, v, .1f); render_rec(); CHECK(air_fill_black()); }
    reset_all(); set_num(E_AIR_CAQI, F_NUM, 20, .1f); render_rec(); CHECK(has_text("Bardzo dobra") && has_text("CAQI"));
    reset_all(); set_num(E_AIR_CAQI, F_NUM, 60, .1f); render_rec(); CHECK(has_text("Umiarkowana"));
    reset_all(); set_num(E_AIR_CAQI, F_NUM, 80, .1f); render_rec(); CHECK(has_text("Zła") && !has_text("Bardzo zła"));
    reset_all(); set_num(E_AIR_CAQI, F_NUM, 130, .1f); render_rec(); CHECK(has_text("Ekstremalna"));
  }

  // --- HOME: martwe obszary dotyku po podmianie kafelków ---
  {
    reset_all();
    set_state(E_HEATING, "heat"); set_state(E_DHW, "off"); for (Ent e : {E_COVER_SALON}) set_state(e, "open");
    set_state(E_AC_SALON, "off"); set_state(E_AC_BIANKA, "off"); set_state(E_AC_MILA, "off"); vac("docked");
    set_num(E_AIR_CAQI, F_NUM, 80, .1f); wienia_demo(); set_num(E_POWER_DOM, F_NUM, 612, 1);
    render();
    constexpr int CW_ = (W - 2 * M - 3 * G) / 4, RH_ = (H - FOOT_H - 236 - 3 * G - 8) / 4;
    auto cell_center = [&](int c, int r, int &x, int &y) { x = M + c * (CW_ + G) + CW_ / 2; y = 236 + r * (RH_ + G) + RH_ / 4; };
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
      if (r == 0 && c == 3) continue;                       // Pobór mocy: kafelek informacyjny (bez nawigacji)
      int x, y; cell_center(c, r, x, y);
      bool covered = false;
      for (auto &h : hits) if (x >= h.x && x < h.x + h.w && y >= h.y && y < h.y + h.h) covered = true;
      CHECK(covered);                                       // żadnego martwego kafelka
    }
    for (auto &h : hits) CHECK(h.x >= M - 10 && h.y >= 236 && h.x + h.w <= W - M + 10 && h.y + h.h <= 236 + 4 * (RH_ + G));  // brak obszarów poza siatką
    int x, y;
    cell_center(1, 3, x, y); { Act a = tap(x, y); CHECK(a.kind == A_NAV && page == P_WIENIA); }
    reset_all(); wienia_demo(); set_num(E_AIR_CAQI, F_NUM, 80, .1f); vac("docked"); render();
    cell_center(2, 3, x, y); { Act a = tap(x, y); CHECK(a.kind == A_NAV && page == P_AIR); }
    reset_all(); render();
    cell_center(0, 0, x, y); { Act a = tap(x, y); CHECK(a.kind == A_NAV && page == P_OGROD); }           // Taras nadal prowadzi do Ogrodu
    reset_all(); render();
    cell_center(2, 1, x, y); { Act a = tap(x, y); CHECK(a.kind == A_NAV && page == P_GOSP); }            // Pralka nadal prowadzi do Gospodarczych
    // HOME zawiera tylko jeden kafelek Taras i jeden Wienia, a "Ogród / taras" oraz "Gospodarcze" zniknęły
    reset_all(); render_rec();
    CHECK(has_text("Taras") && has_text("Wienia") && has_text("Powietrze") && !has_text("Ogród / taras") && !has_text("Gospodarcze"));
  }

  // --- Wienia: sterowanie nastawą (potwierdzenie dopiero po zmianie nastawy z HA) ---
  reset_all(); wienia_demo(); page = P_WIENIA; render();
  {
    int hx, hy;
    CHECK(find_temp_hit(20.5f, hx, hy) && find_temp_hit(19.5f, hx, hy));                 // krok domyślny 0,5°C
    find_temp_hit(20.5f, hx, hy);
    Act a = tap(hx, hy);
    CHECK(a.kind == A_CLIMATE_TEMP && a.ent == E_WIENIA && std::fabs(a.val - 20.5f) < 0.001f && pending_active() && pending_kind == A_CLIMATE_TEMP);
    CHECK(pending_text.find("20,5") != std::string::npos);
    set_num(E_WIENIA, F_CUR, 19.9f, .2f); set_state(E_WIENIA, "heat");                    // odczyt / zmiana trybu NIE potwierdza nastawy
    CHECK(pending_active());
    set_num(E_WIENIA, F_TGT, 20.5f, .1f);                                                 // zmiana atrybutu temperature = potwierdzenie z HA
    CHECK(!pending_active() && pending_kind == A_NONE);
  }
  // krok i zakres z atrybutów HA; granice wyłączają przyciski
  reset_all(); wienia_demo(); set_num(E_WIENIA, F_TSTEP, 1.0f, .01f); set_num(E_WIENIA, F_TMAX, 21.0f, .1f); set_num(E_WIENIA, F_TGT, 21.0f, .1f); page = P_WIENIA; render();
  { int hx, hy; CHECK(find_temp_hit(20.0f, hx, hy) && !find_temp_hit(22.0f, hx, hy) && !find_temp_hit(21.0f + 1.0f, hx, hy)); }
  // zmiana nastawy bezpośrednio w HA aktualizuje ekran (bez pending)
  reset_all(); wienia_demo(); page = P_WIENIA; g_millis = 1000000; render();
  CHECK(set_num(E_WIENIA, F_TGT, 22.5f, .1f) && S[E_WIENIA].tgt == 22.5f);
  render_rec(); CHECK(has_text("22,5°C"));
  // blokady: brak HA / niedostępny termostat
  reset_all(); wienia_demo(); page = P_WIENIA; ha_connected = false; render();
  { int hx, hy; if (find_temp_hit(20.5f, hx, hy)) { Act a = tap(hx, hy); CHECK(a.kind == A_NOTICE && !pending_active()); } else CHECK(false); }
  reset_all(); set_state(E_WIENIA, "unavailable"); page = P_WIENIA; render();
  { int hx, hy; CHECK(!find_temp_hit(20.5f, hx, hy) && !find_mode_hit("off", hx, hy)); }
  // --- Wienia: tryb (climate.set_hvac_mode) tylko gdy obsługiwany ---
  reset_all(); wienia_demo(); page = P_WIENIA; render();
  {
    int hx, hy;
    CHECK(!find_mode_hit("heat_cool", hx, hy));            // aktywny tryb: przycisk bez obszaru dotyku
    CHECK(find_mode_hit("off", hx, hy) && !find_mode_hit("heat", hx, hy));   // 'heat' nie jest zgłoszone => brak przycisku
    Act a = tap(hx, hy);
    CHECK(a.kind == A_CLIMATE_MODE && a.mode == "off" && a.ent == E_WIENIA && pending_active() && pending_kind == A_CLIMATE_MODE);
    set_num(E_WIENIA, F_TGT, 20.5f, .1f); set_num(E_WIENIA, F_CUR, 19.0f, .2f);          // atrybuty nie potwierdzają zmiany trybu
    CHECK(pending_active());
    set_state(E_WIENIA, "off"); CHECK(!pending_active());                                  // zmiana stanu = potwierdzenie
    render(); CHECK(find_mode_hit("heat_cool", hx, hy) && !find_mode_hit("off", hx, hy));
    CHECK(!find_temp_hit(20.5f, hx, hy));                                                  // po wyłączeniu nastawa niedostępna
  }
  reset_all(); wienia_demo(); set_text(E_WIENIA, T_MODES, ""); page = P_WIENIA; render_rec();   // brak informacji o trybach -> brak przycisków
  { int hx, hy; CHECK(!find_mode_hit("off", hx, hy) && !find_mode_hit("heat", hx, hy) && has_text("Zmiana trybu niedostępna")); }
  // formaty listy hvac_modes (zwykła lista, repr enumów HA, JSON); 'heat' != 'heat_cool'
  CHECK(has_hvac_mode("['off', 'heat']", "heat") && has_hvac_mode("[<HVACMode.HEAT: 'heat'>, <HVACMode.OFF: 'off'>]", "off"));
  CHECK(has_hvac_mode("[\"off\",\"auto\"]", "auto") && !has_hvac_mode("['heat_cool']", "heat") && !has_hvac_mode("", "off"));
  { reset_all(); set_text(E_WIENIA, T_MODES, "['off', 'heat', 'heat_cool', 'auto']"); ModeOpt mo[3]; CHECK(wienia_modes(mo) == 3 && std::string(mo[2].mode) == "heat_cool"); }
  { reset_all(); set_text(E_WIENIA, T_MODES, "['off', 'auto']"); ModeOpt mo[3]; CHECK(wienia_modes(mo) == 2 && std::string(mo[1].mode) == "auto"); }
  // HOME: krótki stan ogrzewania + ujemna temperatura, brak danych
  reset_all(); wienia_demo(); set_text(E_WIENIA, T_ACTION, "heating"); CHECK(wienia_state_short() == "Grzeje");
  set_text(E_WIENIA, T_ACTION, "idle"); CHECK(wienia_state_short() == "Czuwa");
  set_text(E_WIENIA, T_ACTION, ""); CHECK(wienia_state_short() == "Auto");
  set_state(E_WIENIA, "off"); CHECK(wienia_state_short() == "Wył.");
  set_state(E_WIENIA, "unavailable"); CHECK(wienia_state_short() == "—");
  reset_all(); wienia_demo(); set_num(E_TEMP_WIENIA, F_NUM, -12.5f, .2f); render_rec(); CHECK(has_text("-12,5°C"));
  reset_all(); set_num(E_TEMP_WIENIA, F_NUM, NAN, .2f); render_rec(); CHECK(has_text("brak danych"));

  // --- energia miesięczna: rzeczywista jednostka z HA, bez przeliczeń ---
  reset_all(); set_num(E_ENERGY_MONTH, F_NUM, 317.56f, 1.0f);
  CHECK(energy_month_text() == "");                                     // brak potwierdzonej jednostki => brak wartości
  set_text(E_ENERGY_MONTH, T_UNIT, "unknown"); CHECK(energy_month_text() == "");
  set_text(E_ENERGY_MONTH, T_UNIT, "kWh"); CHECK(energy_month_text() == "318 kWh");
  set_num(E_ENERGY_MONTH, F_NUM, 5.0f, 1.0f); CHECK(energy_month_text() == "5,0 kWh");
  set_num(E_ENERGY_MONTH, F_NUM, 317000.0f, 1.0f); set_text(E_ENERGY_MONTH, T_UNIT, "Wh"); CHECK(energy_month_text() == "317000 Wh");   // bez konwersji
  set_num(E_ENERGY_MONTH, F_NUM, NAN, 1.0f); CHECK(energy_month_text() == "");
  reset_all(); set_num(E_POWER_DOM, F_NUM, 612, 1); set_num(E_ENERGY_MONTH, F_NUM, 317.56f, 1.0f); set_text(E_ENERGY_MONTH, T_UNIT, "kWh"); render_rec();
  CHECK(has_text("612 W") && has_text("Miesiąc: 318 kWh") && has_text("Pobór mocy"));
  reset_all(); set_num(E_POWER_DOM, F_NUM, 612, 1); render_rec(); CHECK(has_text("612 W") && has_text("Miesiąc: —"));

  // --- filtr odświeżeń ePaper: dane widoczne tylko na ekranie szczegółów nie odświeżają HOME ---
  reset_all(); page = P_HOME;
  CHECK(!set_num(E_AIR_PM1, F_NUM, 35, 1.0f) && S[E_AIR_PM1].num == 35);   // wartość zapisana, ale bez odświeżenia
  CHECK(!set_num(E_AIR_PRESS, F_NUM, 1005, 2.0f) && !set_num(E_AIR_HUM, F_NUM, 90, 2.0f) && !set_num(E_AIR_TEMP, F_NUM, 3, .5f) && !set_num(E_AIR_PM10, F_NUM, 70, 1.0f));
  CHECK(!set_text(E_AIR_CAQI, T_ADVICE, "porada"));
  CHECK(set_num(E_AIR_CAQI, F_NUM, 60, .1f) && set_text(E_AIR_CAQI, T_LEVEL, "medium"));   // CAQI/level widoczne na HOME
  CHECK(set_num(E_TEMP_WIENIA, F_NUM, 19, .2f) && set_state(E_WIENIA, "heat"));            // Wienia widoczna na HOME
  CHECK(!set_text(E_WIENIA, T_MODES, "['off']"));
  CHECK(set_num(E_ENERGY_MONTH, F_NUM, 10, 1.0f));
  season_mode = 1; CHECK(!set_num(E_ENERGY_MONTH, F_NUM, 20, 1.0f)); season_mode = 0;   // sezon basenu: kafelek mocy ukryty
  page = P_AIR;
  CHECK(set_num(E_AIR_PM1, F_NUM, 50, 1.0f) && set_text(E_AIR_CAQI, T_ADVICE, "inna porada") && !set_num(E_TEMP_WIENIA, F_NUM, 25, .2f));
  page = P_WIENIA; CHECK(set_text(E_WIENIA, T_MODES, "['heat']") && set_num(E_TEMP_WIENIA, F_NUM, 26, .2f));
  page = P_SALON; CHECK(!set_num(E_TEMP_WIENIA, F_NUM, 27, .2f));
  // polecenia innych urządzeń: ścisłość potwierdzeń nie zmienia klimatyzacji (A_CLIMATE_TEMP potwierdza nastawa)
  reset_all(); set_state(E_AC_SALON, "cool"); set_num(E_AC_SALON, F_CUR, 23, .1f); set_num(E_AC_SALON, F_TGT, 23, .1f);
  pending_ent = E_AC_SALON; pending_kind = A_CLIMATE_TEMP;
  set_num(E_AC_SALON, F_CUR, 24, .1f); CHECK(pending_active()); set_num(E_AC_SALON, F_TGT, 24, .1f); CHECK(!pending_active());
  pending_ent = E_AC_SALON; pending_kind = A_CLIMATE_POWER; set_num(E_AC_SALON, F_CUR, 25, .1f); CHECK(!pending_active());   // zachowanie dotychczasowe
  pending_ent = ENT_COUNT; pending_kind = A_NONE;

  // --- ekran JAKOŚĆ POWIETRZA: wartości, porada, brak danych, długie teksty ---
  reset_all(); page = P_AIR;
  set_num(E_AIR_CAQI, F_NUM, 78.3f, .1f); set_text(E_AIR_CAQI, T_LEVEL, "high");
  set_text(E_AIR_CAQI, T_ADVICE, "Jakość powietrza jest zła! Osoby chore, starsze, kobiety w ciąży oraz małe dzieci powinny unikać przebywania na wolnym powietrzu.");
  set_num(E_AIR_PM1, F_NUM, 35.2f, .1f); set_num(E_PM25_OUT, F_NUM, 62.3f, .1f); set_num(E_AIR_PM10, F_NUM, 72.0f, .1f);
  set_num(E_AIR_TEMP, F_NUM, -3.0f, .1f); set_num(E_AIR_HUM, F_NUM, 91.4f, .1f); set_num(E_AIR_PRESS, F_NUM, 1005.1f, .1f);
  render_rec();
  CHECK(has_text("78") && has_text("Zła") && has_text("PM1") && has_text("PM2.5") && has_text("PM10") && has_text("-3,0°C") && has_text("91%") && has_text("1005"));
  CHECK(has_text("Porada Airly") && has_text("Jakość powietrza jest zła!"));
  CHECK(hits.size() == 1);                                                 // tylko przycisk Home
  reset_all(); page = P_AIR; render_rec();
  CHECK(has_text("Brak danych") && has_text("Brak danych z Airly") && !has_text("Bardzo dobra") && !has_text("Dobra"));
  reset_all(); page = P_AIR; set_num(E_AIR_CAQI, F_NUM, 30, .1f); render_rec(); CHECK(has_text("Brak porady z Airly") && has_text("Dobra"));
  { std::string longadv; for (int i = 0; i < 60; i++) longadv += "bardzo długa porada o jakości powietrza "; reset_all(); page = P_AIR;
    set_num(E_AIR_CAQI, F_NUM, 130, .1f); set_text(E_AIR_CAQI, T_ADVICE, longadv); render_rec(); CHECK(has_text("Porada zbyt długa") && has_text("Ekstremalna")); }
  // sanitize: nieobsługiwane znaki, cudzysłowy typograficzne, ucięte sekwencje UTF-8
  CHECK(sanitize("zażółć gęślą jaźń") == "zażółć gęślą jaźń");
  CHECK(sanitize("a \xE2\x80\x9Ex\xE2\x80\x9D {y} ~") == "a x ?y? ?");
  CHECK(sanitize("ab\xC3") == "ab?" && sanitize("\xE2\x82") == "?" && sanitize("x\ny") == "x y");
  { reset_all(); auto lines = wrap_text(D, F.m, "ala ma kota a kot ma ale bardzo bardzo długie słowo zażółćgęśląjaźńzażółćgęśląjaźńzażółćgęśląjaźń", 300);
    CHECK(lines.size() >= 3); for (auto &l : lines) CHECK(fits(D, F.m, l, 300) || l.size() < 3); }

  // --- fuzz: losowe stany, dotyk i strony pod ASan/UBSan ---
  std::mt19937 rng(12345);
  const char *vs[] = {"docked","cleaning","returning","paused","idle","error","unavailable","unknown",""};
  const char *cs[] = {"open","closed","opening","closing","unavailable","unknown",""};
  size_t maxhits = 0;
  for (int i = 0; i < 6000; i++) {
    for (int e = 0; e < ENT_COUNT; e++) {
      int r = rng() % 7;
      if (r == 0) set_state((Ent) e, vs[rng() % 9]);
      else if (r == 1) set_state((Ent) e, cs[rng() % 7]);
      else if (r == 2) { set_num((Ent) e, (Field) (rng() % 8), (rng() % 5 == 0) ? NAN : (float) (rng() % 4000) / 10.f - 50, .1f); }
      else if (r == 3) set_state((Ent) e, "2026-11-23T1" + std::to_string(rng() % 10) + ":30:00+01:00");
      else if (r == 4) { static const char *const txt[] = {"", "high", "very low", "['off', 'heat']", "kWh", "unknown", "zażółć gęślą jaźń", "\xC3", "\xE2\x82", "a \xE2\x80\x9C" "b\xE2\x80\x9D {c}", "[\"off\",\"auto\"]", "Wh"};
        set_text((Ent) e, (TextField) (rng() % 6), txt[rng() % 12]); }
    }
    ha_connected = rng() % 6 != 0; wifi_ok = rng() % 8 != 0; season_mode = rng() % 3; T.month = 1 + rng() % 12;
    if (rng() % 4 == 0) page = (Page) (rng() % 17);
    render(); maxhits = std::max(maxhits, hits.size());
    for (int k = 0; k < 3; k++) {
      Act a2 = tap(rng() % W, rng() % H);
      if (a2.kind == A_VAC_CMD) CHECK(vac_block_reason(a2.arg) == nullptr || pending_active());
      if (a2.kind == A_TOGGLE || a2.kind == A_COVER_CMD) CHECK(ha_connected);   // nigdy komenda przy offline HA
      CHECK(a2.ent == ENT_COUNT || (int) a2.ent < ENT_COUNT);
    }
    if (rng() % 50 == 0) pending_ent = ENT_COUNT;
  }
  CHECK(maxhits < 64);
  // ---- kalibracja osi dotyku: dla każdego z 8 trybów symuluj surowe LG/PG i sprawdź odtworzony tryb ----
  for (int m = 0; m < 8; m++) {
    auto raw_of = [&](float sx, float sy, float &rx, float &ry) {  // odwrotność map_touch: ekran -> surowe
      float fx = sx, fy = sy;
      if (m & 4) fy = 1 - fy;
      if (m & 2) fx = 1 - fx;
      if (m & 1) std::swap(fx, fy);
      rx = fx; ry = fy;
    };
    float ax, ay, bx, by;
    raw_of(0.08f, 0.14f, ax, ay);  // LG
    raw_of(0.92f, 0.14f, bx, by);  // PG
    CHECK(calibrate_from(ax, ay, bx, by) == m);
    // pełny obieg: surowe punkty -> map_touch -> właściwy narożnik ekranu
    int x, y;
    map_touch((int) (ax * W), (int) (ay * H), x, y, m);
    CHECK(std::abs(x - (int) (0.08f * W)) < 3 && std::abs(y - (int) (0.14f * H)) < 3);
    map_touch((int) (bx * W), (int) (by * H), x, y, m);
    CHECK(std::abs(x - (int) (0.92f * W)) < 3 && std::abs(y - (int) (0.14f * H)) < 3);
  }
  CHECK(calibrate_from(0.1f, 0.1f, 0.12f, 0.1f) == -1);  // za małe przesunięcie -> kalibracja odrzucona
  CHECK(calibrate_from(0.1f, 0.1f, 0.9f, 0.7f) == -1);   // niespójne osie -> odrzucona
  // kreator na ekranie diagnostyki: 2 dotknięcia -> zapis trybu; mapowanie zastosowane do kolejnych dotknięć
  reset_all(); page = P_DIAG; cal_stage = 0; touch_mode = 0; touch_mode_dirty = false; render();
  // panel z odbiciem X: LG raw = (0.92, 0.14), PG raw = (0.08, 0.14)
  tap((int) (0.92f * W), (int) (0.14f * H)); CHECK(cal_stage == 1);
  tap((int) (0.08f * W), (int) (0.14f * H)); CHECK(cal_stage == 2 && touch_mode == 2 && touch_mode_dirty);
  render();
  tap((int) (0.92f * W), (int) (0.14f * H)); CHECK(std::abs(diag_x - (int) (0.08f * W)) < 3 && diag_rx == (int) (0.92f * W));
  touch_mode = 0; touch_mode_dirty = false; cal_stage = 0; page = P_HOME;
  // tryb 0 nie zmienia dotychczasowego zachowania nawigacji
  reset_all(); render();
  printf("%d sprawdzeń, %d niepowodzeń (max obszarów dotykowych na ekranie: %zu)\n", checks, fails, maxhits);
  return fails ? 1 : 0;
}
