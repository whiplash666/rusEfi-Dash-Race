# Obudowa ESP32-S3 5" – deska Aprilia RS4

Wymiary zewnętrzne: ok. 152.8 x 98 x 33 mm (bez obejmy).
Moduł: **Elecrow CrowPanel 5.0" ESP32-S3** – wymiary mocowań przeniesione z Twojego FrontPanel_.STL:
- 6 wtopek M3 (otwór Ø4.2 x 6 + Ø3.2 x 1.5 na koniec śruby, fazka na wejściu) pod uszy ekranu:
  narożniki 128 x 74 mm + 2 na środku góra/dół w rozstawie 85.4 mm. Wtopki M3 o długości 4–5.7 mm, OD ~4.5–4.6 mm;
  wtapiaj od tyłu ramki, na płaszczyźnie, o którą opierają się uszy ekranu (5.5 mm za licem szkła + 2 mm szybka),
  moduł przykręcany od tyłu 6x **M3x6** przez otwory w płytce,
- wnęka na płytkę 134.8 x 91, wnęka na szkło LCD 121.2 x 78.5 x 5.5 mm (+2 mm szybka), za nią wnęka 134.8 x 91 na płytkę z uszami (2 mm w ramce + dalej w pokrywie),
- okno 109.8 x 66.6 przesunięte 3.6 mm w górę względem środka otworów (tak jak w FrontPanel_.STL).
Zmierz wysokość najwyższego elementu z tyłu płytki i wpisz w `pcb_back_h` (teraz 8 mm).
Najpierw wydrukuj próbnie samą ramkę z `bezel_d = 4` (szybki test dopasowania okna).

## Części (STL już w orientacji do druku)
| Plik | Materiał | Uwagi |
|---|---|---|
| bezel.stl | ASA (lub PETG), czarny matowy | frontem do stołu, 4 ścianki, 30% infill |
| rear.stl | ASA / PETG | plecami do stołu |
| gasket.stl | TPU 95A | lub zamiast niej sznur silikonowy Ø1.5 / silikon |
| clamp_base.stl, clamp_cap.stl | ASA / PETG, 100% lub 6 ścianek | obejma na rurkę Ø22.2 |

ASA zalecane – PLA zmięknie w słońcu, PETG wytrzyma, ale gorzej znosi UV.

## Elementy złączne
- 4x wtopka M3 (Ø4.2 x 6) w ramce + 4x M3x10 – skręcenie obudowy
- 4x wtopka M4 (Ø5.6 x 8) w plecach – standard AMPS 30x38 mm (pasuje do RAM Mount)
- 4x M4x12 – obejma → obudowa
- 2x M5x35 + nakrętka M5 – obejma na rurce, pasek gumy 1 mm na rurkę
- dławnica PG7 (M12x1.5) na przewód zasilania
- naklejka-membrana odpowietrzająca Ø10–12 mm (ePTFE) – zapobiega parowaniu ekranu
- 4 kawałki pianki EPDM ~3 mm na słupki dociskowe

## Elektronika – ważne na motocyklu
- Instalacja 12 V ma szpilki napięcia: użyj przetwornicy samochodowej 12→5 V (3 A) z zabezpieczeniem, bezpiecznik 1–2 A, zasilanie po stacyjce.
- Ekran może być słabo czytelny w pełnym słońcu – rozważ folię antyrefleksyjną.
- Dotyk nie zadziała w rękawicach – zaplanuj obsługę przyciskiem na kierownicy.

## Parametry warte zmiany
`clamp_tilt` (pochylenie, zmień znak jeśli w złą stronę), `bar_d`, `visor_on` (daszek – domyślnie wyłączony), `gland_d` (M16 = 16.3), `lens_t` (wnęka na szybkę z poliwęglanu 1 mm).

---

# WERSJA NA OWIEWKĘ (krzywizna z tyłu)

Zamiast obejmy: **nakładka** przykręcana do pleców obudowy (te same 4 wtopki M4 AMPS).
Jej tył ma kształt owiewki: dwa promienie (poziom/pion) + pochylenie ekranu względem owiewki.

| Plik | Uwagi |
|---|---|
| owiewka_szablony.stl | **najpierw to** – 2 paski 2.4 mm, przyłóż do owiewki i sprawdź prześwit |
| owiewka_nakladka.stl | płaską stroną do stołu, 3–4 ścianki, gyroid 15% (~100 g) |
| rear_owiewka.stl | pokrywa: membrana odpowietrzająca przeniesiona na dolną ściankę (plecy są zakryte) |
| bezel / gasket | bez zmian |

## Jak zmierzyć promień owiewki
Przyłóż prostą listwę w poprzek owiewki w miejscu montażu. Zmierz cięciwę **c** (np. 150 mm)
i największy prześwit pod środkiem listwy **s** (strzałka).  **R = c² / (8·s) + s/2**
(np. c=150, s=8 → R ≈ 356 mm). W pliku wpisujesz jednak od razu strzałkę na krawędzi nakładki
(`fair_sag_x`, `fair_sag_y`) – najprościej: przyłóż listwę długości nakładki i zmierz prześwit na końcach/w środku.

