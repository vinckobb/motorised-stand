# Hardvér – návrh, zatiaľ nevyrobený

Hlavná doska je rev H: von ide iba vstup 12 V, ostatné káble sú v krabičke a idú cez výrez dosky a dno nadol do základnej platne. Napájanie mikroskopu ide jedným 3-žilovým káblom na dosku `rozvod/`. Rozvod je rev C: 60 × 27 mm so stojatým vstupom J1 (B3P-VH). Rev A a B už neplatia. Gerbery hlavnej dosky rev F a G a staršie krabičky hlavnej dosky už neplatia. Panel je rev D (bez mostíkov polarity, napájanie joysticku je zapojené napevno).
Spoločné PDF `schema-a-osadenie.pdf` a `suciastky.pdf` ukazujú ešte hlavnú dosku rev D a panel rev C. Aktuálne schémy sú v priečinkoch dosiek (`*-schema.pdf`). `nakup-tme.pdf` je aktuálny, nové diely sú na jeho poslednej strane.
Na tlač: `schema-a-osadenie.pdf` (schéma a osadzovacie výkresy na A4), `suciastky.pdf` (súčiastky a dôvod použitia), `nakup-tme.pdf` (nákupný zoznam s odkazmi na TME).

| Doska | Rozmer | Montážne otvory | Obsah |
|---|---|---|---|
| `main/` vzadu pri stĺpiku | 100 × 91,5 mm, vzadu výrez 73 × 13 mm na káble | 4× M3, rozstup 93 × 73 mm | 12 V vstup, XL6009, ESP32-WROOM-32E, USB-C, TMC2209, motor, koncáky, 3-žilový výstup 5 V / GND / 12 V pre mikroskop |
| `rozvod/` rev C, zvnútra na kryte káblov mikroskopu | 60 × 27 mm | 4× M3, rozstup 53 × 20 mm | rozdelí kábel na 12 V jack pre XJ-03 a USB-A 5 V pre svetlo |
| `head/` panel v pulte vzadu vpravo pri stĺpiku, vpravo od displeja | 46 × 47 mm | 4× M3, rozstup 39 × 40 mm | joystick (predná strana), konektory displeja a kábla (zadná strana) |

Hlavná doska, panel aj displej sú na základnej platni. Na mikroskop vedie z hlavnej dosky jeden 3-žilový kábel.
Popis „HORE“ na paneli označuje stranu smerom od používateľa.

Projekty sú pre KiCad 7 a novší. Dosky spája plochý kábel IDC 2×5, zapojený 1:1.
V každom priečinku je schéma v PDF, STEP model a vo `vyroba/` gerbery, BOM a pozície súčiastok.
V STEP modeli chýbajú telá ESP32, USB konektorov, TMC2209, XL6009 a joysticku.

## Napájanie

12 V jack → PTC 3 A → ochrana proti prepólovaniu (AO4407A) → `+12V` (motor, XL6009, J8 pre XJ-03 cez PTC 1,5 A).
XL6009 → jumper JP1 → `+5V` (displej cez PTC 1 A, J8 pre USB svetlo cez PTC 1 A, ESP32).
Kábel na mikroskop, J8 → J1 na rozvode, JST VH 3-pin na oboch koncoch, zapojený 1:1:

| Pin | Signál | Žila |
|---|---|---|
| 1 | 5 V (svetlo, najviac 220 mA) | 0,5 mm² |
| 2 | GND | 0,5 mm² |
| 3 | 12 V (XJ-03) | 0,5 mm² |

