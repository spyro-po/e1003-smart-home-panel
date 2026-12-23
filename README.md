# E1003 Smart Home Panel (ESPHome)

Niezależny projekt panelu dla **Seeed reTerminal E1003** (ePaper 10,3″ 1872×1404, 16 szarości, GT911, IT8951).
Nie modyfikuje Home Assistant ani żadnych istniejących dashboardów / urządzeń ESPHome.

Motyw: jasny (białe tło, czarne elementy).

![Ekran HOME](docs/preview/home.png)

| Klimatyzacja | Rolety | Jakość powietrza | Robot |
|---|---|---|---|
| ![](docs/preview/climate_detail.png) | ![](docs/preview/covers.png) | ![](docs/preview/air.png) | ![](docs/preview/confirm.png) |

> Podglądy są renderowane z prawdziwego kodu `src/ui.h` na danych DEMO. Pliki `*_raw.png` to surowy bufor bez ramki.


Podglądy ekranów (renderowane z prawdziwego `src/ui.h`, dane DEMO): `docs/preview/*.png`.

## Struktura
| Ścieżka | Rola |
|---|---|
| `e1003-panel.yaml` | główny plik ESPHome |
| `packages/hardware.yaml` | piny, display it8951, touch GT911, przyciski, bateria |
| `packages/ui_logic.yaml` | odświeżanie ekranu, wywołania usług HA |
| `entities.yaml` | **mapowanie encji HA** (jedyny plik do edycji ID) |
| `tools/gen.py` | generuje `packages/ha_entities.yaml`, `packages/fonts.yaml`, `src/*_gen.h` |
| `src/ui.h` | rysowanie ekranów, obszary dotykowe, nawigacja, potwierdzenia |
| `tools/esphome.sh` | ESPHome w jednorazowym kontenerze (`docker run --rm`) |
| `tools/preview/` | renderer podglądów (mock Display + Pillow) |
| `assets/mdi/` | Material Design Icons (licencja Pictogrammers Free) |

## Użycie
```bash
cp secrets.yaml.example secrets.yaml      # uzupełnij WŁASNE dane (api_key: openssl rand -base64 32)
python3 tools/gen.py                      # po każdej zmianie entities.yaml
./tools/esphome.sh config  e1003-panel.yaml
./tools/esphome.sh compile e1003-panel.yaml
```
Aktualny `secrets.yaml` w katalogu zawiera **fałszywe** wartości użyte tylko do walidacji/kompilacji – nie wgrywaj firmware zbudowanego z nimi.

## Pierwsze wgranie (po Twojej zgodzie)
Firmware nie był wgrywany. Pierwszą instalację zrób przez **USB** (`ESPHOME_DOCKER_ARGS="--device=/dev/ttyACM0" ./tools/esphome.sh run ...`), nie OTA; **najpierw wykonaj backup oryginalnego flasha** (patrz `CLAUDE_REPORT.md` §9). Uwaga: firmware zajmuje GPIO19/20 (I2C), więc port USB nie jest dostępny po starcie – ponowne wgranie wymaga trybu download.
odzyskanie urządzenia = ponowne wgranie przez USB (tryb download: przytrzymaj przycisk BOOT przy podłączaniu – sprawdź w wiki Seeed). Potem dodaj urządzenie w HA (Native API, klucz z `secrets.yaml`).

## Nowości (iteracja 5)
Kafelek **Wienia** (temperatura + stan grzania; ekran WIENIA: nastawa −/+ przez `climate.set_temperature`, tryby przez `climate.set_hvac_mode` tylko gdy termostat je zgłasza; potwierdzenie dopiero po zmianie stanu w HA), kafelek **Powietrze** (Airly CAQI, twarz monochromatyczna; ekran JAKOŚĆ POWIETRZA: PM1/PM2.5/PM10, temperatura, wilgotność, ciśnienie, porada Airly) zamiast „Gospodarcze", oraz energia miesięczna (kWh) na kafelku „Pobór mocy". Szczegóły: `docs/REPORT_iteration5.md`.

