# Raport – iteracja 4 (motyw jasny + kalibracja dotyku)

**Nie flashowano urządzenia, nie zmieniano HA/Lovelace/kontenerów, nie publikowano projektu.** Poprzedni raport: `docs/REPORT_iteration3.md`.

## Motyw (ciemny → jasny)
- Tło białe, tekst/ikony/ramki czarne lub ciemnoszare (`C_BORDER` 30, tekst pomocniczy 105/75), wysoki kontrast.
- Kafelek **aktywny**: czarne wypełnienie, biały tekst i ikona, bez ramki. **Nieaktywny / nawigacja / panele**: białe tło, czarna ramka 4 px, czarny tekst.
- **Niedostępny**: szara ramka i szary tekst; **błąd** (robot): gruba ramka 9 px. Pasek braku Wi-Fi/HA: czarny z białym tekstem; komunikaty: ciemnoszary pasek.
- Przycisk START na kafelku robota: czarny z białym tekstem; „Potwierdź” czarny, „Anuluj” z ramką; grafika rolety: ciemna ramka, jasna szyba, ciemne lamele.
- Układ HOME i ekranów szczegółów bez zmian. Zmiana w kodzie: stałe kolorów w `src/ui.h` + funkcja `card()` (jedno miejsce rysowania ramek).

## Dotyk
- Poprzednio: `touchscreen.transform: mirror_x: true` (z przykładu Seeed – tam tylko logowanie współrzędnych, bez weryfikacji celowania).
- Teraz: **brak transformacji sprzętowej** (`packages/hardware.yaml`); ESPHome podaje surowe współrzędne GT911 znormalizowane do 1872×1404. Transformację (`swap_xy`, `mirror_x`, `mirror_y`) stosuje `ui::map_touch()` wg trybu 0–7 (bity 1/2/4, kolejność jak w ESPHome: swap → lustro).
- **Ustawienia finalne: tryb 0 = swap_xy=false, mirror_x=false, mirror_y=false** (domyślnie, to hipoteza: opis „odbity” sugeruje, że poprzednie `mirror_x` było błędne). Display zostaje bez zmian (`mirror_x: true`, domyślny dla modelu).
- Prawdziwy tryb wyznacza **kreator na ekranie diagnostyki** (prawy biały przycisk GPIO4): dotknij zaczerniony róg LG, potem PG → `calibrate_from()` wylicza swap/mirror_x/mirror_y, zapisuje w pamięci urządzenia (`globals touch_mode_g`, `restore_value`), odrzuca niespójne odczyty. Ekran pokazuje tryb, współrzędne surowe i po transformacji oraz krzyż/kropkę w miejscu dotyku. Lewy biały przycisk (GPIO5) na tym ekranie: ręcznie kolejny tryb 0–7 i nowa kalibracja (działa też, gdy dotyk jest zupełnie nietrafiony).
- Nie wiem, jaka jest rzeczywista orientacja GT911 – **wymaga testu na urządzeniu**.

## Zmienione pliki
`src/ui.h`, `packages/hardware.yaml`, `packages/ui_logic.yaml` (globals), `e1003-panel.yaml` (odczyt trybu przy starcie), `tools/gen.py` (glif `_`), `tools/preview/{scenes.cpp,render.py,test_logic.cpp}`, `docs/preview/*`, `README.md`, ten raport.

## Weryfikacja
- `esphome config`: OK; `esphome compile`: OK. Flash 15,7 % (1 273 711 B), RAM 37,1 % (126 875 B).
- Testy hosta (ASan/UBSan): 20 198 sprawdzeń, 0 niepowodzeń (nowe: kalibracja dla wszystkich 8 trybów, odrzucanie niespójnych odczytów, przepływ kreatora).
- Podglądy: 38 scen, skrypt nie znalazł nakładań, ucięć ani brakujących glifów (po usunięciu zgłoszonych: ucięte teksty diagnostyki, brak glifu `_`). Przejrzane wzrokowo: home, diag_step2, vac_detail_cleaning, cover_detail.
- Podglądy: `docs/preview/*.png` (z ramką urządzenia) i `*_raw.png`; nowe: `diag`, `diag_step2`, `diag_done`.

---

(Poniżej: raport iteracji 3, nadal obowiązuje poza motywem i dotykiem opisanymi wyżej.)