## Parametry (w .scad, sekcja „WERSJA NA OWIEWKĘ”)
- `fair_sag_x = 7` – boczne krawędzie wystają 7 mm względem środka (w poziomie środek wklęsły)
- `fair_sag_y = -7` – górna/dolna krawędź cofnięta 7 mm (w pionie odwrotnie – środek wypukły) → kształt siodła
  (znak + = krawędź w stronę owiewki, − = od owiewki, 0 = płasko; promienie liczą się same)
- `fair_tilt` – kąt ekranu względem owiewki (+ = góra dalej od owiewki)
- `fair_min_t` – minimalna grubość nakładki, `fair_gap` – miejsce na gumę EPDM 1 mm
- `fair_pts` – położenie 4 wtopek M4 na śruby przez owiewkę
- `fair_gland = "back"` – kabel przez środek pleców, nakładkę (otwór 24 mm) i owiewkę

## Montaż (wersja na karbonową półkę)
1. 3 wtopki M5 (Ø6.4 x 8) w plecach pokrywy `rear_owiewka` – trójkąt 87 mm / ramiona 55 mm.
2. Kabel Ø5 przez otwór Ø5.5 w środku pleców i nakładki – uszczelnij silikonem lub przelotką gumową.
3. Półka → guma 1 mm → nakładka → obudowa: 3x M5 od spodu półki (ok. M5x16) z szerokimi podkładkami,
   wkręcane w wtopki w plecach. Nie przeciągać – karbon pęka.
4. Membrana odpowietrzająca jest na dolnej ściance pokrywy.

---

# Szybka ochronna (ekran bez dotyku)

Domyślnie `lens_mode = "wewn"`: szybka leży **za frontem ramki** na całej wnęce, moduł dociska ją od tyłu.
Nie wypadnie, nie widać kleju, front jest szczelny. Ramka pogłębiona o 2 mm (12 mm).

- Szybka: **120.6 x 77.9 mm, grubość 2 mm** (leży we wnęce LCD przed szkłem modułu), narożniki R1 – szablon 1:1: `szybka_1do1.svg` / `.dxf`
  (drukuj w skali 100%, albo daj DXF do cięcia laserem).
- Materiał: **poliwęglan (Lexan) 2 mm** – nie pęka od kamieni; PMMA (plexi) jest twardsze na rysy, ale kruche.
  Najlepiej z powłoką antyrefleksyjną/antyrysową, ewentualnie matowa folia AG od zewnątrz.
- Uszczelnienie: cienka taśma piankowa/EPDM 0.5–1 mm albo bezkwasowy silikon (neutralny!) na ramce wokół okna,
  od środka – zanim włożysz szybkę. Ocetowy silikon niszczy poliwęglan i elektronikę.
- Szybka ma nie dotykać obszaru ekranu klejem; wyczyść obie strony przed złożeniem (kurz będzie widać).
- Moduł bez dotyku jest zwykle cieńszy – zmierz go i wpisz `mod_t`, żeby słupki dociskowe dobrze trzymały.

`lens_mode = "zewn"` – wnęka na licu frontu (szybka wklejana z zewnątrz), `"brak"` – bez szybki.

---

# Kontrolki LED
4 otwory Ø3.1 na diody 3 mm, w pionie co 10 mm, z lewej strony ekranu (patrząc od kierowcy).
Za nimi kieszeń na **płytkę 10 x 50 mm** (wnęka 10.8 x 50.8 mm) tuż obok szkła LCD, przed płytką modułu
(8.5 mm głębokości do PCB – płytka LED + diody muszą się zmieścić), połączona z wnętrzem obudowy –
uszczelka biegnie wokół całości, kable idą od środka. Diody muszą być na środku szerokości płytki
i wyśrodkowane na jej długości (pierwsza i ostatnia 10 mm od końców).
Diody wsuwają się w otwory od środka; płytkę przyklej kroplą neutralnego silikonu/kleju na gorąco.
Parametry: `led_pcb_w`, `led_pcb_l`, `led_n`, `led_pitch`, `led_y0`, `led_side`.
Diody z 12 V przez rezystor (~1 kΩ dla zwykłej LED 3 mm, ~10 mA) albo sterowane z ESP32.

---

# Płytka stabilizatorów + odbiornik CAN (30 x 40 x 7 mm)
Mocowana na plecach pokrywy (obie wersje pokrywy), w dolnej części po stronie kieszeni LED:
4 podkładki 2 mm (miejsce na luty), 4 narożniki prowadzące (luz 0.5 mm), 2 ucha na opaskę zaciskową
(szczelina 4 x 1.6 mm – opaska do 3.6 mm szerokości przechodzi nad płytką). Żeberko jest w tym miejscu przerwane.
Pokrywa pogłębiona do 21 mm: nad płytką CAN zostaje ~1.4 mm do najwyższych elementów ekranu (założone 8 mm),
a jeśli tył CrowPanela w tym miejscu jest płaski – kilka mm więcej.
Parametry: `can_on`, `can_w`, `can_l`, `can_h`, `can_pos`, `can_pad`.
Odpowietrzenie przeniesione na drugą stronę dolnej ścianki (`vent_x = -30`), żeby nie kolidowało z płytką.
