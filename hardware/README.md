# Hardvér – návrh, zatiaľ nevyrobený

Hlavná doska je rev F (J1, J9 a J8 sú oproti rev D o 2,5 mm bližšie k zadnej hrane a trčia cez ňu; schéma sa nezmenila, výkres osadenia v PDF je ešte rev D), panel rev C.
Na tlač: `schema-a-osadenie.pdf` (schéma a osadzovacie výkresy na A4), `suciastky.pdf` (súčiastky a dôvod použitia), `nakup-tme.pdf` (nákupný zoznam s odkazmi na TME).

| Doska | Rozmer | Montážne otvory | Obsah |
|---|---|---|---|
| `main/` vzadu pri stĺpiku | 100 × 80 mm | 4× M3, rozstup 93 × 73 mm | 12 V vstup, XL6009, ESP32-WROOM-32E, USB-C, TMC2209, motor, koncáky, 12 V výstup pre XJ-03, USB-A 5 V pre svetlo |
| `head/` panel v pulte vzadu vpravo pri stĺpiku, vpravo od displeja | 46 × 47 mm | 4× M3, rozstup 39 × 40 mm | joystick (predná strana), konektory displeja a kábla (zadná strana) |

Obe dosky aj displej sú na základnej platni. Na držiak mikroskopu vedú z hlavnej dosky iba káble pre XJ-03 a svetlo.
Popis „HORE“ na paneli označuje stranu smerom od používateľa.

Projekty sú pre KiCad 7 a novší. Dosky spája plochý kábel IDC 2×5, zapojený 1:1.
V každom priečinku je schéma v PDF, STEP model a vo `vyroba/` gerbery, BOM a pozície súčiastok.
V STEP modeli chýbajú telá ESP32, USB konektorov, TMC2209, XL6009 a joysticku.

## Napájanie

12 V jack → PTC 3 A → ochrana proti prepólovaniu (AO4407A) → `+12V` (motor, XL6009, J9 pre XJ-03 cez PTC 1,5 A).
XL6009 → jumper JP1 → `+5V` (displej cez PTC 1 A, USB svetlo cez PTC 1 A, ESP32).
USB-C napája iba 3,3 V vetvu cez diódu, takže ESP32 sa dá programovať aj bez 12 V.

USB prevodník je CH340G s kryštálom 12 MHz (Y1) a 2× 22 pF (C20, C21). Dá sa osadiť aj CH340C, vtedy Y1, C20 a C21 neosadzovať.

## Piny ESP32

Piny z `include/board.h` sa nezmenili. Nové:

| Funkcia | GPIO |
|---|---|
| Displej: ESP TX → RX2 displeja | 17 |
| Displej: ESP RX ← TX2 displeja | 16 |
| TMC2209 UART TX (cez 1 kΩ) / RX | 22 / 21 |
| Stavová LED | 2 |
| Rozširujúci konektor J7 | 19, 23, 13, 14 |

## Kábel IDC 2×5

| Pin | Signál | Pin | Signál |
|---|---|---|---|
| 1 | 5 V | 2 | GND |
| 3 | 3,3 V joystick | 4 | GND joystick |
| 5 | joystick X | 6 | joystick Y |
| 7 | tlačidlo | 8 | GND |
| 9 | ESP TX → displej | 10 | displej → ESP RX |

## Skontrolovať pred objednaním

1. **XL6009:** musí to byť verzia step up/down (buck-boost, zvyčajne dve cievky). Bežná step-up verzia z 12 V nespraví 5 V. Rozstup plôšok 45,0 × 19,3 mm, používateľ potvrdil, že približne sedí. Otvory 2,2 mm dovoľujú odchýlku asi ±0,6 mm.
2. **Koncáky:** poradie J4/J5 je GND – SIG – 3,3 V, potvrdené. Kontakt musí byť NC medzi SIG a GND (nepotvrdené).
3. **Motor:** poradie J3 je A2 – A1 – B1 – B2.
4. **Joystick:** Ginfull Hall pre Xbox 360. Footprint je z merania a fotiek, otvory majú vôľu asi ±0,35 mm. Vytlačiť `head/sablona-1-1.pdf` v mierke 100 % a joystick priložiť.
5. **Displej:** overiť, že TX2 má úroveň 3,3 V.
6. **ERC** spustiť v KiCade (verzia 7 ho z príkazového riadka nepodporuje).

## Polarita joysticku (JP1–JP4 na zadnej strane panela)

Oranžový a čierny snímač môžu mať napájanie zapojené opačne. Pred osadením treba polaritu zistiť na prototype, bez napájania, multimetrom na prepískanie.