# Raport – iteracja 3 (robot MOVA, klimatyzacja, audyt przed pierwszym flashowaniem)

Data: 2026-11-23. **Nie flashowano urządzenia, nie restartowano kontenerów, nie publikowano projektu, nie wysyłano żadnych poleceń do robota.**
Rejestr HA czytany wyłącznie do odczytu (pliki `.storage`, bez tokenów, bez API). Kompilacja/testy w jednorazowych kontenerach `docker run --rm` zamontowanych tylko na katalog projektu.
Raport poprzedniej iteracji: `docs/REPORT_iteration2.md`.

> **Nie deklaruję zgodności sprzętowej.** Wszystkie testy poniżej to kompilacja, testy logiki na hoście i podglądy z prawdziwego `src/ui.h`. Dotyk, odświeżanie ePaper, Wi-Fi i połączenie z HA wymagają testu na E1003.

## 1. Zmienione pliki
| Plik | Zmiana |
|---|---|
| `src/ui.h` | kafelek i ekran robota, generyczne potwierdzenie, blokady sterowania, polityka odświeżeń, stan klimatyzacji, CWU, diagnostyka dotyku, **poprawka błędu UTF-8 w `fit()`**, stopka Wi-Fi/HA/komunikaty |
| `entities.yaml` | +`vacuum`, `vac_battery`, `vac_charging` (kind `vacuum`), +5 ikon |
| `tools/gen.py` | kind `vacuum`, progi odświeżeń per typ czujnika, deduplikacja glifów, `glyphs.json`, `f_xl`/`f_temp` z pełnym zestawem używanych znaków |
| `packages/ui_logic.yaml` | skrypt `ha_vacuum_cmd` (vacuum.start/pause/return_to_base), `request_refresh` z limitem częstotliwości, log pamięci co 10 min |
| `packages/hardware.yaml` | dyspozytor `A_VAC_CMD`, flaga `wifi_ok`, przycisk GPIO4 = diagnostyka dotyku |
| `e1003-panel.yaml` | `api.reboot_timeout: 0s`, `wifi.reboot_timeout: 60min`, `wifi.on_connect/on_disconnect` |
| `tools/preview/*` | 36 scen, test pokrycia glifów, `test_logic.cpp`, atrapa z flagą wyciszenia |
| `tools/run_tests.sh`, `tools/esphome.sh` | testy z ASan/UBSan; `ESPHOME_DOCKER_ARGS` (port USB) |
| `docs/preview/*.png` | 36 scen × (ramka + `_raw`) |

Inne ekrany (HOME poza ostatnim kafelkiem, strony pokoi, temperatury 88 px, CO2/wilgotność, czas prania, sezonowy basen) – bez zmian układu.

## 2. Robot MOVA – potwierdzone encje (odczyt rejestru HA)
| Rola | Encja | Uwagi |
|---|---|---|
| Główna | `vacuum.p50_pro_ultra` | integracja `dreame_vacuum`, `supported_features = 31676` |
| Bateria | `sensor.p50_pro_ultra_battery_level` | device_class battery; **nie** atrybut vacuum (brak bitu BATTERY=64) |
| Ładowanie | `binary_sensor.p50_pro_ultra_charging_state` | `on` = ładuje |
| Mapa | `camera.p50_pro_ultra_map_1` | w rejestrze jako „Zapisana mapa 1” (bieżąca: `camera.p50_pro_ultra_map`); **nieużywana** – mapa nie jest implementowana |

Rozkodowanie `supported_features` 31676 → obsługiwane: START (8192), PAUSE (4), RETURN_HOME (16), STOP (8), STATE, STATUS, FAN_SPEED (32), LOCATE (512), SEND_COMMAND, MAP (2048) oraz bit 16384 (najpewniej CLEAN_AREA – nie zweryfikowałem w źródłach HA, panel go nie używa). Brak: TURN_ON/TURN_OFF, BATTERY, CLEAN_SPOT.

**Czego nie sprawdziłem:** rzeczywistych stanów robota (brak w `restore_state`, a do API HA nie mam i nie użyłem tokenu). Stany `cleaning/docked/idle/paused/returning/error` to standard HA `VacuumActivity`; integracja `dreame_vacuum` jest zewnętrzna (custom) – jej zachowanie przy `idle`/`paused` zweryfikuj na żywo. Dashboard używa także atrybutów `status`/`charging` (np. „sleeping”) – panel ich nie używa.

