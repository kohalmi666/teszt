# STC-1000 kijelző – projektösszefoglaló

## Cél

Az STC-1000 termosztát hét kijelzővezetékének (CH1–CH7) logikai jeleiből szeretnénk megérteni a multiplexelt kijelző működését, majd később külön dekódolni a számjegyeket és a kijelző állapotjelzőit.

A repó korábbi mérési mintái eltávolításra kerültek a `main` ágról. Az új mérési sorozatot a jelen dokumentum alapján, tiszta és egységes protokoll szerint kell felvenni.

## Ami a jelenlegi elemzésekből biztos

- A felvételek hét digitális csatorna logikai állapotát rögzítik; a CSV formátum oszlopai: `Sample`, `Time_us`, `CH1` … `CH7`.
- A korábbi rögzítések tipikusan 24 576 mintát tartalmaztak, 50 µs körüli mintaközzel és kb. 1,229 s időtartammal. A V3 rögzítő 49 152 mintát készít 25 µs körüli mintaközzel, hasonló teljes időtartam mellett.
- A jelben stabil, ismétlődő kijelzőciklus figyelhető meg, körülbelül 4,011 ms (kb. 249,3 Hz). A felvétel kezdőfázisa eltérhet, ezért az összehasonlításhoz ciklusfázis szerinti hajtogatás és körkörös fáziseltolás szükséges.
- A CH5 a korábban vizsgált felvételekben végig alacsony volt. Ez önmagában nem bizonyítja, hogy a fizikai vezeték nincs bekötve vagy nem használatos.
- A csatornák időbeli sorrendje és fázishelyes állapota fontosabb, mint a csatornánkénti magas szintű kitöltési tényező önmagában.
- A jelenlegi feldolgozás jelanalízis és ismert felvételek hullámforma-összehasonlítása. A hasonlósági pontszám nem hőmérséklet-dekódolás, és nem azonosítja biztosan a fizikai LED-szegmenst.
- A kijelző nem csak hőmérsékletet mutathat: a Cool, Heat és Set jelzők, az F1–F4 paraméterképernyők, valamint hibajelzések is külön képernyőállapotot alkothatnak.
- A Charlieplexelés lehetséges magyarázat, de a CSV-k csak logikai szinteket tartalmaznak. A GPIO-kimeneti/bemeneti iránya és a Hi-Z állapot nincs rögzítve, ezért a Charlieplexelés jelenleg nem bizonyított.

## Eszközök

Python 3.10+ szükséges. A Python elemzőprogramok külső csomag nélkül futnak.

- `stc1000_decoder.py` – CSV beolvasása, ciklus becslése, fázisprofil készítése és referencia-összehasonlítása.
- `stc1000_profile_diagnostics.py` – fázisprofil- és állapoteloszlás-diagnosztika.
- `stc1000_capture_report.py` – egy felvétel rangsorolása a referenciafelvételekhez képest.
- `stc1000_repeatability.py` – több CSV ismételhetőségi elemzése ZIP-archívumból; az archívumot nem bontja ki a fájlrendszerbe.
- `esp32c3_stc1000_recorder/esp32c3_stc1000_recorder.ino` – ESP32-C3 rögzítőprogram.
- `tests/` – az elemző eszközök automatizált tesztjei.

Példa parancsok:

```bash
python stc1000_decoder.py uj_felvetel.csv --no-match
python stc1000_decoder.py uj_felvetel.csv --calibration-dir ./references
python stc1000_profile_diagnostics.py --compare meres_a.csv meres_b.csv
python stc1000_capture_report.py uj_felvetel.csv
python stc1000_repeatability.py meresek.zip
```

A referenciaillesztéshez megadott könyvtárban `stc1000_capture_*.csv` nevű CSV-ket keres a program.

## Rögzítő

Az ESP32-C3 sketch Arduino-ESP32 3.x core-hoz készült. A GPTimer hardveres periódikus riasztást ad; a hét GPIO állapotát a megszakításkezelő egyidejűleg olvassa. A rögzítő tényleges időbélyegeket tárol, így a mintavételi eltérések/jitter kimutathatók.

