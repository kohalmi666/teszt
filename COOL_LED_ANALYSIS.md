# Cool LED candidate analysis

## Evidence from the 35.6 °C capture pair

Both CSV files contain 49,152 samples. The 80-bin phase profiles aligned
without a phase shift and yielded 99.73% bit-pattern similarity and 99.05%
exact dominant-state agreement. The only differing dominant phase bin had
0x22 in the Cool ON capture and 0x00 in the Cool BLINK capture.

With CH1 as bit 0, 0x22 means CH2 and CH6 high. This is a strong waveform
correlation, not proof of the physical LED wiring.

The 0x22 runs are short pulses (typically around 100 us) repeated at roughly
4 ms scan intervals. In the BLINK capture, pulse trains are interrupted by
approximately 253–257 ms gaps. The pulse itself does not last 250 ms.

## Experimental detector

The new file stc1000_status_led_decoder.py extracts contiguous exact-mask
runs and classifies their start-to-start intervals as ON, BLINK, OFF, or
UNKNOWN. The default candidate mask is 0x22.

Run from the repository root:

    python stc1000_status_led_decoder.py stc1000_capture_35_6.csv
    python stc1000_status_led_decoder.py stc1000_capture_35_6_v2.csv

Classification is provisional. The recorder samples seven logic levels but
does not store GPIO output direction or Hi-Z state. Collect repeated Cool ON,
BLINK, and OFF captures under otherwise comparable conditions before relying
on this as a definitive LED decoder.

## Seven-wire LED display: revised hardware understanding

The user clarified that the display is LED-based, not LCD-based. Exactly
seven wires connect the display to seven original-controller GPIO pins;
none of the display connections is tied directly to fixed GND or VCC.
This makes a multiplexed seven-wire LED network, potentially charlieplexed,
a plausible working hypothesis. Seven charlieplexed lines can theoretically
address up to 7 * 6 = 42 individual LEDs.

This is not yet a confirmed topology. The original controller may switch
GPIO direction (output-high, output-low, input/high-impedance) during the
scan. Existing CH1-CH7 captures contain logic levels only and do not record
pin direction or output-enable state, so they cannot alone reconstruct the
drive pattern or identify physical LED segments.

## Proposed C3 segment-discovery experiment

A browser-based stepper on the ESP32-C3 is a good way to label visible LEDs
once the electrical topology and safe drive states are known. The operator
advances one pattern at a time and records which visible segment/icon lights.
The human-readable checklist should include each digit's a-g segments and
decimal point, plus all separate status icons.

Do not directly connect C3 GPIOs to the display wires and blindly sweep
HIGH/LOW combinations. First determine the original GPIO scan states from
the existing capture plus electrical measurements or a circuit inspection.
Use series current-limiting resistors / a protected driver interface and
ensure the unpowered original controller cannot clamp or back-power the
display lines through its GPIO protection diodes. Start with all C3 pins
high-impedance. Test only known safe source/sink pairs with current limiting.
A charlieplexed LED should be driven with a selected source pin HIGH, selected
sink pin LOW, and all other lines high-impedance; reverse polarity only when
the wiring and LED orientation are understood. Avoid leaving any LED under
continuous DC drive beyond its rated current.

The next hardware evidence needed is a clear photo of the seven-wire
connector and PCB trace routing, plus the exact C3 board/pin mapping. If
available, capture the original controller's GPIO direction/output-enable
states as well as pin levels. Until then, the seven-wire charlieplex model
remains a hypothesis, not a confirmed schematic.


## Browser UI requirement for interactive LED identification

The operator should not have to type segment names. The ESP32-C3 web page
should show a clickable, front-panel-style drawing of the three-digit
seven-segment display. Each digit has individually clickable a-g segments
and a decimal point; separate clickable indicators should include °C, °F,
COOL, HEAT, SET, and any additional symbols present on the actual panel.