### Funkcje sterowania (natywne usługi domeny `vacuum`)
| Przycisk | Usługa HA | Warunek (sprawdzany przy rysowaniu **i** w momencie dotyku) |
|---|---|---|
| Start / Wznów | `vacuum.start` | bit START; stan `docked`/`idle`/`paused` |
| Pauza | `vacuum.pause` | bit PAUSE; stan `cleaning`/`returning` |
| Do stacji | `vacuum.return_to_base` | bit RETURN_HOME; stan `cleaning`/`paused`/`idle` |

Nie użyto `vacuum.stop`, `locate`, `clean_area`, `send_command` ani żadnych wymyślonych usług.

Zachowanie:
- Kafelek HOME (ostatni, zamiast „Światło salon”): ikona robota, nazwa **MOVA**, stan (Sprząta / W stacji / Ładuje / Wstrzymany / Wraca do stacji / Bezczynny / BŁĄD / NIEDOSTĘPNY), bateria w rogu. Jasne tło = sprząta/wraca; ciemne = stacja/bezczynny/ładuje/pauza; **biała gruba ramka** = błąd; **ramka szara + „NIEDOSTĘPNY”** = unavailable.
- Dotknięcie kafelka = ekran szczegółów (bez uruchamiania). Skrót **START/WZNÓW** w kafelku to osobny przycisk, który otwiera **ekran potwierdzenia** („Uruchomić sprzątanie?”) – dopiero „Potwierdź” wysyła polecenie.
- Ekran szczegółów: stan, bateria, ładowanie, trzy duże przyciski (Start, Pauza/Wznów, Do stacji) – wyłączone (bez obszaru dotykowego), gdy HA offline, robot unavailable, brak `supported_features` lub stan na to nie pozwala; powód wypisany nad przyciskami.
- Brak optymizmu: po poleceniu stopka „Oczekiwanie na HA: MOVA: …”; potwierdza **wyłącznie zmiana stanu** `vacuum` (zmiana baterii/atrybutów nie), po 30 s „Brak potwierdzenia z HA”. W czasie oczekiwania kolejne polecenie do robota jest blokowane.

## 3. Klimatyzacja
Wyjaśnienie liczby na kafelku: pokazywało `current_temperature` – dla `climate.midea_ac_workroom_2` (platforma `esphome`) to odczyt **czujnika samej klimatyzacji**, nie temperatura pokoju ani nastawa; stąd zbieżność z pokojem. Teraz:
- AC wyłączona: **„Wył.”** + status „Wyłączona”; odczyt tylko pomocniczo, podpisany „Czujnik AC 21,8°C”.
- AC włączona: odczyt jednostki + podpis „Czujnik AC”, status „Chłodzenie → 23°” (nastawa osobno, z atrybutu `temperature`).
- Szczegóły: „Odczyt czujnika klimatyzatora”, „Nastawa”, tryb, praca (`hvac_action`), wentylator, **„Pokój (czujnik)”** z osobnego czujnika, zakres i krok z atrybutów HA. Brakujące atrybuty nie są wyświetlane ani zgadywane.
- Zbieżność nazw `climate.klima_salon`: platforma `midea_dehumidifier_lan`, zakres 16–32, brak `target_temp_step` (panel używa 1 °C).

## 4. HOME – pozostałe
- „Światło salon” → MOVA; żaden inny kafelek nie przesunięty; temperatury pokoi 88 px, CO2/wilgotność, sezonowy basen, czas prania – bez zmian.
- CWU: kafelek „Ciepła woda” + status „CWU: …”; na stronie Gospodarczych „Ciepła woda (CWU)” oraz osobno „Zawór wody (odcięcie)” z ekranem potwierdzenia. (Rola `switch.zawor` nadal `status: check`.)
- Suszarka: tylko `sensor.suszarka_local_power` (W), „Pracuje” = moc > 5 W.

## 5. Audyt techniczny (13 punktów)
Legenda: **Z** = zweryfikowane źródłami/kompilacją/testami, **H** = wymaga testu na urządzeniu.

