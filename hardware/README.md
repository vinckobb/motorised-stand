# Hardvér – rev A (návrh, zatiaľ nevyrobený)

| Doska | Rozmer | Montážne otvory | Obsah |
|---|---|---|---|
| `main/` pri základni | 100 × 80 mm | 4× M3, rozstup 93 × 73 mm | 12 V vstup, XL6009, ESP32-WROOM-32E, USB-C, TMC2209, motor, koncáky |
| `head/` pri displeji | 80 × 50 mm | 4× M3, rozstup 73 × 43 mm | joystick (predná strana); vzadu displej, USB-A 5 V, 12 V výstup pre XJ-03 |

Projekty sú pre KiCad 7 a novší. Dosky spája plochý kábel IDC 2×8, zapojený 1:1.
V každom priečinku je schéma v PDF, STEP model a vo `vyroba/` gerbery, BOM a pozície súčiastok.
V STEP modeli chýbajú telá ESP32, USB konektorov, TMC2209, XL6009 a joysticku.

## Napájanie

12 V jack → PTC 3 A → ochrana proti prepólovaniu (AO4407A) → `+12V` (motor, XL6009, XJ-03 cez PTC 1,5 A).
XL6009 → jumper JP1 → `+5V` (displej, USB svetlo, ESP32).
USB-C napája iba 3,3 V vetvu cez diódu, takže ESP32 sa dá programovať aj bez 12 V.

## Piny ESP32

Piny z `include/board.h` sa nezmenili. Nové:

| Funkcia | GPIO |
|---|---|
| Displej: ESP TX → RX2 displeja | 17 |
| Displej: ESP RX ← TX2 displeja | 16 |
| TMC2209 UART TX (cez 1 kΩ) / RX | 22 / 21 |
| Stavová LED | 2 |
| Rozširujúci konektor J7 | 19, 23, 13, 14 |

## Kábel IDC 2×8

| Pin | Signál | Pin | Signál |
|---|---|---|---|
| 1 | 12 V | 2 | 12 V |
| 3 | GND | 4 | GND |
| 5 | 5 V | 6 | 5 V |
| 7 | GND | 8 | GND |
| 9 | 3,3 V joystick | 10 | joystick X |
| 11 | GND joystick | 12 | joystick Y |
| 13 | tlačidlo | 14 | GND |
| 15 | ESP TX → displej | 16 | displej → ESP RX |

## Skontrolovať pred objednaním

1. **XL6009:** rozstup plôšok 45,0 × 19,3 mm je odmeraný z fotky. Otvory 2,2 mm dovoľujú odchýlku asi ±0,6 mm. Premerať posuvným meradlom.
2. **Koncáky:** poradie J4/J5 je GND – SIG – 3,3 V, odhadnuté z farieb vodičov na prototype. Kontakt musí byť NC medzi SIG a GND.
3. **Motor:** poradie J3 je A2 – A1 – B1 – B2.
4. **Joystick:** rozmery sú z výkresu Alps RKJXV122400R. Pri klone overiť, že sedí.
5. **Displej:** overiť, že TX2 má úroveň 3,3 V.
6. **ERC** spustiť v KiCade (verzia 7 ho z príkazového riadka nepodporuje).

## Prvé oživenie

1. Bez JP1, bez TMC2209 a bez kábla k displeju pripojiť 12 V.
2. Trimrom na XL6009 nastaviť 5,1 V na výstupe OUT+. Nový modul môže mať z výroby vyššie napätie.
3. Odpojiť 12 V, nasadiť JP1, znovu pripojiť a zmerať 5 V a 3,3 V.
4. Až potom osadiť TMC2209 a pripojiť kábel.

TMC2209 nikdy nevyberať ani neodpájať motor pod napätím.