For each electrically validated test pattern, the page presents a
"Next test" action. The operator observes the physical display and clicks
the corresponding illuminated segment or indicator in the drawing. The
selection is stored against that test pattern. Include explicit
"Nothing lit" and "More than one LED lit" choices, plus undo/back and
export of the accumulated mapping (CSV or JSON). Already mapped elements
should be visually marked so progress is clear.

The drawing is an interaction/annotation surface, not a claim that the
physical panel definitely has exactly three digits or only these icons;
confirm the actual front-panel layout from a photo before finalizing it.
The UI must allow adding/removing custom indicators if the real panel
differs.

Electrical caution remains: the user suspects current limiting is built
into the display, but this has not been measured or verified. Do not rely
on that assumption. Before enabling C3 drive, check the panel's per-LED
current-limiting path and verify the original controller is electrically
isolated so its unpowered GPIOs cannot clamp or be back-powered. Begin with
all C3 pins high-impedance and use short, current-limited test pulses.


## Kattintható kijelzőtérkép – pontosított specifikáció

A felhasználó megerősítette, hogy nem szükséges fénykép vagy 100%-os előlap-egyezés. A webes kalibráló UI egy egyszerű, STC-1000-szerű sematikus kijelzőt mutasson:

- három nagy, hét szegmenses számjegy;
- mindhárom számjegyen külön kattintható `a`–`g` szegmens és tizedespont;
- külön kattintható `°C`, `°F`, `COOL`, `HEAT`, `SET` jelzések;
- egy mérési lépésben több elem is kijelölhető;
- legyen külön „semmi nem világít” és „több LED világít” lehetőség;
- következő/előző lépés, felismert elemek vizuális jelölése, CSV/JSON export.

A nyilvános STC-1000 kézikönyvek és termékábrák alapján a háromjegyű piros LED-kijelző, a °C jelzés, valamint a Cool/Heat/Set státuszjelzők jellemzőek. A megjelenés változatonként eltérhet; a cél a könnyű LED-azonosítás, nem a pontos előlapmásolat. Hivatkozások:
- https://www.olimex.com/Products/Tools/Temperature-Controllers/STC-1000-220V/resources/STC-1000-220V.pdf
- https://m.media-amazon.com/images/I/91GQpPIjeWL.pdf

A felhasználó kifejezetten elengedte a fénykép bekérését és a teljes vizuális azonosságot. A következő fejlesztési lépés a sematikus, kattintható SVG/HTML előlap és a kijelölések lépésenkénti mentése. Ez a UI-specifikáció nem változtat az elektromos biztonsági korlátozásokon: GPIO-teszt csak az eredeti kontroller leválasztásának és az áramkorlátozásnak az ellenőrzése után.


## Első kattintható LED-mapper firmware elkészült

Új különálló Arduino sketch:
`esp32c3_led_mapper/esp32c3_led_mapper.ino`

GitHub:
https://github.com/kohalmi666/teszt/blob/main/esp32c3_led_mapper/esp32c3_led_mapper.ino

Funkciók:
- STC-1000-szerű háromjegyű SVG kijelző, minden számjegyen külön a–g szegmens és tizedespont;
- külön kattintható °C, °F, COOL, HEAT és SET;
- több elem egyidejű kijelölése, kijelölés törlése, „Semmi nem világít” és „Több LED világít” állapot;
- 42 sorszámozott címkézési lépés, előző/következő, mentés, visszavonás;
- böngésző localStorage mentés, JSON és CSV export;
- Wi-Fi STA, ha a felhasználó kitölti a hitelesítő adatokat, egyébként saját AP: `STC1000-LED-Mapper`, alapértelmezett jelszó: `CHANGE-ME-1234` (feltöltés előtt cserélendő).