| # | Obszar | Wynik |
|---|---|---|
| 1 | Konfiguracja it8951 dla E1003 | **Z** (źródło `display.py`): model `seeed-reterminal-e1003` ustawia CS10/BUSY13/RST12, zasilanie 21+11, VCOM 1400, `force_temperature` 25, SPI 20 MHz; piny SPI/I2C/touch z wiki Seeed. Kompiluje się. **H**: obraz, kontrast, VCOM |
| 2 | Współrzędne GT911 | **Z** (źródło): surowe x/y normalizowane do rozmiaru wyświetlacza; rozdzielczość odczytywana z rejestrów układu. **Ryzyko**: nie wiem, czy układ raportuje 1872×1404 czy 1404×1872 → **H**, patrz diagnostyka dotyku (pkt 3) |
| 3 | Orientacja/transformacja | `display.transform` i `touchscreen.transform` = `mirror_x: true` (jak w dokumentacji Seeed). Dodano **ekran diagnostyki** (przycisk prawy biały GPIO4): cztery narożniki + współrzędne ostatniego dotyku. Jeśli osie się mylą: `swap_xy`/`mirror_y` w `touchscreen.transform` |
| 4 | Częstotliwość odświeżania | **Z** (źródło `it8951.cpp`): w trybie **grayscale każde odświeżenie to pełny GC16** (migotanie ~1–2 s); `full_update_every` i szybkie DU działają tylko w trybie 1-bpp, którego UI nie używa (szarości). Wprowadzono limit (pkt 5) |
| 5 | Niepotrzebne pełne odświeżenia | **Poprawione i przetestowane** (`test_logic`): progi zmian per czujnik (temp 0,2 °C, wilgotność/PM 2, **CO2 25 ppm**, moc 5/50 W, bateria 1 %), data końca prania ignorowana przy dryfie < 2 min, w tle: zmiany stanu urządzeń co najmniej 15 s, odczyty czujników co najmniej 3 min od poprzedniego odświeżenia; dotyk odświeża od razu. Zegar na HOME co 5 min. **H**: czy 15 s/3 min jest akceptowalne dla panelu (zużycie, widoczne migotanie) |
| 6 | Ghosting (czarne tło + białe kafelki) | **H** – nie da się ocenić bez panelu. GC16 pełny ekran zwykle czyści obraz; jeśli pojawi się ghosting, zwiększ odstępy odświeżeń lub dodaj cykliczne pełne czyszczenie (nie zaimplementowano) |
| 7 | Utrata Wi-Fi | Baner „BRAK Wi-Fi — sterowanie zablokowane…” (`wifi.on_disconnect`), sterowanie blokowane. `wifi.reboot_timeout` 60 min (domyślnie 15) – panel nie restartuje się i nie miga co 15 min. Fallback AP `e1003-panel-fallback`. **H** |
| 8 | Utrata HA | Baner „BRAK POŁĄCZENIA Z HOME ASSISTANT…”; `api.reboot_timeout: 0s` (domyślnie 15 min → restart panelu przy każdej dłuższej przerwie HA). Po starcie `ha_connected = false` do pierwszego klienta API. **H**: czas wykrycia rozłączenia |
| 9 | Blokowanie niedostępnych urządzeń | **Z** (testy + fuzz 6000 iteracji): przy HA offline, `unavailable`/`unknown`, braku funkcji nie powstaje żadna komenda; brak obszaru dotykowego **i** ponowna kontrola w momencie dotyku (stan mógł się zmienić po rysowaniu); komunikat w stopce |
| 10 | Potwierdzanie poleceń | **Z**: stopka „Oczekiwanie na HA…”, czyszczenie wyłącznie przez zmianę stanu (robot) / zmianę atrybutu (nastawa, pozycja), po 30 s komunikat o braku potwierdzenia |
| 11 | `unknown` / `unavailable` | **Z**: kafelki UNAVAIL, „—”, CO2 ≤ 0 lub NaN → „CO2 —” (nigdy „0 ppm”), przetestowane |
| 12 | Pamięć | **Z**: framebuffer w PSRAM (1872×1404×4 bpp ≈ 1,3 MB z 8 MB), statyczny RAM 37,1 %; testy z AddressSanitizer + UBSan (w tym wykrywanie wycieków) bez błędów po 6000 losowych odświeżeń i 18 000 dotyków. **Znaleziono i naprawiono realny błąd** w `fit()` (osierocony bajt UTF-8 przy skracaniu polskich znaków). Na urządzeniu log `mem` co 10 min (wolny heap/PSRAM) – obserwuj dryf. **H** |
| 13 | Odzyskiwanie ESP32-S3 | ROM bootloader (tryb download) działa niezależnie od firmware → zawsze można wgrać ponownie przez USB. **Uwaga:** firmware używa GPIO19/20 jako I2C (touch/RTC), czyli pinów USB-Serial-JTAG → po starcie firmware urządzenie **nie wystawia portu USB**; do wgrania ponownie trzeba wejść w tryb download (przycisk BOOT/RESET – lokalizacja wg wiki Seeed, **nie zweryfikowana**). Zalecany **backup oryginalnego flasha** przed pierwszym wgraniem (niżej). ESPHome ma safe mode po powtarzanych restartach oraz fallback AP. **H** |

