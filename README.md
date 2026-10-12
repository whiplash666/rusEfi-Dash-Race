# Licznik Aprilia (racing) – Guition JC8048W550C

Wyświetlacz 800x480 rysowany wektorowo (LovyanGFX, bez LVGL), dane z ECU rusEFI Micro po CAN.

Pokazuje: obroty (pasek LED: biały, od `RPM_GREEN_FROM` zielony, od `RPM_REDLINE` czerwony, plus liczba), zapięty bieg (N na zielono), temperaturę płynu i napięcie akumulatora (VBAT, dwie małe karty po lewej), AFR (z paskiem
rich/lean wokół 14.7), poziom paliwa, przebieg całkowity oraz prędkość (potrzebna do liczenia przebiegu).
Powyżej `RPM_SHIFT` pasek i bieg migają na czerwono. Brak ramek z ECU przez 1 s = „NO ECU” i kreski.

Podgląd: `preview/*.png`.

## Co ustawić w rusEFI

- `canWriteEnabled` i `enableVerboseCanTx` włączone, CAN 500 kbit/s, ramki 11-bitowe, baza 0x200.
- Czujnik prędkości (VSS) skonfigurowany w ECU, inaczej prędkość = 0 i przebieg się nie liczy.
- Poziom paliwa i sonda lambda wpięte w ECU (0x203 bajt 7 i 0x207).

Dekodowanie: 0x200 bieg, 0x201 obroty i prędkość, 0x203 temperatura płynu i paliwo, 0x204 napięcie akumulatora, 0x207 lambda (AFR = lambda * 14.7).

## Podłączenie

Tak samo jak w uaDASH: transceiver CAN (np. TJA1050) na GPIO17 (TX) i GPIO18 (RX), zasilanie 5 V z przetwornicy
(MP1584 z 12 V motocykla). Uwaga: RX z transceivera 5 V trzeba zbić dzielnikiem do 3,3 V albo użyć transceivera 3,3 V.
Dash niczego nie wysyła. Po włączeniu CAN pracuje w trybie samego nasłuchu (nie potwierdza ramek, nie bierze udziału
w magistrali) i przełącza się do normalnej pracy po pierwszej ramce z ECU (ID 0x200–0x207), ale najpóźniej po
`CAN_LISTEN_FIRST_MS` (2 s). Od tej chwili dash potwierdza ramki (ACK). Limit jest konieczny: bez potwierdzenia ECU
powtarza w kółko jedną ramkę i sam nasłuch mógłby czekać w nieskończoność. Później dash zostaje w normalnej pracy.

## Ustawienia

Wszystko w [config.h](config.h): skala obrotów (`RPM_MAX`, `RPM_REDLINE`, `RPM_SHIFT`), progi temperatury i napięcia (`VBAT_*`, m.in. czerwone poniżej 13 V przy pracującym silniku),
rezerwa paliwa, stechiometria (`STOICH_AFR`), początkowy przebieg (`ODO_START_KM`).

Przebieg jest zapisywany w NVS (co 50 m na postoju, co 1 km w jeździe). `ODO_START_KM` wczytuje się tylko wtedy,
gdy różni się od zapamiętanej wartości, więc żeby ustawić nowy przebieg, zmień go i wgraj program ponownie.

## Logo przy starcie

Po włączeniu gra animowane logo Aprilia (`assets/aprilia_logo.gif`, 30 klatek po 100 ms, obrót wokół osi, powiększone 1,6x),
potem podświetlenie przygasa, rysuje się dash i zaczyna się test wskaźników. Cały start trwa ok. 7 s.
GIF jest wbudowany w program jako `logo_gif.h` i dekodowany na płytce klatka po klatce (`gif_decode.h`, `splash.cpp`).
Żeby podmienić logo (GIF z przezroczystością, klatki pełnego rozmiaru, bez przeplotu):

```bash
python3 -I tools/gif2h.py assets/nowe_logo.gif logo_gif.h
```

Podgląd animacji na PC: `preview/splash.gif`, ostatnia klatka `preview/splash.png`.

## Test wskaźników przy starcie i diagnostyka

Po logo dash robi test wszystkich wskaźników (`STARTUP_TEST_MS`, domyślnie 3 s): obroty, prędkość, temperatura,
AFR i paliwo przebiegają całą skalę, a bieg przechodzi N..6. W tym czasie ECU zdąży wystartować, dane z CAN są
odbierane w tle i pokazują się od razu po teście.

W [config.h](config.h) są też przełączniki diagnostyczne (domyślnie wyłączone): `DASH_DEMO 1` pokazuje ruchome,
sztuczne wartości (jazda przez biegi), `DASH_STATS 1` wypisuje na USB (115200) czas rysowania klatki.

## Kompilacja i wgranie (Linux, arduino-cli)

Biblioteki: LovyanGFX 1.2.0, rdzeń esp32 3.3.x.

```bash
arduino-cli compile -b esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi,EventsCore=0 --build-property compiler.optimization_flags=-O2 --upload -p /dev/ttyUSB0 .
```

Uwaga: arduino-cli zapisuje wynik do `build/` w katalogu szkicu.

Gotowy obraz całej pamięci flash jest w `release/licznik.merged.bin`:

```bash
esptool.py --chip esp32s3 -p /dev/ttyUSB0 write_flash 0x0 release/licznik.merged.bin
```

## Podgląd i testy na PC (bez wyświetlacza)

```bash
tools/build_preview.sh        # renderuje sceny do tools/out/*.png
```

`tools/test_host.cpp` sprawdza, że częściowe odświeżanie daje ten sam obraz co pełne, oraz liczenie przebiegu.
`tools/test_gif.cpp` i `tools/check_gif.py` porównują dekoder GIF z biblioteką PIL (wszystkie klatki muszą być identyczne).

## Pliki

- `licznik.ino` – start, pętla 30 fps, animacja startowa
- `splash.cpp`, `gif_decode.h`, `logo_gif.h` – logo startowe
- `dash_ui.cpp` – układ ekranu i widgety, `gfx_aa.h` – wygładzone wielokąty i cyfry 7-segmentowe
- `can_rx.cpp` – odbiór CAN, `odometer*.{h,cpp}` – przebieg
- `board_jc8048w550c.h` – piny wyświetlacza