Fontos implementációs határ: a 42 lépés ebben az első verzióban csak címkézési hely, nem 42 tényleges elektromos GPIO-minta. A sketch szándékosan nem állítja kimenetre és nem hajtja meg a kijelző GPIO-it. Így a webes felület tesztelhető anélkül, hogy ismeretlen LED-áramkorlátozás mellett elektromos kockázatot vállalnánk. A tényleges mintagenerátort csak a kijelző áramkorlátozásának és az eredeti vezérlő leválasztásának ellenőrzése után szabad megírni.

Telepítés: Arduino IDE-ben nyisd meg az `esp32c3_led_mapper.ino` fájlt, válaszd ki az ESP32-C3 SuperMini lapot, töltsd fel. Alapértelmezésben csatlakozz a `STC1000-LED-Mapper` Wi-Fi hálózathoz a sketchben megadott jelszóval, majd nyisd meg a soros monitoron kiírt AP-címet (általában `http://192.168.4.1`). A Wi-Fi jelszót feltöltés előtt változtasd meg. A firmware Arduino-ESP32 core 3.x-re készült; ebben a környezetben fizikai boardon történő fordítás/feltöltés még nem volt ellenőrizhető.


## Következő firmware-verzió: folyamatos multiplexelt kijelzőmeghajtás – tervezési döntés

A cél az eredeti vezérléshez hasonló folyamatos, időzített multiplexelés, nem pusztán fix GPIO-kombinációk léptetése és nem a böngészőből küldött lassú GPIO-parancsok.

A meglévő rögzítésekben a jelölt LED-pulzusok kb. 4,0 ms-onként ismétlődnek (kb. 250 Hz), az impulzusok jellemzően 75–100 µs hosszúak. BLINK esetén kb. 253–257 ms-os hosszú megszakítások láthatók; a LED impulzusa nem 250 ms hosszú.

A következő változat tervezési célja kb. 4 ms-os frame-periódus (250 Hz), rövid, időzített LED-slotokkal a frame-en belül. A web UI a logikai megjelenítendő mintát állítja be; a C3 helyben, hardveres időzítővel futtatja folyamatosan a scan engine-t. Egy mintában több szegmens/ikon is aktív lehet.

A 250 Hz a meglévő jelölt impulzusok ismétlődési periódusából következő erős becslés, de még nem bizonyított specifikációja a teljes eredeti kijelző scan-protokollnak. A 75–100 µs impulzusszélesség sem bizonyítottan érvényes minden kijelző-slotra.

Architektúra:
1. logikai képkocka: a web UI által kiválasztott szegmensek/ikonok;
2. időzített scan engine: a logikai képet a feltérképezett elektródapárokra fordítja, és 250 Hz-es frame-ben ismétli.

A tényleges GPIO source/sink/Hi-Z sorozatot nem szabad kitalálni. A 7 vezetékes charlieplex topológia még hipotézis, és a jelenlegi logger nem rögzíti a GPIO irányát. A meghajtás csak az eredeti vezérlő teljes leválasztása, az áramkorlátozás mérése, a LED-polaritások és a hét vezeték/pin megfeleltetésének igazolása után aktiválható. Addig maradjon a böngészős térképezés és a GPIO-t nem hajtó tesztmód.


## GPIO-meghajtás: felhasználói mérés és következő implementáció

A felhasználó jelezte, hogy megmérte a kijelző hét csatlakozási pontját: a VCC és GND irányába megaohm nagyságrendű ellenállást tapasztalt. A hét vezeték közvetlenül az eredeti kontroller I/O lábaira csatlakozik. A felhasználó ebből arra következtet, hogy az áramkorlátozás a kijelzőben van.

Ez hasznos mérési adat, és a következő firmware-verzióba bekerül a tényleges GPIO-meghajtó réteg is. A mérés ugyanakkor önmagában nem azonosítja a LED-ek soros áramkorlátozó elemét: a VCC/GND felé mért ellenállás nem feltétlenül ugyanaz az útvonal, mint a működés közbeni LED-áram útvonala. A direkt MCU-kapcsolat sem bizonyítja önmagában, hogy a korlátozás a kijelzőben van; azt az eredeti kontroller GPIO-ja vagy más áramköri elem is adhatja.