## Nowości (iteracja 3)
Robot MOVA na HOME (`vacuum.p50_pro_ultra`, start z potwierdzeniem), poprawiony opis stanu klimatyzacji, blokady sterowania, limit częstotliwości odświeżeń ePaper, ekran diagnostyki dotyku (przycisk GPIO4), testy `tools/run_tests.sh`. Szczegóły, audyt i **instrukcja pierwszego uruchomienia przez USB**: `CLAUDE_REPORT.md`.

## Nowości (iteracja 2)
Szczegóły i status encji: \`CLAUDE_REPORT.md\`. CO2 (Salon/Sypialnia/Bianka), czas do końca prania, temperatura basenu (sezonowo na HOME), encja „Sezon basenu” (Auto/Lato/Zima) na panelu.

## Zachowanie
- Stan UI pochodzi **wyłącznie z HA**; po dotyku wysyłana jest komenda, a w stopce widać „czekam na potwierdzenie z HA…”. Po 30 s bez zmiany stanu: „Brak potwierdzenia z HA”.
- `unavailable`/`unknown`/brak danych → kafelek z obramowaniem i „NIEDOSTĘPNE/BRAK DANYCH”; utrata API → biały pasek „BRAK POŁĄCZENIA Z HOME ASSISTANT”.
- Zawór wody (`zawor_wody`) wymaga ekranu potwierdzenia. Dla innych encji dodaj `confirm=true` w `items_for()` (`src/ui.h`).
- Odświeżenia: zmiana stanu (łączone w oknie 5 s), dotyk, zegar co 5 min na HOME (`clock_refresh`), powrót na HOME po 3 min bezczynności. Zielony przycisk = HOME, lewy biały = odśwież.

## Weryfikacja
| Test | Wynik |
|---|---|
| `esphome config` (2026.8.2) | PASS (ostrzeżenia: GPIO19/20 = USB-JTAG, GPIO3 = strapping – piny narzucone przez Seeed) |
| `esphome compile` | PASS – Flash 15 %, RAM 34,9 % |
| Renderowanie ekranów z `ui.h` (10 scen) | wykonane, przejrzane wizualnie 4 (home, home_offline, climate_detail + wcześniejsza wersja home) |
| Test na urządzeniu | **NIE WYKONANO** |

## Do sprawdzenia na fizycznym E1003
1. Orientacja dotyku: tryb osi ustawia kreator kalibracji na ekranie diagnostyki (prawy biały przycisk GPIO4: dotknij LG, potem PG; lewy biały = ręczna zmiana trybu 0–7). Zapisywane w pamięci urządzenia.
2. Czasy/ghosting odświeżenia GC16 1872×1404; ewentualnie zwiększ `clock_refresh`.
3. Bateria: ADC GPIO1 + enable GPIO40 (polaryzacja enable nie potwierdzona); krzywa 3,27–4,15 V z dokumentacji Seeed.
4. Piny I2C 19/20 współdzielone z USB-JTAG – po wgraniu logi przez USB mogą być niedostępne; używaj logów API.
5. Wywołania usług: `cover.*`, `homeassistant.toggle`, `climate.set_temperature/turn_on/turn_off`; wymagane „Allow device to perform Home Assistant actions” w integracji ESPHome w HA.
6. Encje oznaczone `status: check` w `entities.yaml` (m.in. `switch.zawor`, temperatury Bianka/Milena/salon, pogoda).
7. Tryby HVAC AC (Midea) i zakresy nastaw (`lim_for()` w `ui.h`); szybkie wielokrotne +/- wysyła nastawę liczoną od ostatniego stanu z HA.
8. Praca na baterii (deep sleep) nie jest zaimplementowana – panel trzyma Wi-Fi/API cały czas.

## Znane ograniczenia
- Brak „otwórz/zamknij wszystkie rolety” i brak bramy (encja niepotwierdzona; dashboard ma ją zakomentowaną).
- Ikona `window-shutter` z MDI wygląda schematycznie; można podmienić w `entities.yaml` + `ui.h`.
- Dane na podglądach są syntetyczne (DEMO).

## Uwaga
ID encji w `entities.yaml` są przykładowe/zanonimizowane – podmień na własne. Sekrety: tylko `secrets.yaml` (poza repo).