A GPIO-olvasás továbbra is szoftveres ISR-ben történik. Egy késői megszakítás időben későbbi állapotot olvashat, és az időbélyeg nem tudja visszaállítani az elmulasztott pillanat állapotát. Nagy pontosságú, jittermentes rögzítéshez később perifériás/DMA-alapú mintavétel vagy külső logikai analizátor lehet szükséges.

## Új minták felvételi protokollja

Minden új CSV-hez rögzítsük külön:

1. a kijelzőn látható teljes értéket és a °C jelzést;
2. Cool, Heat és Set állapotát (ki/be/villog);
3. képernyőállapotot: normál mérés, F1/F2 gyors lekérdezés, F1–F4 menü vagy egyéb;
4. a mintavételi periódust, a rögzítő verzióját és a tényleges mintaszámot;
5. a mérés sorszámát és a vele időben párosítható előlapfotót.

Az összehasonlítható ismétlésekhez azonos kijelzett értéket és azonos működési állapotot legalább háromszor rögzítsünk. A fájlnév ne legyen az egyetlen címke: a méréshez tartozó metaadatot is őrizzük meg.

## Következő lépések

1. Új, címkézett mérési sorozat felvétele az egységes protokoll szerint.
2. A hét MCU-láb irányának és Hi-Z állapotának rögzítése, ha ez biztonságosan és műszakilag lehetséges.
3. A fázisprofilok és az előlapfotók szinkron párosítása.
4. A kijelzőszegmensek és státuszjelzők kísérleti azonosítása.
5. Csak a fenti lépések után külön számjegy- és állapotdekóder kialakítása.

## Valós kijelzőfotó alapján pontosított előlap – 2026-12-02

A Library `/images/kijelzo.webp` képét megvizsgáltuk. A kijelző tényleges geometriája:
- két nagy, bal oldali hét szegmenses számjegy;
- egy kisebb, jobb oldali hét szegmenses számjegy;
- négy számjegyhez tartozó pont: az első nagy számjegy után két külön pont található (egy felső pont és egy alsó tizedespont), a második nagy számjegy után egy alsó tizedespont, valamint a kisebb harmadik számjegy után egy alsó tizedespont; továbbá a °C jelzés pontja ettől különálló fizikai szegmens, a C betűtől balra és feljebb;
- négy külön bal oldali jelző (két kis kör felül, egy vízszintes téglalap középen, egy kör alul);
- jobb felül külön C betű és attól messze balra/feljebb egy külön fokpont.

A mapper SVG-ábráját ehhez igazítottuk. A négy bal oldali jelző ideiglenes `AUX1`–`AUX4` neveket kapott, mert a fotó alakjukat mutatja, de a funkciójukat még nem bizonyítja. A kijelzőfotó alapján tehát 3×7 szegmens + 4 számjegyhez tartozó pont (köztük az első számjegy utáni felső és alsó pont) + 1 külön Celsius-fokpont + 4 AUX + 1 C betű = 31 külön megfigyelhető elem.

## LED mapper – második mérési kör

A mapper első verziója 7 GPIO-vonal összes irányított párját próbálta: 7 × 6 = 42. Ez matematikailag teljes a kétvezetékes, irányított LED-meghajtási párokra, de nem bizonyítja, hogy a fizikai kijelző minden szegmense ebben a modellben, a korábbi időzítéssel láthatóvá válik.