Poistky sú na hlavnej doske. Kábel pri pohybe upevniť na oboch koncoch, aby ťah nešiel do konektora.
Pred prvým pripojením mikroskopu zmerať napätia na rozvode: prehodené krajné žily by pustili 12 V do svetla.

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
2. **Koncáky:** poradie J4/J5 je GND – SIG – 3,3 V, potvrdené. Doska `koncak/` dáva pri voľnej medzere LOW.
3. **Motor:** poradie J3 je A2 – A1 – B1 – B2, pin 1 je pri pohľade zhora vpravo.
4. **Joystick:** Ginfull Hall pre Xbox 360. Od panela rev E je footprint podľa výkresu výrobcu (úchyty 13,3 × 15,5 mm, vývody 8,25 + 4,5 a 9,75 mm od stredu). Pred objednaním vytlačiť `head/sablona-1-1.pdf` v mierke 100 % a joystick priložiť.
5. **Displej:** overiť, že TX2 má úroveň 3,3 V.
6. **ERC:** spustené v KiCade 10 na všetkých schémach, panel, koncák a rozvod bez chýb. Hlavná doska hlási jednu chybu `pin_to_pin` (U2 VO a U5 V3), je to zámer: CH340G je napájaný z 3,3 V a pin V3 má byť vtedy spojený s VCC.
7. **Konektory:** priložiť skutočné B3P-VH, B3B/B4B-XH-A a ZL231-10PG na `krabicky/pcb-replika/pcb_diery.stl`. J3, J4 a J5 majú diery 1,2 mm, podľa rozmerov v KiCade do nich sadne aj Molex KK 254 (MX-6410-03A/04A).

## Polarita joysticku

Polaritu zmeral používateľ na joysticku, od rev D je zapojená napevno. Pohľad spredu, „HORE“ hore:

| Snímač | GND | 3,3 V |
|---|---|---|
| Oranžový (vpravo) | pin 1, bližší k tlačidlu | pin 3, vzdialenejší od tlačidla |
| Čierny (hore) | pin 6, vzdialenejší od oranžového snímača | pin 4, bližší k oranžovému snímaču |

Iný kus joysticku môže mať polaritu opačnú, pred osadením ju overiť.
Ak sa os hýbe opačne, zmení sa smer vo firmvéri.

## Konektory hlavnej dosky

Zľava pri pohľade zhora: J1 12 V vstup (5,5 × 2,1 mm, jediný vychádza zadnou stenou), pri výreze kolmo nahor J8 mikroskop (JST VH), J5 koncák dolný (JST XH 3), J4 koncák horný (JST XH 3), J3 motor (JST XH 4), J6 panel (IDC 2×5).
J4 a J5 sú rovnaké, káble označiť. Ostatné sa zameniť nedajú.

## Koncáky (`koncak/`)

Doska 20 × 30,6 mm s TCST1103, rovnaká pre horný (J4) aj dolný (J5) koncák, treba 2 kusy. Výroba: `koncak/vyroba/` (rev E; od rev D sa líši iba konektorom S3B-XH-A-1, ktorý má TME skladom, vývody sú o 1,6 mm bližšie k okraju; rev A mala prehodený kolektor a emitor, B a C iné otvory, nepoužívať).

- Voľná medzera = LOW, zakrytá = HIGH = koncák aktívny. Odpojený kábel alebo vadná LED sa hlásia ako aktívny koncák.
- R1 = 100 Ω, LED asi 20 mA. Pull-up 10 kΩ a filter sú na hlavnej doske (R12–R15, C15, C16), **R2 preto neosádzať**. R2 = 10 kΩ patrí len k prototypu bez hlavnej dosky.
- 2,2 kΩ radšej nie: spolu s 10 kΩ na hlavnej doske by tranzistor spínal asi 1,8 mA, zaručené sú 2 mA (pri 20 mA cez LED a 5 V).
- Kábel 1:1: 1 GND, 2 SIG, 3 3,3 V. JST XH 3-pin na oboch koncoch.
- Káble **oboch** koncákov idú stredom profilu spolu s káblom na mikroskop. Každý najviac Ø3,5 mm (napr. 3× 0,14 mm²), konektor nalisovať až po prevlečení.
  - Horný vyjde vrchom profilu doľava k držiaku.
  - Dolný vyjde otvorom **Ø5 mm**, ktorý treba vyvŕtať do stredu ľavej drážky 90 mm nad platňou (28 mm pod spodkom držiaka), až do strednej dutiny, asi 14 mm od boku profilu. Vŕtať pred prevlečením káblov, otvor odihliť a vyfúkať triesky. Pri posunutí dolného držiaka posunúť aj otvor.
