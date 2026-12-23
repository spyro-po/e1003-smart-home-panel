# Raport – iteracja 2 (E1003 Smart Home Panel)

Data: 2026-11-23. Urządzenie **nie było flashowane**, projekt **nie był publikowany**, HA/dashboard/automatyzacje **nie były zmieniane** (rejestr HA czytany wyłącznie do odczytu, bez tokenów i bez zapytań do API).

## Zmienione pliki
| Plik | Zmiana |
|---|---|
| `entities.yaml` | +CO2 (3), +wilgotność (Salon, Bianka, Milena), +temp. basenu, +`pralka_remaining`; obsługa `entity_id: null` |
| `tools/gen.py` | atrybuty klimatyzacji (min/max/krok, hvac_action, fan_mode), font `f_temp`, encje bez ID |
| `src/ui.h` | kafelki pomieszczeń HOME, CO2/wilgotność, logika pralki, sezon basenu, graficzna roleta, nowy ekran klimatyzacji, wybór czcionki zamiast ucinania |
| `packages/ui_logic.yaml` | encja `select` „Sezon basenu” (Auto/Lato/Zima) |
| `packages/hardware.yaml` | font `f_temp` w strukturze `Fonts` |
| `tools/preview/*` | 20 scen, automatyczna kontrola nakładania i ucinania tekstów |
| `docs/preview/*.png` | 20 podglądów (z prawdziwego `ui.h`, dane DEMO) |

## 1. Temperatury pomieszczeń na HOME
Dolne kafelki: ikona lewy-góra, dodatkowa wartość prawy-góra (CO2 lub wilgotność), **temperatura czcionką 88 px** (górne kafelki: 64 px), nazwa pod spodem. Wysokość ekranu bez zmian. Kontrola automatyczna: 0 nakładań tekstów, 0 ucięć.

## 2. CO2 (odczyt z rejestru HA, read-only + Twoje potwierdzenia)
| Pokój | Encja | Status |
|---|---|---|
| Salon | `sensor.protect_air_quality_dwutlenek_wegla` (UniFi UP-AirQuality, ppm) | potwierdzone przez Ciebie |
| Sypialnia | `sensor.alpstuga_air_quality_monitor_dwutlenek_wegla` (IKEA, Matter, ppm) | potwierdzone w rejestrze |
| Bianka | `sensor.t5_small_co2_salon` | wskazane przez Ciebie – uwaga: w HA encja nazywa się „CO2 Salon” (urządzenie ESPHome `t5-small`), nie jest to MQTT |

Unavailable/unknown/≤0 → wyświetlane „—” (nigdy 0 ppm). Pokoje bez CO2 pokazują wilgotność (Milena, Łazienka, Ogród). Wilgotności Salon/Bianka/Milena (`status: check`) wybrane z rejestru po nazwie – sprawdź.
Wcześniej proponowane `sensor.co2_mh_z19_co2_value` / `mh_z19_co2_value` (ESPHome MH-Z19) – nieużywane.

## 3. Pralka i suszarka
- `sensor.pralka_remaining_time`: device_class **timestamp** (LG ThinQ) → stan to data/godzina zakończenia; panel liczy minuty do końca (`iso_to_epoch`, strefy `Z`/±hh:mm, ułamki sekund). Format: `55 min`, `1:05 h`.
- `sensor.pralka_current_status`: enum (23 wartości, mapowane na polskie etapy: Pranie, Płukanie, Wirowanie, Pauza, Zakończone, Błąd…).
- Nie pokazuje ujemnego ani starego czasu (data w przeszłości lub >24 h → brak czasu; sprawdzone na scenach `home_washer_end`, `home_washer_stale`). Moc dołączana, gdy się mieści.
- Suszarka: **tylko moc** (`sensor.suszarka_local_power`, W); „Pracuje” = moc > 5 W. Brak czasu do końca (nie wymyślam). Uwaga: suszarka z grzałką cyklicznie spada do ~0 W, więc w przerwach może pokazać „Nie pracuje”.
- **Rzeczywistych wartości stanu nie sprawdzałem** (w `core.restore_state` brak tych encji, a do API HA nie mam i nie użyłem tokenu) – typy/opcje pochodzą z rejestru encji.

## 4. Basen
- `sensor.temp_basen_temperature` (Zigbee2MQTT, °C; w rejestrze ostatnio 17,4) – potwierdzone.
- OGRÓD/TARAS: osobny kafelek „Basen”, cały rok.
- HOME: **latem** kafelek „Pobór mocy” zamieniany jest na „Basen” (bez dodatkowego kafelka); kafelek Ogród pokazuje „basen 17,4°C”. **Zimą** priorytet: pogoda i taras (jak dotąd).
- Sezon: **Auto = maj–wrzesień**; ręcznie przez encję „Sezon basenu” (Auto/Lato/Zima) na panelu. To nowa encja *urządzenia panelu* (restore w flash), nie zmienia konfiguracji HA.

## 5. Szczegóły
- Roleta: graficzne okno z żaluzją (zasłania górne (100−poz.)% okna).
- Klimatyzacja: przyciski +/− 560×440 → 420×300; panele: temperatura aktualna, nastawa, stan (tryb, praca, wentylator, zakres) + krok i zakres z atrybutów HA (fallback na wartości domyślne).
- Ucinanie: nazwy/statusy automatycznie schodzą na mniejszą czcionkę zamiast „…”.

## Weryfikacja
| Krok | Wynik |
|---|---|
| Podglądy PNG z prawdziwego `ui.h` | 20 scen |
| Kontrola automatyczna (nakładanie, poza ekranem, ucięcia) | 0 problemów (jedyny „…” to zamierzony tekst stopki) |
| Oględziny wzrokowe | home, home_summer, home_washer_end, home_offline(wcześniej), climate_detail, climate_detail_off, cover_detail, ogrod_summer, gosp, bianka |
| Nieoglądane wzrokowo (tylko kontrola automatyczna) | salon, sypialnia, milena, lazienka, ogrod, covers, cover_detail_closed, confirm, pending, home_washer_stale, home_offline (nowa wersja) |
| `esphome config` 2026.8.2 | PASS |
| `esphome compile` | PASS |
| **Flash** | 1 249 419 B z 8 126 464 B = **15,4 %** (było 15,0 %) |
| **RAM** | 125 099 B z 341 760 B = **36,6 %** (było 34,9 %) |
| Subskrypcje HA | 84 (było 83 w iteracji 1; atrybuty klimatyzacji dodają ~25) |

## Znane problemy / do sprawdzenia na urządzeniu
1. Dotyk, ghosting i czas odświeżenia – bez zmian względem iteracji 1, nadal nietestowane na sprzęcie.
2. Nazwy atrybutów klimatyzacji (`hvac_action`, `fan_mode`, `min_temp`, `max_temp`, `target_temp_step`) – standard HA, brakujące są pomijane; Midea/Diyless mogą ich nie udostępniać.
3. Rzeczywiste stany LG ThinQ (`remaining_time`, `current_status`) po starcie prania – zweryfikować po pierwszym praniu.
4. Czas do końca pralki odświeża się razem z ekranem (zmiana stanu / zegar co 5 min na HOME), więc może się różnić o kilka minut.
5. Czujnik CO2 Bianki aktualnie niedostępny wg Twojej informacji – panel pokazuje „—”.
6. Encje `status: check` w `entities.yaml` nadal do weryfikacji.
7. Podglądy używają danych syntetycznych.
