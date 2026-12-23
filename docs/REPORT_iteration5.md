# Iteracja 5 — Wienia, Powietrze (Airly), energia miesięczna

Backup: (lokalny backup) (bez `.esphome` i `secrets.yaml`).
Nie zmieniano Home Assistant/Lovelace/innych kontenerów. Firmware nie był wgrywany ani synchronizowany z Device Builderem.

## Encje (zweryfikowane tylko do odczytu w rejestrze/recorderze HA)
- `sensor.wifi_temperature_and_humidity_sensor_temperatura` (°C) – Wienia
- `climate.termostat` – nastawa, `hvac_mode`, `hvac_action`, `hvac_modes`, min/max/step (atrybuty opcjonalne)
- `sensor.zielona_39_wspolny_indeks_jakosci_powietrza` (CAQI, atrybuty `level`, `advice`)
- `sensor.zielona_39_pm1`, `_pm2_5` (istniejący `pm25_out`), `_pm10`, `_temperatura`, `_wilgotnosc`, `_cisnienie`
- `sensor.licznik_energii_miesiac` (kWh, odczyt `unit_of_measurement`, bez konwersji); `sensor.licznik_energii_power` (W) bez zmian
Brakujących identyfikatorów brak. Niezweryfikowane (brak w historii HA): `hvac_action`, `hvac_modes`, min/max/step termostatu — UI ukrywa przyciski trybów bez `hvac_modes`, domyślny krok 0,5°C, zakres 5–30°C do czasu odebrania atrybutów.

## Zachowanie
- CAQI > 75 → czarny kafelek, biała grafika, smutna twarz; ≤ 75 biały; niepoprawne/unknown/unavailable → „Brak danych". Przy rozbieżności wartość/`level` wybierana jest gorsza kategoria.
- Potwierdzenie zmiany nastawy/trybu klimatu: oczekiwanie do potwierdzenia nastawy z HA (timeout 30 s); dotyczy wszystkich encji climate.
- Energia miesięczna tylko na kafelku „Pobór mocy" (brak osobnego ekranu energii; ukrywana w sezonie basenu jak dotychczas).
- Filtr odświeżeń ePaper: dane Airly/Wienia/energii odświeżają ekran tylko na stronach, gdzie są widoczne.
- Poprawka `tile_big`: długa wartość używa mniejszej czcionki zamiast ucięcia „…".

## Podglądy
`docs/preview/home_raw.png`, `wienia_raw.png`, `air_raw.png` (+ warianty `wienia_*`, `air_*`, `home_air_*`, `home_wienia_*`, `home_energy_*`, zestawienie kafelków `home_air_tiles_montage.png`).