A 2026-12-02-i új verzió módosításai:
- A webes kijelzőábra a feltöltött fizikai panel fotójához igazítva: két nagy bal oldali számjegy és egy kisebb jobb oldali számjegy; a °C jelzés külön jelenik meg, a további állapotjelölők kattintható pontokként szerepelnek.
- A meghajtás először 5 ms / 10 ms (50% kitöltés) impulzusos volt. A megfigyelés során több szegmens halvány vibrálása jelentkezett, ezért a 2026-12-02-i javítás a folyamatos, statikus GPIO-meghajtásra váltott: egy irányított GPIO-pár HIGH/LOW állapota a következő lépésig vagy a GPIO STOP parancsig változatlan marad.
- A Hi-Z állapotban a GPIO bemeneti módba kerül, és a belső felhúzó kikapcsolását is explicit módon kérjük.
- A meghajtásnál előbb Hi-Z állapotból állítjuk be a kimeneteket, majd kapcsoljuk a forrás lábat HIGH-ra és a nyelőt LOW-ra.
- A duplikált GPIO STOP gomb eltávolítva.

Az első mérés 18 különböző elemet azonosított, de 22 lépés üres maradt. Az üres lépések nem bizonyítják, hogy az adott párhoz nem tartozik szegmens: az alacsony, 10%-os korábbi kitöltés, a Hi-Z/pull-up kezelés, a fizikai megfigyelés vagy a kétvezetékes modell korlátja is okozhatott kihagyást.

A 42 pár csak akkor teljes, ha minden LED pontosan egyetlen irányított GPIO-pár között van bekötve. Ha a kijelző közös pontot, további meghajtási állapotot, eltérő GPIO-kiosztást vagy időben váltott kombinációt használ, más tesztmódra is szükség lehet. A következő mérésben a már azonosított elemeket is érdemes újra ellenőrizni, nem csak a korábban üres lépéseket.

## Kijelzőszegmensek azonosításának állapota – 2026-12-02

A `stc1000-led-map.csv` fájl a repó gyökerében található; a mapper sketch a `esp32c3_led_mapper/esp32c3_led_mapper.ino` útvonalon van.

A CSV 42 tesztlépést tartalmaz. Ezek közül 20 lépésben van legalább egy kiválasztott kijelzőelem. A kiválasztott elemek között 18 különböző fizikai kijelzőelem szerepel; a `D3_dp` három lépésben is ismétlődik.

### Azonosított elemek (18)

- 1. számjegy: `D1_a`, `D1_b`, `D1_c`, `D1_e`, `D1_f`, `D1_g`, `D1_dp` (7/8)
- 2. számjegy: `D2_a`, `D2_b`, `D2_d`, `D2_f`, `D2_g`, `D2_dp` (6/8)
- 3. számjegy: `D3_d`, `D3_e`, `D3_f`, `D3_dp` (4/8)
- Állapotjelző: `COOL` (1/5)

### Még nem azonosított elemek (11)

- 1. számjegy: `D1_d`
- 2. számjegy: `D2_c`, `D2_e`
- 3. számjegy: `D3_a`, `D3_b`, `D3_c`, `D3_g`
- Állapotjelzők: `unit_C`, `unit_F`, `HEAT`, `SET`

Összesen 29 kattintható kijelzőelem van a mapper felületén (3 × 8 számjegyelem és 5 állapotjelző), ebből 18 azonosított és 11 hiányzik.

Fontos: a CSV üres `selected_elements` mezői nem tartalmaznak pozitív azonosítást. Ezeket nem számoljuk az azonosított elemek közé; önmagukban nem bizonyítják, hogy az adott lépésben fizikailag semmi nem világított.

A következő feladat a fennmaradó 11 elem célzott azonosítása. A korábbi „0 azonosított elem” állapot elavult, a mapper CSV eredményei ezt felülírják.

## Megjegyzés

A régi mintafájlok eltávolítása nem törli a korábbi Git-előzményeket. A régi adatok a korábbi commitokban továbbra is elérhetők lehetnek.


## Első nagy számjegy utáni kettős pont – 2026-12-02

A kijelzőfotó pontosítása alapján az első nagy számjegy után nem egy, hanem két különálló pont van: egy felső pont és egy alsó tizedespont. A mapperben ezek külön azonosítók:
- `D1_topdot` – felső pont az első nagy számjegy után;
- `D1_dp` – alsó tizedespont az első nagy számjegy után.

