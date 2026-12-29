# Hardvér – rev B (návrh, zatiaľ nevyrobený)

| Doska | Rozmer | Montážne otvory | Obsah |
|---|---|---|---|
| `main/` vzadu pri stĺpiku | 100 × 80 mm | 4× M3, rozstup 93 × 73 mm | 12 V vstup, XL6009, ESP32-WROOM-32E, USB-C, TMC2209, motor, koncáky, 12 V výstup pre XJ-03, USB-A 5 V pre svetlo |
| `head/` panel vpredu, vpravo od displeja | 46 × 47 mm | 4× M3, rozstup 39 × 40 mm | joystick (predná strana), konektory displeja a kábla (zadná strana) |

Obe dosky aj displej sú na základnej platni. Na držiak mikroskopu vedú z hlavnej dosky iba káble pre XJ-03 a svetlo.
Popis „HORE“ na paneli označuje stranu smerom od používateľa.

Projekty sú pre KiCad 7 a novší. Dosky spája plochý kábel IDC 2×5, zapojený 1:1.
V každom priečinku je schéma v PDF, STEP model a vo `vyroba/` gerbery, BOM a pozície súčiastok.
V STEP modeli chýbajú telá ESP32, USB konektorov, TMC2209, XL6009 a joysticku.

## Napájanie

12 V jack → PTC 3 A → ochrana proti prepólovaniu (AO4407A) → `+12V` (motor, XL6009, J9 pre XJ-03 cez PTC 1,5 A).
XL6009 → jumper JP1 → `+5V` (displej cez PTC 1 A, USB svetlo cez PTC 1 A, ESP32).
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

## Kábel IDC 2×5

| Pin | Signál | Pin | Signál |
|---|---|---|---|
| 1 | 5 V | 2 | GND |
| 3 | 3,3 V joystick | 4 | GND joystick |
| 5 | joystick X | 6 | joystick Y |
| 7 | tlačidlo | 8 | GND |
| 9 | ESP TX → displej | 10 | displej → ESP RX |

## Skontrolovať pred objednaním

1. **XL6009:** rozstup plôšok 45,0 × 19,3 mm je odmeraný z fotky. Otvory 2,2 mm dovoľujú odchýlku asi ±0,6 mm. Premerať posuvným meradlom.
2. **Koncáky:** poradie J4/J5 je GND – SIG – 3,3 V, odhadnuté z farieb vodičov na prototype. Kontakt musí byť NC medzi SIG a GND.
3. **Motor:** poradie J3 je A2 – A1 – B1 – B2.
4. **Joystick:** rozmery sú z výkresu Alps RKJXV122400R. Pri klone overiť, že sedí.
5. **Displej:** overiť, že TX2 má úroveň 3,3 V.
6. **ERC** spustiť v KiCade (verzia 7 ho z príkazového riadka nepodporuje).

J1 (vstup, ľavá hrana) a J9 (výstup, horná hrana) sú rovnaké 12 V jacky. Adaptér patrí iba do J1, J9 obchádza ochranu proti prepólovaniu.

## Prvé oživenie

1. Bez JP1, bez TMC2209 a bez kábla k panelu pripojiť 12 V.
2. Trimrom na XL6009 nastaviť 5,1 V na výstupe OUT+. Nový modul môže mať z výroby vyššie napätie.
3. Odpojiť 12 V, nasadiť JP1, znovu pripojiť a zmerať 5 V a 3,3 V.
4. Až potom osadiť TMC2209 a pripojiť kábel.

TMC2209 nikdy nevyberať ani neodpájať motor pod napätím.