### Dodatkowo wykryte i naprawione podczas audytu
1. **Brakujące glify w czcionkach firmware** (poprzednie podglądy używały pełnych czcionek, więc tego nie pokazywały): `f_xl` miał tylko cyfry — litery „min”, „h”, „Wył.” i nazwy na ekranie potwierdzenia by nie zadziałały. Dodano test pokrycia glifów w rendererze (0 braków w 36 scenach) i poprawiono zestawy glifów.
2. Ekran potwierdzenia rysował nazwę czcionką `f_xl` – zmieniono na `f_l`.
3. Błąd UTF-8 w `fit()` (jw.).
4. `reboot_timeout` API/Wi-Fi (restart panelu co 15 min przy awarii).

## 6. Wyniki weryfikacji
| Krok | Wynik |
|---|---|
| `esphome config` 2026.8.2 | PASS |
| `esphome compile` | PASS |
| **Flash** | 1 271 863 B z 8 126 464 B = **15,7 %** (poprz. 15,4 %) |
| **RAM** (statyczny) | 126 779 B z 341 760 B = **37,1 %** (poprz. 36,6 %); framebuffer dodatkowo w PSRAM |
| Subskrypcje HA | 88 (poprz. ~83 + atrybuty robota/AC) |
| `tools/run_tests.sh` (g++ + ASan + UBSan) | **PASS** – 20 169 sprawdzeń, 0 niepowodzeń: ISO/czas pralki, CO2, stan AC, macierz blokad robota (stany × funkcje × HA offline), przepływ START→potwierdzenie→polecenie→oczekiwanie, polityka odświeżeń, sezon, fuzz |
| Render 36 scen (`tools/preview/render.py`) | PASS – 0 nakładań, 0 ucięć, 0 braków glifów, 0 elementów poza ekranem |
| Wzrokowo przejrzane | home, home_summer, home_washer_end, vac_docked, vac_error, vac_pending, vac_detail, vac_detail_offline, vac_confirm, acs, climate_detail, climate_detail_off, cover_detail, ogrod_summer, gosp, bianka |
| Tylko kontrola automatyczna (nieoglądane) | vac_cleaning, vac_charging, vac_paused, vac_returning, vac_unavailable, vac_detail_cleaning, vac_detail_paused, diag, home_wifi_down, salon, sypialnia, milena, lazienka, ogrod, covers, cover_detail_closed, confirm, pending, home_washer_stale, home_offline |
| Test na urządzeniu | **NIE WYKONANO** |

## 7. Podglądy
`docs/preview/` (wersja w ramce `NAZWA.png` oraz sama treść `NAZWA_raw.png`):
- **Robot na HOME:** `vac_docked`, `vac_cleaning`, `vac_charging`, `vac_paused`, `vac_returning`, `vac_unavailable`, `vac_error`, `vac_confirm`, `vac_pending` (oczekuje na HA)
- **Ekran sterowania robotem:** `vac_detail`, `vac_detail_cleaning`, `vac_detail_paused`, `vac_detail_offline`
- **Klimatyzacja:** `acs`, `climate_detail`, `climate_detail_off`
- **Pozostałe:** `home`, `home_summer`, `home_washer_end`, `home_washer_stale`, `home_offline`, `home_wifi_down`, `salon`, `sypialnia`, `bianka`, `milena`, `lazienka`, `ogrod`, `ogrod_summer`, `gosp`, `covers`, `cover_detail`, `cover_detail_closed`, `confirm`, `pending`, `diag`