A második nagy számjegy utáni alsó pont `D2_dp`, a harmadik kis számjegy utáni alsó pont `D3_dp`. Így négy számjegyhez tartozó pont és a külön Celsius-fokpont szerepel a rajzon; a teljes fizikai elemkészlet 31 elem. A felső és alsó pontot a GPIO-mérésben külön kell azonosítani.


## Wi-Fi konfiguráció külön fájlban – 2026-12-02

A LED mapper fő sketch-e a Wi-Fi SSID és jelszó helyi deklarációit kikommentezi, és a konfigurációt a `#include "p.c"` soron keresztül várja. A `p.c` fájlnak az Arduino sketch mappájában, az `esp32c3_led_mapper/` könyvtárban kell lennie, hogy a relatív include feloldható legyen. A repó ellenőrzésekor a fájl még nem volt jelen a GitHub `main` ágán; ezért a módosított sketch csak akkor fordítható, ha a `p.ino` ténylegesen bekerül ebbe a mappába. A fájl tartalmát nem módosítottuk.


Pontosítás: a Wi-Fi konfiguráció include fájlneve `p.c` (nem `p.ino`). A fő sketch-ben ennek megfelelően `#include "p.c"` szerepel.


## LED mapper – statikus GPIO-meghajtás – 2026-12-02

A kijelzőn több szegmens halvány vibrálása jelentkezett az impulzusos tesztelés közben. A mapper firmware ezért már nem 5 ms / 10 ms periódussal villogtatja az aktuális GPIO-párt.

Az új működés:
- A kiválasztott forrás GPIO folyamatosan HIGH, a nyelő GPIO folyamatosan LOW.
- A másik öt kijelzővezeték Hi-Z állapotban marad.
- A kiválasztott pár addig aktív, amíg a kezelőfelületen a következő/előző lépésre nem váltunk, vagy meg nem nyomjuk a GPIO STOP gombot.
- A STOP minden kijelző-GPIO-t Hi-Z állapotba tesz.
- A webes állapotjelzés és a biztonsági megjegyzés is a folyamatos meghajtást írja le.

Ez a változtatás segít elkülöníteni, hogy a vibrálást az időbeli impulzusos meghajtás okozta-e. Nem bizonyítja önmagában, hogy a kijelző belső áramkorlátozása megfelelő, ezért az eredeti vezérlő kimeneteit továbbra is le kell választani, és az első próbánál figyelni kell az áramfelvételt és a melegedést.

A módosítás commitja: `629c64b6073029cc39421a6616989d3ca78dcc44`.


## Cool LED kontrollmérések – 2026-12-01/02

A main ág jelenlegi mérési párja a 35,6 °C-ként címkézett **stc1000_capture_35_6.csv / stc1000_capture_35_6_v2.csv**: a CSV-metaadat szerint minden fő feltétel azonos, a COOL_LED ON, illetve BLINK. A korábbi, **a2e28c2** commitban szereplő két 35,4 °C-os CSV ugyanezt a kontrollt ismétli; ez a commit a main történetének része, de a két régi fájlt később eltávolították a jelenlegi faállapotból.

A hétcsatornás maszk **0x22** (CH2 és CH6 magas) pontos előfordulásai a folyamatos COOL állapotban kb. 4 ms-onként ismétlődnek, kb. 100 µs szélességgel. BLINK esetén a sorozatban kb. 253–257 ms-os megszakítások jelennek meg. Ez erős korreláció a COOL_LED metaadattal, de a fizikai LED-hozzárendelés még nem bizonyított: a rögzítő nem tárolja a GPIO-kimeneti irányt és a Hi-Z állapotot.

A 35,6-os pár 80 rekeszes móduszprofilja 99,73% bit-hasonlóságot és 99,05% pontos móduszegyezést ad; egyetlen rekeszben 0x22 → 0x00 az eltérés. A 35,4-es történeti pár gyengébb: 97,27% / 90,48%, tíz eltérő móduszrekesszel. A teljes 128 állapotú, fázisonkénti eloszlás hasonlósága rendre 88,95% és 83,97%; a móduszprofil magas egyezése tehát nem jelenti a teljes mintavételi eloszlás azonosságát.