- **Pred objednaním** priložiť TCST1103 na `koncak/sablona-1-1.pdf` (tlač 100 %): sedieť musia vývody aj značky. Podľa fotky senzora je `+` na strane E hore a na strane D dole (krížom). Rozstup 7,6 × 2,54 mm je z cudzích footprintov, nie z údajového listu.
- Držiak do drážky: `krabicky/koncak_drziak` (2 kusy na platni), PETG, tlačí sa **nastojato koncom so senzorom dole, s lemom (brim)**, bez podpier. Telo je široké 14 mm, po 3 mm na každej strane ostáva voľných pre plášť hornej časti stĺpika.
- Jazýček v tvare T sa zasúva do drážky od konca profilu, skrutka M4 alebo M5 s maticou v drážke ho zaistí. Medzera na maticu je 14 mm. Ak sa už od konca zasunúť nedá, `krabicky/koncak_drziak_spredu` má jazýček bez háčikov a zakladá sa spredu, drží ho iba skrutka.
- **Drážka je odhad z fotky** (V-drážka 2020: ústie 9,2, zúženie 6,2, vnútri 11, okraj 1,8 mm). Parametre `mouth`, `neck`, `cavity`, `lip`, `play`.
- Dosku držia dva kolíky pod senzorom a konektorom a tá istá skrutka (podložka pod hlavu najviac Ø10 mm). Od profilu po hlavu je 9,5 mm, strana dosky so senzorom je 8,5 mm od profilu (`face`).
- Poloha podľa modelu stojana: ľavá drážka profilu, clonka krytu (hrúbka 2 mm) prechádza stredom štrbiny senzora. Koniec držiaka pri konektore je v modeli 118 mm (dolný, senzor hore) a 595 mm (horný, senzor dole) nad platňou, vozík má medzi nimi asi 291 mm. Po zopnutí ostáva do nárazu na hlavu skrutky asi 3,7 mm. Výšky sú návrh, dolný koncák nastaviť podľa zaostrenia.
- Senzor má smerovať k vozíku, kábel od neho. Podľa odhadu z fotky (clonka vysoká 7 mm) zostane po zopnutí asi 3,4 mm, kým držiak mikroskopu narazí do dosky.
- Skúšobná tlač: `krabicky/koncak-test/koncak_test.3mf` = držiak, doska so súčiastkami, skúšobné jazýčky (1/2/3 zárezy = vôľa 0,2/0,3/0,45 mm na stranu) a holá doska s dierami 1,3 mm na skutočný TCST1103 a konektor.

## Krabičky (`krabicky/`)

Upraviteľný model je v 3D Builds, tu sú súbory na tlač (PETG).

Zatavovacie vložky pre nové diely (závit v plaste sa už nepoužíva):

| Vložka | Priemer × výška | Priemer pri vstupe | Diera v modeli |
|---|---|---|---|
| M2 | 3,3 × 3 mm | 2,8 mm | Ø 3,0 mm, hĺbka aspoň 4 mm |
| M3 | 4,2 × 3 mm | 3,8 mm | Ø 4,0 mm, hĺbka aspoň 4 mm |

Vložky M3 majú krabička hlavnej dosky (4 ks), pult (8 ks) a kryt káblov (4 ks), spolu 16. Zataviť zarovno s čelom stĺpika, pred vlepením magnetov. Skutočnú dieru najprv overiť na malej skúšobnej tlači (`insert_d` v modeli).

### Krabička hlavnej dosky: 123 × 99 × 39 mm

`case_tray` (spodok), `case_lid` (kryt). Oba sú otočené na tlač a nepotrebujú podpery.

1. Do spodku aj krytu vlepiť po 4 magnety 5 × 3 mm. Pred lepením overiť polaritu, páry sa musia priťahovať.
2. Podľa `sablona-platna-1-1.pdf` (tlač 100 %) spraviť do platne otvor na káble 71 × 12,5 mm a 4 otvory M4.
3. Spodok priskrutkovať na platňu 4× M4 so zápustnou hlavou (rozstup 60 × 42 mm). Káble prevliecť zospodu.
4. Dosku položiť dnu na doraz dopredu a zasunúť asi 2,3 mm dozadu, jack vojde do otvoru v zadnej stene.
5. Dosku priskrutkovať do vložiek 4× M3×8 (dlhšie nie), zapojiť káble zhora a nasadiť kryt. Vpredu je zárez pre prst.