| Snímač | Krajný pin | Mostíky | 3,3 V na tomto pine | GND na tomto pine |
|---|---|---|---|---|
| Oranžový | bližší k tlačidlu | JP1 + JP2 | oba na A | oba na B |
| Čierny | bližší k oranžovému snímaču | JP3 + JP4 | oba na A | oba na B |

Mostíky sú z výroby otvorené. Nikdy nespájať všetky tri plôšky jedného mostíka, skratuje to 3,3 V a GND.
Ak sa os hýbe opačne, zmení sa smer vo firmvéri, nie mostíky.

## Konektory na zadnej hrane

Zľava: J1 12 V vstup (5,5 × 2,1 mm), J9 12 V výstup pre XJ-03 (5,5 × 2,5 mm), J8 USB 5 V, J3 motor.
Zástrčka 2,1 mm sa do J9 nezasunie. Kábel pre XJ-03 potrebuje na strane dosky zástrčku 5,5 × 2,5 mm.
Footprint oboch jackov je rovnaký, pri osádzaní ich nezameniť.

## Krabičky (`krabicky/`)

Upraviteľný model je v 3D Builds, tu sú súbory na tlač (PETG).

### Krabička hlavnej dosky: 123 × 90 × 39 mm

`case_tray` (spodok), `case_lid` (kryt). Oba sú otočené na tlač a nepotrebujú podpery.

1. Do spodku aj krytu vlepiť po 4 magnety 5 × 3 mm. Pred lepením overiť polaritu, páry sa musia priťahovať.
2. Spodok priskrutkovať na platňu 4× M4 so zápustnou hlavou (rozstup 60 × 42 mm).
3. Dosku položiť dnu rovno zhora, nezasúva sa.
4. Dosku priskrutkovať 4× M3×8 a nasadiť kryt. Vpredu je zárez pre prst.

- Zadná stena je rovná a doska je od nej o 6 mm ďalej. Jacky a USB-A končia asi 4,7 mm pod vonkajším povrchom, preto majú otvory tvar zástrčiek: jacky do priemeru 11,2 mm, USB-A do 16 × 8 mm. Susedné otvory sú prepojené, lebo stena medzi nimi by bola tenšia než 0,8 mm.
- USB-C je dostupné len po zložení krytu. Medzi konektorom a stenou je asi 11,8 mm: pri zapájaní treba asi 6,7 mm na koncovku, takže hlava uhlovej zástrčky môže byť hrubá najviac asi 5 mm. S väčšou treba dosku vybrať. Miesto mení parameter `usb_room` v `case_tray`.
- J3, J4, J5 a J6 sa zapájajú zhora. V kryte má každý kábel vlastný výrez.
- Odstup od zadnej steny mení parameter `rear_gap` v `case_tray`.

### Replika dosky (`krabicky/pcb-replika/`)

- `pcb_replika_4farby.3mf`: doska so súčiastkami, 4 farby. `pcb_replika.stl`: to isté v jednej farbe.
- `pcb_diery.stl`: holá doska so všetkými dierami na skúšobné osadenie skutočných súčiastok.
- Tlač repliky: PLA, vrstva 0,12 mm, tryska 0,4 mm, podpery **iba od podložky** (konektory trčia za dosku).
- Pôdorys je z KiCadu. Odhad sú výšky USB-A (7 mm), XL6009 (14 mm) a TMC2209 (20 mm). Piny sú zosilnené na 1 mm, vývody pod doskou chýbajú.
- Zdroj: `zdroj/pcb_data.py` (pcbnew) a `zdroj/pcb_replika.py` (CadQuery, KiCad 3D modely).

### Pult pre displej a joystick: 184 × 86 × 90 mm

Sklon 40°, vzadu vpravo pri stĺpiku. `console_cover`, `console_base`, 4× `clip`. Kryt sa tlačí šikmým čelom nadol, skrutky M3×10.
Zatiaľ netlačiť, poloha otvorov a okna displeja je z fotiek.

## Prvé oživenie

1. Bez JP1, bez TMC2209 a bez kábla k panelu pripojiť 12 V.
2. Trimrom na XL6009 nastaviť 5,1 V na výstupe OUT+. Nový modul môže mať z výroby vyššie napätie.
3. Odpojiť 12 V, nasadiť JP1, znovu pripojiť a zmerať 5 V a 3,3 V.
4. Až potom osadiť TMC2209 a pripojiť kábel.

TMC2209 nikdy nevyberať ani neodpájať motor pod napätím.