Dane na podglądach są **syntetyczne**.

## 8. Potencjalne problemy przed pierwszym testem E1003
1. **Dotyk**: orientacja/osie niepotwierdzone → użyj diagnostyki (GPIO4) jako pierwszego testu.
2. **Brak portu USB po starcie firmware** (GPIO19/20 zajęte przez I2C) – logi tylko przez sieć (`esphome logs`), ponowne wgranie przez tryb download.
3. **Czasy/miganie**: pełny GC16 co ≥ 15 s przy zmianach stanu; jeśli uciążliwe, zwiększ `FAST_MIN_MS`/`SLOW_MIN_MS` w `src/ui.h`.
4. **Robot**: stany zależą od custom integracji `dreame_vacuum`; sprawdź pierwsze polecenie na robocie w bezpiecznych warunkach (po potwierdzeniu START robot **faktycznie ruszy**).
5. **Encje `status: check`** w `entities.yaml` (m.in. `switch.zawor`, wilgotności, pogoda). `sensor.t5_small_co2_salon` użyty dla Bianki wg Twojej decyzji (nazwa w HA zawiera „salon”).
6. Czujnik CO2 Bianki aktualnie niedostępny – kafelek pokazuje „—”.
7. Przycisk lewy biały (GPIO5) = odśwież, zielony (GPIO3) = HOME, prawy biały (GPIO4) = diagnostyka; przypisanie nazw przycisków wg wiki Seeed – zweryfikuj.
8. Bateria: GPIO40 (enable) – polaryzacja niepotwierdzona; krzywa 3,27–4,15 V z Seeed.
9. Wymagane w HA: integracja ESPHome → „Allow the device to perform Home Assistant actions”.
10. Brak deep sleep (panel stale na Wi-Fi) – praca na baterii nieobsłużona.

## 9. Instrukcja pierwszego uruchomienia przez USB (nie wykonana – wymaga Twojej zgody)
1. **Sekrety** (własne, nie wpisuj do repozytorium): `cp secrets.yaml.example secrets.yaml`, uzupełnij Wi-Fi/OTA/AP, klucz API: `openssl rand -base64 32`. Obecny `secrets.yaml` ma wartości **fałszywe** – nie wgrywaj z nim firmware.
2. Testy i build: `docker run --rm --entrypoint bash -v "$PWD:/config" esphome/esphome:2026.8.2 -c 'cd /config && ./tools/run_tests.sh'` (testy logiki z ASan/UBSan; wymagają g++ z obrazu ESPHome), potem `./tools/esphome.sh config e1003-panel.yaml` i `./tools/esphome.sh compile e1003-panel.yaml`.
3. **Backup oryginalnego firmware** (zalecane): podłącz E1003 USB, wejdź w tryb download (wg wiki Seeed), np. `ESPHOME_DOCKER_ARGS="--device=/dev/ttyACM0" ./tools/esphome.sh ...` albo bezpośrednio `esptool --port /dev/ttyACM0 read_flash 0 0x2000000 backup_e1003_32MB.bin` (esptool jest w obrazie ESPHome; dokładne polecenie sprawdź przed użyciem). Zapisz plik poza katalogiem repozytorium.
4. Wgranie przez USB (pierwsza instalacja **nie** przez OTA): tryb download, potem `ESPHOME_DOCKER_ARGS="--device=/dev/ttyACM0" ./tools/esphome.sh run e1003-panel.yaml --device /dev/ttyACM0` (albo wgraj `firmware.factory.bin` pod adres 0x0). Ścieżka pliku: `.esphome/build/e1003-panel/build/firmware.factory.bin`.
5. Po restarcie: podgląd logów przez sieć: `./tools/esphome.sh logs e1003-panel.yaml`; dodaj urządzenie w HA (klucz API), włącz „Allow … actions”.
6. Test w kolejności: (a) przycisk GPIO4 → diagnostyka dotyku (4 narożniki), (b) nawigacja HOME ↔ pokoje, (c) odczyty (CO2, czas prania, basen), (d) odłącz Wi-Fi/HA i sprawdź baner i blokadę, (e) dopiero na końcu START robota (po potwierdzeniu).
7. Jeśli panel nie startuje poprawnie: tryb download + ponowne wgranie; w ostateczności przywróć backup (`write_flash 0 backup_e1003_32MB.bin`).