- Zadná stena má iba otvor pre 12 V jack, jeho čelo je v rovine steny.
- Šachta na káble je medzi doskou a zadnou stenou, otvor v dne má 71 × 12,5 mm. Káble sa pripájajú a odpájajú zhora po zložení krytu, doska môže ostať priskrutkovaná.
- Otvor v platni je 3 mm od zadnej hrany. Ak sa mostík odlomí, výrez môže ísť až po hranu, krabička ho zhora zakryje.
- USB-C je dostupné len po zložení krytu. Medzi konektorom a stenou je asi 11,8 mm: pri zapájaní treba asi 6,7 mm na koncovku, takže hlava uhlovej zástrčky môže byť hrubá najviac asi 5 mm. S väčšou treba dosku vybrať. Miesto mení parameter `usb_room` v `case_tray`.
- Vôľa okolo jacku je 0,3 mm na stranu (`fit`).

### Rozvod v kryte káblov mikroskopu

Doska `rozvod/` nemá vlastnú krabičku. Visí súčiastkami nadol pod strechou krytu káblov (`Cable Cover` zo zostavy Stand V2). Upravený kryt `kryt_kablov` (STEP, STL, 3MF) v tomto repozitári nie je, lebo vychádza z vlastného modelu stojana.

- Kryt je oproti pôvodnému zrkadlovo otočený, káblový kanál aj clonky pre koncáky sú pri pohľade spredu **vľavo**. Lem pri ramene držiaka je o 0,5 mm tenší, lebo rameno je na tejto strane širšie.
- Skrutky krytu vychádzajú na strane s excentrickými maticami. Diery sú preto 6,6 mm, pod hlavy M5 dať podložky.
- Pridané sú 4 stĺpiky Ø8,4 mm s dierou Ø4,0 × 5,2 mm na zatavovaciu vložku M3, bočná stena na predtým otvorenej strane a predná lišta, ktorá zakrýva škáru nad mikroskopom. Ostatné tvary a diery na skrutky sú pôvodné.
- Vložky zataviť zarovno s čelom stĺpika. Skrutky 4× **M3×6**, dlhšie nie: diera končí 1,8 mm pod povrchom strechy.
- USB-A a 12 V jack smerujú dozadu k stĺpiku, vstup J1 nadol. Za konektormi je 50 mm voľného miesta po vozík, zástrčka aj s ohybom kábla sa musí zmestiť.
- **Kábel z hlavnej dosky (5 V / GND / 12 V):** pod platňou k stĺpiku, stredom profilu hore, cez vrch von, slučkou za krytom a oknom 14 × 11 mm v zadnej stene krytu k J1.
  - V platni treba pod stredom profilu drážku 8 × 14 mm, dlhšou stranou spredu dozadu (medzi dvoma existujúcimi dierami s rozstupom 20 mm). Prejdú ňou aj káble oboch koncákov (do Ø3,5 mm).
  - Kábel najviac Ø6 mm, mäkký, najlepšie silikónové lanká 3× 0,5 mm². Konektory nalisovať až po prevlečení. Dĺžka aspoň 1,8 m, po osadení skrátiť.
  - Kryt nemá úchyt na kábel. Kábel upevniť na vrchu profilu a od neho po okno v kryte nechať asi 47 cm, slučka potom visí najnižšie asi 18 cm nad platňou a konektor J1 nesie iba jej malú váhu.
  - Hranu profilu na vrchu aj dole odihliť alebo zakryť, aby neprerezala izoláciu.
- Kryt sa nasúva zboku. So zapojenými zástrčkami ho treba držať asi 5 mm vyššie a spustiť až na konci.
- Tlač: PETG, strechou na podložke, s podperami.

### Replika dosky (`krabicky/pcb-replika/`)

- `pcb_replika_4farby.3mf`: doska so súčiastkami, 4 farby. `pcb_replika.stl`: to isté v jednej farbe.
- `pcb_diery.stl`: holá doska so všetkými dierami na skúšobné osadenie skutočných súčiastok.
- Tlač repliky: PLA, vrstva 0,12 mm, tryska 0,4 mm, **bez podpier**. Jack je za hranou dosky zospodu skosený pod 45°. Zástrčky do konektorov repliky nejdú, piny sú hrubšie.
- Pôdorys je z KiCadu. Odhad sú tvar JST VH, výšky XL6009 (14 mm) a TMC2209 (20 mm). Piny sú zosilnené na 1 mm, vývody pod doskou chýbajú.
- Zdroj: `zdroj/pcb_data.py` (pcbnew) a `zdroj/pcb_replika.py` (CadQuery, KiCad 3D modely).

