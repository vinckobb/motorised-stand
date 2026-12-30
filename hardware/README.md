# Hardvér – návrh, zatiaľ nevyrobený

Hlavná doska je rev C, panel rev B.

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

1. **XL6009:** rozstup plôšok 45,0 × 19,3 mm, používateľ potvrdil, že približne sedí. Otvory 2,2 mm dovoľujú odchýlku asi ±0,6 mm.
2. **Koncáky:** poradie J4/J5 je GND – SIG – 3,3 V, potvrdené. Kontakt musí byť NC medzi SIG a GND (nepotvrdené).
3. **Motor:** poradie J3 je A2 – A1 – B1 – B2.
4. **Joystick:** objednať presne Alps RKJXV122400R (nožičky krytu 12,65 × 10,0 mm). Joystick z prototypu má asi 15 × 13,5 mm a na dosku nesadne.
5. **Displej:** overiť, že TX2 má úroveň 3,3 V.
6. **ERC** spustiť v KiCade (verzia 7 ho z príkazového riadka nepodporuje).

## Konektory na zadnej hrane

Zľava: J1 12 V vstup (5,5 × 2,1 mm), J9 12 V výstup pre XJ-03 (5,5 × 2,5 mm), J8 USB 5 V, J3 motor.
Zástrčka 2,1 mm sa do J9 nezasunie. Kábel pre XJ-03 potrebuje na strane dosky zástrčku 5,5 × 2,5 mm.
Footprint oboch jackov je rovnaký, pri osádzaní ich nezameniť.

## Pult pre displej a joystick (`pult/`)

184 × 86 × 90 mm, sklon 40°, stojí vzadu vpravo pri stĺpiku. Displej na šírku s konektorom vpravo, joystick vpravo od neho.
`panel.py` je parametrický model (CadQuery), z neho sú STL a `pult-zostava.step`.

- Tlač: `skelet.stl` čelom nadol, `dno.stl`, `prichytka-4x.stl` 4×.
- Displej držia 4 príchytky s čapmi 2,7 mm v rohových otvoroch. Medzi sklo a rám patrí penová páska 0,8 mm.
- Skrutky do plastu: 4× M3×10 (príchytky), 4× M3×10 (panel), 4× M3×10 so zápustnou hlavou (2 vpredu, 2 vzadu). Dno na platňu 2× M4 so zápustnou hlavou.
- Montáž: najprv priskrutkovať dno na platňu, potom naň nasadiť skelet.
- Kábel k hlavnej doske vychádza vľavo dole popred stĺpik. K microSD sa dá dostať až po zložení skeletu.
- Obrys displeja 122 × 73 mm je zmeraný, poloha otvorov, okna a microSD je odčítaná z fotiek.

## Prvé oživenie

1. Bez JP1, bez TMC2209 a bez kábla k panelu pripojiť 12 V.
2. Trimrom na XL6009 nastaviť 5,1 V na výstupe OUT+. Nový modul môže mať z výroby vyššie napätie.
3. Odpojiť 12 V, nasadiť JP1, znovu pripojiť a zmerať 5 V a 3,3 V.
4. Až potom osadiť TMC2209 a pripojiť kábel.

TMC2209 nikdy nevyberať ani neodpájať motor pod napätím.