Firmware-terv:
- A logikai kijelzőkép független marad az elektromos meghajtástól.
- A helyi scan engine célja kb. 4 ms frame-periódus (250 Hz); a böngésző csak a kívánt képet/mintát küldi.
- A scan engine a hét vonalat egyenként Hi-Z állapotba teszi, majd csak a kiválasztott, konfigurált source/sink párt hajtja meg az adott slotban.
- A hét ESP32-C3 GPIO láb és a LED-ekhez tartozó irányított vonalpárok konfigurálhatók lesznek; a pontos pin-hozzárendelés és polaritás nincs még dokumentálva, ezért nem szabad találomra végleges értékeket beégetni.
- A meghajtás külön engedélyező kapcsoló mögött marad, és induláskor minden kijelző GPIO Hi-Z. Ismeretlen vagy üres mapping esetén a firmware nem hajt ki GPIO-mintát.
- A fizikai teszt első lépése rövid, áramkorlátozott impulzus és árammérés; a folyamatos multiplexelés csak a mért áram és a LED-ek megengedett értéke alapján állítható be.

A felhasználó kifejezetten kérte, hogy a következő verzióban már legyen benne a GPIO-meghajtás. Ez a döntés a meghajtó szoftverréteg implementálását jelenti, nem azt, hogy a hét vezeték tényleges pinoutja, a Charlieplex topológia, a LED-polaritások vagy a megengedett áram már bizonyított. A fizikai meghajtást ezek konfigurálása és ellenőrzése után lehet bekapcsolni.


## ESP32-C3 LED driver v2 – első implementáció

Új, külön sketch készült, az első mapper sketch változatlanul megmaradt:

`esp32c3_led_driver_v2/esp32c3_led_driver_v2.ino`

GitHub:
https://github.com/kohalmi666/teszt/blob/main/esp32c3_led_driver_v2/esp32c3_led_driver_v2.ino

A v2 tartalma:
- kattintható 3 számjegyes, 7-szegmenses webes kijelző, tizedespontokkal és °C/°F/COOL/HEAT/SET ikonokkal;
- a kiválasztott logikai LED-minta bitmaszkként jut el az ESP32-C3-hoz;
- helyi ESP timer alapú scan scheduler, 4 000 µs frame-céllal (250 Hz), 50 µs scheduler tickkel és 100 µs névleges LED-slotokkal;
- külön GPIO scan enable/disable API és állapotlekérdezés (`/api/status`);
- minden scan tick előtt a kijelzővonalak Hi-Z állapotba kerülnek, és csak a konfigurált source/sink pár lehet kimenet;
- 29 logikai LED-hez külön irányított vonalpár-tábla.

Biztonsági konfiguráció jelenleg szándékosan üres:
- `DISPLAY_PINS[7]` minden eleme -1;
- `LED_ROUTES[29]` minden eleme unmapped (-1,-1);
- `COMPILED_DRIVE_PERMISSION=false`;
- induláskor a kijelző GPIO-k Hi-Z, a runtime meghajtás tiltott.
Ezért a web UI és a scheduler tesztelhető, de a fizikai LED-eket ez a commit még nem hajtja meg. A valódi meghajtáshoz a mért/igazolt hét GPIO-hozzárendelést és mind a 29 LED source/sink útvonalát be kell állítani, majd a fordítási engedélyt tudatosan true-ra kell állítani. A hét pin kiosztása nem található ki: az ESP32-C3 konkrét board pinoutját is figyelembe kell venni.

A v2 forrás ebben a környezetben még nincs Arduino toolchainnel lefordítva és fizikai ESP32-C3-on tesztelve. A 250 Hz egy tervezési cél; a valós frame jittert és a GPIO impulzusszélességet oszcilloszkóppal/logic analyzerrel kell ellenőrizni. Az ESP timer callback ütemezése nem garantál hardveres, jittermentes 50 µs-os ISR-t. A 100 µs slot jelenleg paraméterezett kiinduló érték, nem a teljes kijelzőre igazolt protokoll.
  