A két 35,4-es CSV-hez a commitban található fotók nem tekinthetők szinkron bizonyítéknak: a képeken 21,1 és 21,4 látható, miközben a CSV-metaadat 35,4-et mond, és a fájlnevek időpontjai sem illeszkednek a CSV UTC-időihez. A jelenlegi 35,6-os felvételekhez a 20261202_073903.jpg kép szintén nem időben párosított. A fotókat ezért nem használtuk a LED-állapot igazolására.

Részletes, reprodukálható eredmények: **COOL_LED_ANALYSIS.md** és **STC1000_REVERSE_ENGINEERING.md**. Hullámforma-hasonlóságból nem következtetünk új hőmérsékletre, és CH-csatornát sem nevezünk meg fizikai szegmensként bizonyíték nélkül.


## Main ág ellenőrzése – 2026-12-03

A jelenlegi main HEAD: `d7cc5e6713b044fc255c5e7a05294e0b318be72e`. Az előző munkajegyzetben rögzített `cc60f41535520d650761594090aafd0c5a5cd0cf` állapothoz képest a main új mapper-annotációkat és részletes elemzési dokumentációt tartalmaz; **új, nyers hétcsatornás recorder-capture CSV nem került be**. A jelenlegi nyers capture-referencia továbbra is a két 35,6 °C-ként címkézett fájl: `stc1000_capture_35_6.csv` és `stc1000_capture_35_6_v2.csv`.

Új, 2026-12-02-i mapper-annotációk a main ágon:
- `docs/measurements/2026-12-02_pair_scan_30.csv` – 30 irányított pár annotációja;
- `docs/measurements/2026-12-02_pair_scan_42.csv` – a 42 irányított pár teljesebb annotációja: 32 címkézett sor és 10 explicit `none`;
- `docs/measurements/2026-12-02_triple_scan_60.csv` – 60 lépés, 54 pozitív annotáció és 6 explicit `none`;
- `docs/measurements/2026-12-02_four_gpio_210.csv` – 210 lépés, 204 nem üres címkézés és 6 üres sor;
- `docs/measurements/2026-12-02_five_gpio_180.csv` – 180 lépés, 178 nem üres címkézés és 2 üres sor;
- `measurements/2026-12-02_targeted_pair_isolation_30.csv` – 30 lépéses célzott annotáció.

Ezek mapper/optikai címkézési CSV-k, nem időbélyegzett CH1–CH7 recorder-hullámformák. Az üres mező nem azonos az explicit `none` jelöléssel. A mapper `updated_at` mező a rekord mentésének ideje, nem feltétlenül a LED-megfigyelés pillanata. A dokumentált 42-pár és későbbi célzott tesztek között több CH3/CH4/CH5 irányban modellütközés szerepel; ezért a `KNOWN_PAIRS` nem bővült automatikusan.

A main új részletes dokumentációja a kb. 4,011–4,015 ms-os scan-ciklust és a D3 részleges fázisdekódolásának állításait rögzíti. A jelentés 11 korábbi capture-re hivatkozik az `analysis/phase-diff-diagnostics` ágról; ezek nem találhatók a jelenlegi main fájlfájában, ezért ebben az ellenőrzésben nem tekinthetők main-ból önállóan újrafuttatható bemenetnek. A D3 eredmény jelenleg a main-en tárolt elemzési dokumentációban szereplő, részleges eredmény, nem teljes dekóder.

A `20261202_073903.jpg` továbbra sem időben párosítható a 35,6-os capture-párral, és a most hozzáadott mapper-CSV-khez sem található új szinkron fotó. A COOL LED `0x22` korrelációs eredménye változatlan; új, párosított waveform/fotó hiányában nem erősíthető tovább.