### Pult pre displej a joystick: 192 × 76 × 71 mm

`console_cover` (predný panel) a `console_base` (spodok), sklon 40°, vzadu rovná horná stena kolmá na zadnú. PETG, vrstva 0,2 mm, bez podpier. Panel sa tlačí čelom nadol.

1. Do spodku aj panela vlepiť po 4 magnety 5 × 3 mm, pred lepením overiť polaritu.
2. Podľa `sablona-platna-pult-1-1.pdf` (tlač 100 %) spraviť do platne otvor na kábel 20 × 10 mm a 2 otvory M4. Spodok priskrutkovať 2× M4 so zápustnou hlavou (rozstup 132 mm).
3. Nástavec nasadiť na joystick ešte pred montážou do panela, cez otvor v paneli neprejde.
4. Displej aj dosku joysticku priskrutkovať zozadu do vložiek v paneli, spolu 8× M3×8 (pri displeji dlhšie nie). Stĺpiky displeja majú pri vložke stenu iba 1,5 mm, zatavovať pomaly a kolmo.
5. Plochý kábel pretiahnuť spod platne otvorom v dne, zapojiť. Kábel má mať aspoň 60 cm, aby sa dal panel odložiť. Panel nasadiť kolmo na šikmé čelo, horný okraj zapadne pod hornú stenu. Vpredu je zárez pre prst.

- Joystick: nástavec Xbox 360 má výšku 16 mm, najväčší priemer 25,5 mm, celková výška s nožičkami je 33 mm. Otvor v paneli má Ø24,7 mm a dovnútra sa rozširuje, guľová čiaška ho zvnútra zakryje. Pri plnom náklone 30° (z výkresu joysticku) ostáva okolo nej aspoň 0,6 mm, tvar čiašky je odhad z fotky. Nad panel vyčnieva asi 12,6 mm.
- Pero: `krabicky/pero` (120 × 8 mm) leží v žliabku v hornej stene spodku, vyčnieva 3,5 mm a vzadu je výrez na prst. Tlačí sa naležato bez podpier, s lemom (brim). Hrot Ø2,6 mm pred použitím prebrúsiť jemným papierom, aby neškrabal. Displej má rezistívny dotyk, vodivý hrot netreba.
- Panel a spodok patria k sebe, staršie výtlačky (hĺbka 73 mm) s novými nekombinovať.
- Pult aj krabička hlavnej dosky sú zadnou stenou zarovnané so zadnou hranou platne.
- Displej: doska 122 × 73 mm a sklo 106,5 × 68,5 mm sú zmerané, okno je 96,6 × 55,4 mm. Rozstup dier 115 × 66 mm je potvrdený.
- Odhad: súčiastky za displejom do 7 mm, zástrčka displeja do 9 mm za hranu dosky (`plug_gap`), kábel IDC so zástrčkou 15 mm.

## Prvé oživenie

1. Bez JP1, bez TMC2209 a bez kábla k panelu pripojiť 12 V.
2. Trimrom na XL6009 nastaviť 5,1 V na výstupe OUT+. Nový modul môže mať z výroby vyššie napätie.
3. Odpojiť 12 V, nasadiť JP1, znovu pripojiť a zmerať 5 V a 3,3 V.
4. Až potom osadiť TMC2209 a pripojiť kábel.

TMC2209 nikdy nevyberať ani neodpájať motor pod napätím.

## Schéma starej dosky (prototyp)

`motorised-stand.kicad_pro` / `.kicad_sch` / `.pdf` je staršie zapojenie prototypu s ESP32 DevKit (ešte s OLED a TMC2209 UART na GPIO 16/17). Platné zapojenie je v [docs/wiring.md](../docs/wiring.md).
Firmvér v tomto repozitári je zatiaľ pre prototyp. Prototyp má TX displeja na GPIO 17 a RX na GPIO 16, nová doska opačne. Pre novú dosku treba tieto dva piny prehodiť, zapnúť UART pre TMC2209 s adresou 0 a doplniť stavovú LED.