## Történeti 35,4 °C-os ON/BLINK pár – a2e28c2

A felhasználó által megadott a2e28c2 commit (a jelenlegi main történetének őse) két, később a main faállapotából eltávolított CSV-t tartalmazott. Mindkettő metadata szerint 35,4 °C, COOL mód, HEAT_LED=OFF, SET_LED=OFF; az egyik COOL_LED=ON, a másik COOL_LED=BLINK. A felvételek 49 152 mintásak, 25 µs medián mintaközűek és kb. 1,229 s hosszúak.

| Mutató | ON: (10).csv | BLINK: (15).csv |
|---|---:|---:|
| UTC idő | 20:24:39.957Z | 20:23:11.767Z |
| Scan-periódus | 4 010,6 µs | 4 011,4 µs |
| Scan-frekvencia | 249,339 Hz | 249,290 Hz |
| 80-bin móduszstabilitás | 89,90% | 88,09% |
| CH2 kitöltés | 21,0286% | 19,3420% |
| CH6 kitöltés | 24,4344% | 22,7519% |
| CH5 kitöltés | 0% | 0% |
| Egyedi maszkok | 28 | 28 |
| Pontos 0x22 impulzusesemény | 307 | 133 |

A 0x22 események medián szélessége mindkét fájlban 100 µs. ON alatt a kezdőpontok medián távolsága 4 000 µs, hosszú szünet nincs. BLINK alatt a normál eseményköz 3 999–4 026 µs, két hosszú szünet 252 750 és 252 700 µs; a rögzítés három impulzuscsoportja 62, 63 és 8 eseményből áll. A maszk teljes előfordulása 1 446 mintáról 627 mintára csökken.

A 80-bin legjobb móduszprofil 97,272% bit-hasonlóságot, 90,483% pontos állapategyezést és 53/80 fáziseltolást ad; 10 rekesz módusza eltér. A teljes fázisonkénti 128 állapotú eloszlás 83,971%-ban hasonló (TVD=0,160287; shift=52). A felbontásérzékenység: 40 bin 98,168% / 90,888% / 86,611%; 80 bin 97,272% / 90,483% / 83,971%; 160 bin 99,477% / 98,170% / 92,923%; 320 bin 99,421% / 97,973% / 92,101% (módusz / pontos egyezés / teljes eloszlás).

Ez a pár alátámasztja, hogy a 0x22 rövid impulzussorozat együtt változik a COOL_LED ON/BLINK címkével, de a 10 eltérő móduszrekesz és a teljes eloszlás 83,97%-os egyezése miatt nem bizonyítja, hogy a teljes hullámforma-változás kizárólag a Cool LED-ből ered. A jelenlegi main 35,6 °C-os párja tisztább: 99,728% / 99,049% módusz-egyezés, egyetlen eltérő 80-bin rekesz (0x22 → 0x00), és 88,950% teljes eloszlás-hasonlóság.

A commitban lévő 20261201_142130.jpg és 20261201_144612.jpg képek 21,1 és 21,4 kijelzett értéket mutatnak, nem 35,4-et; a fájlnevek időpontjai sem illeszkednek a CSV-k 20:23Z/20:24Z idejéhez. Nem tekintjük őket e CSV-k szinkron fotóinak. A jelenlegi main 20261202_073903.jpg képe sem szinkron a 35,6-os pár 06:19–06:20 helyi idejével.

**Értelmezés:** a 0x22 (CH2+CH6) erős Cool-állapotjelölt. A fizikai LED-kapcsolat továbbra sem bizonyított, mert a CSV csak logikai szinteket rögzít, GPIO-irányt/Hi-Z állapotot nem. Hőmérsékletet hullámforma-hasonlóságból nem dekódolunk.
