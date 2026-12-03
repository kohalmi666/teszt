# STC1000 LED-kijelző visszafejtése – mérési állapot (2026-12-02)

## Cél és hardver

Az eredeti STC1000 termosztát LED-kijelzőjének hét vezetékes meghajtását térképezzük fel ESP32-C3 SuperMini segítségével. A kijelző fizikai elemei a jelenlegi felületen:

- 3 számjegy, egyenként 7 szegmenssel (D1, D2, D3)
- 4 pontjelzés: D1_topdot, D1_dp, D2_dp, D3_dp
- fokjelzés: unit_degree
- Celsius-jel: unit_C
- négy bal oldali indikátor: AUX1–AUX4

A vizsgált hat ESP32 scan GPIO: **{6, 7, 0, 1, 20, 21}**. A hetedik vonal, **GPIO10 / CH5**, a tesztek firmware-ében fixen OUTPUT LOW, nem része a kombinációknak.

## Kritikus mérési korlátozás

A 210 lépéses mérés alatt az eredeti STC1000 vezérlő hét GPIO-vezetéke továbbra is csatlakoztatva maradt a kijelzőhöz; a felhasználó nem tudja ezeket leválasztani. Emiatt az eredeti vezérlő kimeneti fokozatai és a hozzájuk tartozó áramutak befolyásolhatják az ESP32 által létrehozott állapotokat.

A 60 lépéses, három-GPIO-s mérésnél az eredeti vezérlő VCC és GND tápja le volt választva, de a hét GPIO-vezeték akkor is csatlakoztatva maradt. A 210 lépéses mérés tápállapotáról nincs külön megerősített adat.

**Következmény:** az eredmények a jelenlegi, összekötött rendszer viselkedését írják le. Nem tekinthetők még az önmagában álló kijelző tiszta, végleges GPIO-mátrix térképének. A sokszegmenses felvillanások lehetnek valódi mátrix-áramutak, de az eredeti vezérlő csatlakoztatott kimenetei is hozzájárulhatnak.

## Eddigi tesztek

| Teszt | Meghajtási mód | Lépések | Megjegyzés |
|---|---|---:|---|
| Első irányított párok | Két GPIO aktív | 42 | Többes/halvány áthallás is előfordult |
| Második párteszt | Két GPIO aktív, GPIO10 fix LOW | 30 | Tisztább eredmény; a 30. lépésben nem világított semmi |
| Hármas teszt | Három GPIO aktív | 60 | Több két-LED-es kombináció; az eredeti vezérlő GPIO-i csatlakoztatva maradtak |
| Négyes teszt | 4 aktív GPIO, 2 Hi-Z | 210 | Mind a 15 négyes csoport 14 vegyes HIGH/LOW mintája |

### A 210 lépéses teszt matematikája és meghajtása

A hat scan GPIO közül négy kiválasztása:

- C(6,4) = 15 különböző négyes csoport
- csoportonként 2^4 = 16 HIGH/LOW minta
- a teljesen LOW és teljesen HIGH minta kihagyva: 14 vegyes minta
- összesen: 15 × 14 = **210 lépés**

A csoporton kívüli két scan GPIO Hi-Z. GPIO10 / CH5 végig OUTPUT LOW.

A jelenlegi firmware:
- fájl: `esp32c3_led_mapper/esp32c3_led_mapper.ino`
- utolsó ismert firmware-commit a mérés előtt: `195954eb8416db424392594889c00bbe287450ae`
- a fájl a 210 állapotot a fenti sorrendben hajtja meg.
- Szöveges kódellenőrzés történt; Arduino-fordítás és hardveres validáció nincs igazolva.

## A 210 lépéses mérés fő megfigyelései

A felhasználó által megadott teljes eredmény 210 soros. Hat sornál üres a `selected_elements` mező (85, 112, 113, 126, 127, 140); ezekhez nem lett külön `special=none` jelölés rögzítve, ezért nem szabad biztosan „semmi nem világított” eredményként kezelni.

Sok lépésben több kijelzőelem jelent meg egyszerre, például:

- 8: D3_b; D3_c
- 32–33: D1_c; D1_g (mindkét lépésben)
- 86–87: D2_b; D2_dp (mindkét lépésben)
- 92–93: D2_f; D2_g (mindkét lépésben)
- 143: D1_dp; D2_b; D2_d; D2_dp
- 199: D1_b; D1_e; D2_a; D2_b

Az AUX1 és AUX2 több különböző csoportban/mintában ismételten megjelent. Ez érdekes, de az eredeti vezérlő csatlakoztatottsága miatt nem bizonyít önmagában egyedi meghajtóvonalat vagy polaritást.

### A 210 sorban nem szereplő elemek

A megadott címkék között nem található:

- D1_topdot
- D1_d
- D2_c, D2_e
- D3_a, D3_g
- AUX4
- unit_C

Ez nem bizonyítja, hogy ezek nem vezérelhetők; csak azt, hogy ebben a 210 állapotban nem kerültek rögzítésre.

## Következő matematikai lehetőségek

Ezek még **nem lefuttatott** tesztek:

| Teszt | Számítás | Vegyes állapotok |
|---|---:|---:|
| 5 aktív + 1 Hi-Z | C(6,5) × (2^5 − 2) = 6 × 30 | **180** |
| 6 aktív, 0 Hi-Z | 2^6 − 2 | **62** |

A 6 aktív GPIO-s tesztnél mind a hat scan GPIO egyszerre kimenetként HIGH vagy LOW. A teljesen LOW és teljesen HIGH állapot nincs benne a 62 vegyes állapotban.

## Biztonsági és értelmezési megjegyzések

- A GPIO10 / CH5 fix LOW beállítás a korábbi hullámforma-megfigyelésen alapul, amely szerint ez a vonal végig LOW volt; enable funkciója továbbra is hipotézis, nem bizonyított tény.
- A kijelzőben lévő áramkorlátozás a felhasználó feltételezése/mérése, de a megaohmos VCC–GND ellenállás önmagában nem bizonyítja az egyes LED-áramok biztonságos korlátozását.
- Ne maradjon szükségtelenül hosszú ideig statikus GPIO-meghajtás alatt a kijelző. Figyelni kell az áramfelvételt és a melegedést; rendellenességnél a tesztet le kell állítani.
- A következő tesztek eredményeit is a csatlakoztatott eredeti vezérlő miatti korlátozással kell értelmezni.

## Állapot röviden

A két-GPIO-s 30 lépéses teszt adott eddig viszonylag tiszta, egyedi LED-megfigyeléseket. A három- és négy-GPIO-s tesztekben sok kombinált felvillanás jelent meg. A 210 lépéses teszt hasznos mintázatokat adott, de az eredeti vezérlő hét jelvezetéke végig csatlakoztatva maradt, ezért a kijelző végleges bekötése még nem állapítható meg biztonsággal.


## Nyers mérési adatok – CSV archívum

A lépésenkénti eredmények külön CSV-fájlokban is el vannak mentve. A fájlok a felhasználó által megadott méréseket őrzik; a 210 soros mérés üres `selected_elements` mezői üresen maradtak, nem lettek automatikusan `none` értékre átírva.

- [Első párteszt – 42 lépés](measurements/2026-12-02_pair_scan_42.csv)
- [Második párteszt – 30 lépés](measurements/2026-12-02_pair_scan_30.csv)
- [Három-GPIO-s teszt – 60 lépés](measurements/2026-12-02_triple_scan_60.csv)
- [Négy-GPIO-s teszt – 210 lépés](measurements/2026-12-02_four_gpio_210.csv)
- [Öt-GPIO-s teszt – 180 lépés](measurements/2026-12-02_five_gpio_180.csv)

A 180 lépéses, öt aktív GPIO-s teszt firmware-e elkészült; a mérési eredményeket és elemzésüket az alábbi fejezet tartalmazza.


## Öt aktív GPIO + egy Hi-Z – 180 lépéses mérés (2026-12-02)

A 180 lépéses teszt eredménye megérkezett. A teszt hat lehetséges ötös GPIO-csoportot vizsgál, csoportonként 30 vegyes HIGH/LOW mintával; az adott csoportból kimaradó GPIO Hi-Z. GPIO10 / CH5 végig fix LOW.

### Első megfigyelések

- A 180 rekordból 178-nál van felsorolt látható elem; a 31. és 60. lépés selected_elements mezője üres. Ezeket üres mezőként kell megőrizni, nem szabad automatikusan none-ra alakítani.
- A 31–60. lépésblokkban 14 egymást követő pár azonos eredményt adott: 32–33, 34–35, 36–37, 38–39, 40–41, 42–43, 44–45, 46–47, 48–49, 50–51, 52–53, 54–55, 56–57 és 58–59. Ez arra utal, hogy ezeknél a mintáknál a Hi-Z-ra tett vezeték cseréje nem változtatta meg a megfigyelt LED-elemeket.
- Több eredményben egyszerre több szegmens világított. Példák: 3. lépés (D1_dp; D1_e; D2_b; D2_d; D2_dp), 6. lépés (AUX3; D1_b; D1_e; D2_a; D2_b; D3_f), 17. lépés (D1_c; D1_dp; D1_f; D1_g; D2_d; unit_degree).
- Az AUX3 több mintában megjelenik; az AUX1 és AUX2 is több helyen feltűnik. Ezek jelenléte nem bizonyít önálló, egyértelmű meghajtóvonalat.
- A korábbi tesztekhez hasonlóan a mérést nem szabad a kijelző önálló, tiszta mátrixának tekinteni: az eredeti STC1000 hét GPIO-vezetéke a mérés alatt csatlakoztatva maradt.

### Értelmezés

Az öt aktív GPIO-s mérés megerősíti, hogy a jelenlegi bekötési környezetben több LED-szegmens kombináltan aktiválódik. A 31–60. lépésblokk páronként azonos eredménye különösen hasznos: az ott váltogatott Hi-Z vezeték az adott két állapotban nem volt megkülönböztethető hatással a látható eredményre. Ez azonban önmagában nem bizonyítja, hogy az adott vezeték a kijelzőben nincs használatban; a csatlakoztatott eredeti vezérlő kimenetei és a mérési topológia továbbra is befolyásoló tényezők.

### 180 lépéses nyers adatok

A felhasználó által megadott teljes 180 soros CSV-eredmény archiválva: [öt aktív GPIO-s teszt – 180 lépés](measurements/2026-12-02_five_gpio_180.csv). A CSV 180 adatsort tartalmaz; a 31. és 60. lépés üres selected_elements mezője változatlanul megmaradt.


## Az 180 lépéses mérés részletes statisztikai elemzése

A nyers CSV gépi feldolgozásával:
- 180 rekordból 170 több kijelzőelemet felsoroló eredmény, 8 egyetlen elemet felsoroló eredmény és 2 üres mező (31. és 60. lépés) adódik.
- A 170 több elemes rekord az összes lépés 94,4%-a. Ez a mérés nem adott tiszta, egy GPIO-állapothoz egyetlen LED-et rendelő megfeleltetést.
- A 180 lépésben összesen 20 különböző címke fordult elő.
- Előfordulások: D1_g 35, D2_f 35, D1_c 34, D3_f 34, AUX2 33, D1_dp 32, unit_degree 32, D2_dp 32, D1_a 32, D2_g 32, D1_f 32, D1_b 31, D3_d 31, AUX1 31, D2_d 30, D1_e 30, D3_e 30, D2_a 32, D2_b 29, AUX3 29. (Mind a 20 előforduló címke szerepel a felsorolásban.)
- Nem fordult elő: D1_topdot, D1_d, D2_c, D2_e, D3_a, D3_b, D3_c, D3_g, D3_dp, AUX4, unit_C.

### Blokkonkénti eredmény

A firmware 6 blokkot futtatott, blokkonként egy-egy scan GPIO-t hagyott Hi-Z állapotban. A blokkok: 1–30 (GPIO6 kimarad), 31–60 (GPIO7), 61–90 (GPIO0), 91–120 (GPIO1), 121–150 (GPIO20), 151–180 (GPIO21).

| Lépések | Hi-Z GPIO | Több elemes rekord | Egy elemes rekord | Üres |
|---|---:|---:|---:|---:|
| 1–30 | 6 | 30 | 0 | 0 |
| 31–60 | 7 | 28 | 0 | 2 |
| 61–90 | 0 | 28 | 2 | 0 |
| 91–120 | 1 | 28 | 2 | 0 |
| 121–150 | 20 | 28 | 2 | 0 |
| 151–180 | 21 | 28 | 2 | 0 |

A 31–60. blokkban a 32–33, 34–35, 36–37, 38–39, 40–41, 42–43, 44–45, 46–47, 48–49, 50–51, 52–53, 54–55, 56–57 és 58–59 párok pontosan azonos címkelistát tartalmaznak. Ez a Hi-Z vezeték váltására vonatkozó ismétlődő megfigyelés, de nem bizonyítja az adott vezeték fölöslegességét.

### Összevetés a korábbi mérésekkel

| Teszt | Rekord | Több elemes | Egy elemes | Üres / none |
|---|---:|---:|---:|---:|
| 42-es párteszt | 42 | 2 többes jelölés | 30 | 10 none |
| 30-as párteszt | 30 | 0 | 28 | 2 none |
| 60-as hármas teszt | 60 | 27 | 27 | 6 none |
| 210-es négyes teszt | 210 | 180 | 24 | 6 üres |
| 180-as ötös teszt | 180 | 170 | 8 | 2 üres |

A 30 lépéses párteszt adta a legtöbb egyedi, egyetlen elemként rögzített eredményt (28/30), ezért jelenleg ez a legjobb kiindulási adat az elemek és a GPIO-párok összerendeléséhez. A 42-es korábbi párteszt két többes/ambivalens rögzítést is tartalmaz; a 60-as, 210-es és 180-as tesztekben a többes eredmények dominálnak.

### Előzetes következtetés a mátrixról

Az öt aktív GPIO-s teszt hat blokkja azt vizsgálta, hogy a hat scan vonal közül egyenként melyik maradhat Hi-Z mellett. Mivel a legtöbb állapotban egyszerre több LED-elem világított, a 180 rekord nem alkalmas arra, hogy egyedül belőle végleges, közvetlen szegmens–GPIO táblázatot állítsunk össze.

A 30 lépéses párteszt egyedi eredményeit kell elsődleges támpontként használni; a 180/210/60 lépéses eredményeket ellenőrző és topológiai kiegészítő adatként. A pontos GPIO-pár megfeleltetéshez a páronkénti firmware-lépéssorrendet is össze kell kapcsolni a CSV sorokkal. Az eredeti STC1000 mind a hét vezetéke csatlakoztatva maradt, ezért még ez az összevetés sem tekinthető a kijelző leválasztott, belső hálózata bizonyításának.


## Előzetes GPIO-pár → kijelzőelem térkép

A 30 lépéses párteszt firmware-kódjának sorrendje visszaellenőrizve a `73ca57c54a61b7b9bd7f989b40bb03a753aa9bef` commit diffjéből. A vizsgált pin-sorrend `{6, 7, 0, 1, 20, 21}`; minden sorban a bal oldali GPIO HIGH (forrás), a jobb oldali GPIO LOW (nyelő), a többi scan GPIO Hi-Z, GPIO10 fix LOW.

| HIGH GPIO → LOW GPIO | 30-as párteszt eredménye |
|---|---|
| 6 → 7 | AUX2 |
| 6 → 0 | D3_c |
| 6 → 1 | D3_b |
| 6 → 20 | D2_e |
| 6 → 21 | D3_c |
| 7 → 6 | AUX1 |
| 7 → 0 | unit_degree |
| 7 → 1 | D1_dp |
| 7 → 20 | D2_d |
| 7 → 21 | none |
| 0 → 6 | D3_dp |
| 0 → 7 | AUX3 |
| 0 → 1 | D2_dp |
| 0 → 20 | D2_b |
| 0 → 21 | D1_e |
| 1 → 6 | D3_dp |
| 1 → 7 | D3_e |
| 1 → 0 | D3_f |
| 1 → 20 | D2_a |
| 1 → 21 | D1_b |
| 20 → 6 | D3_dp |
| 20 → 7 | unit_C |
| 20 → 0 | D2_g |
| 20 → 1 | D2_f |
| 20 → 21 | D1_a |
| 21 → 6 | D3_dp |
| 21 → 7 | D3_d |
| 21 → 0 | D1_c |
| 21 → 1 | D1_g |
| 21 → 20 | none |

Ez **előzetes irányított pártérkép**, nem végleges elektromos pinout. A 30-as mérésben 28 pár adott egyetlen megnevezett elemet, kettőnél nem világított semmi.

### Keresztellenőrzés a korábbi 42-es párteszttel

A 42-es firmware hét vezetéket vizsgált, ezért GPIO10 is része volt a páronkénti kombinációknak. A közös 30 irányított párból 25 esetben egyezett pontosan a 30-as teszt címkéje a 42-es teszt megfelelő sorával. Öt eltérés:
- GPIO6 → GPIO20: D2_e (30-as) vs D3_e (42-es)
- GPIO7 → GPIO6: AUX1 (30-as) vs AUX1;COOL (42-es)
- GPIO7 → GPIO21: none (30-as) vs unit_degree (42-es)
- GPIO1 → GPIO6: D3_dp (30-as) vs multiple;D3_dp (42-es)
- GPIO21 → GPIO20: none (30-as) vs D1_f (42-es)

A 25/30 egyezés hasznos megerősítés, de az öt eltérés és az eltérő GPIO10-kezelés miatt a pártérkép nem tekinthető hibátlannak.

### Egyszerű páronkénti szuperpozíciós próba

Ellenőriztem azt a hipotézist is, hogy a több aktív HIGH és LOW vonal eredménye egyszerűen az összes HIGH→LOW párteszt eredményének uniója. Minden 180-as és 210-es lépéshez kiszámítottam az aktív HIGH és LOW vonalak összes irányított párját, majd a 30-as pártérkép alapján előre jeleztem a világító elemeket.

| Összevetés | Pontos egyezés | A mért elemek mind szerepelnek az előrejelzésben |
|---|---:|---:|
| 180-as ötös teszt | 15 / 180 | 136 / 180 |
| 210-es négyes teszt | 51 / 210 | 169 / 210 |

Az eltérések egyik feltűnő példája a D1_f: a 30-as párteszt nem rendelte hozzá egyetlen párhoz sem, mégis 32-szer jelent meg a 180-as, és 24-szer a 210-es mérésben. A 30-as modell több olyan elemet is előre jelez, amely a több-GPIO-s mérésben nem jelent meg, például a unit_C-t. Ez azt mutatja, hogy a több vonal együttes meghajtása nem modellezhető egyszerűen az egyedi párok eredményeinek uniójaként.

### Következtetés a szegmenskiosztásról

- A 30-as párteszt alapján már van egy használható, irányított GPIO-pár → megfigyelt elem jelöltlista.
- A 42-es párteszt a közös párok 25 esetében megerősíti ezt, öt esetben viszont eltér.
- A 180-as és 210-es többvonalas mérések részben kompatibilisek a páronkénti modellel, de sok eltérést mutatnak; különösen a D1_f megjelenése igényel további magyarázatot.
- A 180/210 eredményekből ezért nem szabad önkényesen közvetlen GPIO→szegmens-hozzárendelést készíteni.
- A teljes bizonyossághoz az eredeti STC1000 kimeneteit elektromosan le kellene választani a kijelzőről, vagy igazolni kellene, hogy mind a hét kimenete valóban nagyimpedanciás. A felhasználó jelenlegi bekötése mellett ez a korlátozás fennáll.


## Karakterek és számjegyek megjeleníthetősége gyors GPIO-pár-váltogatással

### A vizsgált megjelenítési modell

A felhasználó célja nem pusztán az egyes GPIO-párok azonosítása, hanem annak eldöntése, hogy a párok gyors, ismétlődő váltogatásával egy teljes karakter rajzolható-e ki a LED-kijelzőn. A feltételezett módszer: egy pár rövid ideig egy szegmenst világít meg, majd a vezérlő a következő párra vált; megfelelően gyors ismétlés esetén a szem a szegmenseket egyidejűleg világítónak érzékelheti.

Ez csak akkor ad helyes karaktert, ha:
1. a karakter minden szükséges szegmenséhez van ismert, stabil GPIO-pár;
2. az adott pár csak a kívánt szegmenst kapcsolja, nem gyújt ki nem kívánt elemet;
3. a párok időzítése és ismétlési frekvenciája megfelelő;
4. a kijelző és az eredeti STC1000 csatlakoztatott kimenetei nem okoznak nem kívánt áramutakat.

A számjegyeknél a szabványos hét szegmens jelölését használtam: a felső vízszintes `a`, jobb felső `b`, jobb alsó `c`, alsó `d`, bal alsó `e`, bal felső `f`, középső `g`.

### A 30-as pártesztből rendelkezésre álló szegmensek

| Fizikai számjegy | A 30-as tesztben megtalált szegmensek | Hiányzó szegmensek |
|---|---|---|
| D1 – bal nagy | a, b, c, e, g | d, f |
| D2 – középső nagy | a, b, d, e, f, g | c |
| D3 – jobb kicsi | b, c, d, e, f | a, g |

D1_f külön eset: a 30-as pártesztben nem jelent meg, a korábbi 42-es tesztben viszont a GPIO21 → GPIO20 párnál megjelent. Ugyanez a pár a 30-as tesztben „none” lett. Ezért D1_f nem vehető biztosan használhatónak.

A párok a 30-as firmware sorrendje alapján:
- D1_a: GPIO20 → GPIO21
- D1_b: GPIO1 → GPIO21
- D1_c: GPIO21 → GPIO0
- D1_e: GPIO0 → GPIO21
- D1_g: GPIO21 → GPIO1
- D1_f: GPIO21 → GPIO20 (csak a 42-es mérésben; 30-asban none)
- D2_a: GPIO1 → GPIO20
- D2_b: GPIO0 → GPIO20
- D2_d: GPIO7 → GPIO20
- D2_e: GPIO6 → GPIO20 (a 42-es azonos párnál eltérő címke jelent meg, ezért vitatott)
- D2_f: GPIO20 → GPIO1
- D2_g: GPIO20 → GPIO0
- D3_b: GPIO6 → GPIO1
- D3_c: GPIO6 → GPIO0, továbbá GPIO6 → GPIO21 (mindkettő D3_c-ként lett feljegyezve)
- D3_d: GPIO21 → GPIO7
- D3_e: GPIO1 → GPIO7
- D3_f: GPIO1 → GPIO0

### Melyik számjegy rajzolható ki az egyes pozíciókban?

Szigorú feltételt alkalmaztam: minden előírt szegmenshez kell pár, és nem fogadok el hiányzó szegmenst vagy olyan párt, amelyik másik, nem kívánt elemet is bekapcsol.

| Számjegy | D1 – bal nagy | D2 – középső nagy | D3 – jobb kicsi |
|---|---|---|---|
| 0 | nem | nem | nem |
| 1 | igen | nem | igen |
| 2 | nem | igen | nem |
| 3 | nem | nem | nem |
| 4 | bizonytalan: D1_f kellene | nem | nem |
| 5 | nem | nem | nem |
| 6 | nem | nem | nem |
| 7 | igen | nem | nem |
| 8 | nem | nem | nem |
| 9 | nem | nem | nem |

A 4-es D1-en csak akkor lehetne megjeleníthető, ha a 42-es tesztben látott GPIO21 → GPIO20 valóban stabilan és kizárólag D1_f-et kapcsolja. Ezt a 30-as teszt nem erősítette meg.

A jelenlegi adatokból ezért a biztos számjegyek:
- D1: 1 és 7
- D2: 2
- D3: 1

Ez a pozíciónkénti korlátozás azt jelenti, hogy például a három számjegyes **121** és **721** elméletileg kirajzolható a most ismert szegmenskészlettel, amennyiben a páronkénti kapcsolás a gyors ismétlés közben is stabil marad. Ezek még nem hardveren kipróbált karakterek.

### Betűszerű karakterek

A hét szegmenses kijelzőn egyes betűk egyszerűsített alakban jeleníthetők meg. A D2 jelenlegi szegmenskészlete (a,b,d,e,f,g; c nélkül) elméletileg alkalmas lehet például:
- C: a,d,e,f
- E: a,d,e,f,g
- F: a,e,f,g
- L: d,e,f

Ezek logikai szegmensminták, nem igazolt, működő karakterek. A D1 és D3 pozíció szegmenshiányai miatt ugyanezek a betűk ott nem feltétlenül rajzolhatók ki.

### Téves felvillanás és a több-GPIO-s mérések tanulsága

A 180-as és 210-es mérések igazolják, hogy több aktív GPIO esetén a megfigyelt elemek nem mindig az egyedi páreredmények egyszerű unióját adják. Ezért a karaktereket nem szabad úgy összeállítani, hogy egyszerre több GPIO legyen HIGH/LOW egy kombinációban, és feltételezzük, hogy az egyedi pártesztek eredményei összeadódnak.

A jelenlegi, legkevésbé kockázatos logikai terv egy időben egyetlen irányított GPIO-pár meghajtása, a többi scan vonal Hi-Z állapotban tartásával, majd gyors továbblépés a karakter következő szegmensére. Ez azonban még csak tesztelendő vezérlési modell; a 30-as párteszt egyes párjai a 42-es teszttel eltértek, és az eredeti STC1000 hét vezetéke végig csatlakoztatva maradt.

### Frissítési frekvencia

A korábban mért körülbelül 4,011 ms-os eredeti kijelzőciklus nem bizonyítja, hogy egy-egy új GPIO-pár is biztonságosan és megfelelő fényerővel 4 ms-ig tartható. Ha egy karakter szegmenseit egymás után kapcsoljuk, a teljes karakterfrissítés ideje a szegmensek számával nő. Például 21 szegmensállapot 4 ms-os időtartammal 84 ms-os teljes ciklust jelentene, ami kb. 12 Hz, és látható villogást okozhat. 1 ms-os állapotidővel ugyanez 21 ms, kb. 48 Hz; 0,5 ms-mal 10,5 ms, kb. 95 Hz.

Ezek matematikai példák, nem ajánlott vagy igazolt meghajtási értékek. A rövid impulzusoknál a LED fényereje, az ESP32 GPIO-k terhelése, a kijelző áramkorlátozása és a csatlakoztatott eredeti vezérlő kimenetei miatt áram- és oszcilloszkópos ellenőrzés szükséges. A jelenlegi adatok alapján még nem állítható, hogy a teljes karakterfrissítés megfelelő fényerővel és villogásmentesen megvalósítható.

### Összegzés

A mostani mérésekből **elméleti karaktertábla előállítható**, de teljes, általánosan használható számjegykészlet nem. A szigorú, pozíciónkénti értékelés szerint D1-en 1 és 7, D2-n 2, D3-on 1 támogatott. A 121 és 721 ezért ígéretes kísérleti minták. A teljes 0–9 hőmérséklet-kijelzés jelenleg nem igazolható, mert a számjegyekhez szükséges szegmensek hiányoznak vagy bizonytalanok a pártérképen.

A következő döntő teszt nem újabb nagy kombinációs szkennelés, hanem egy rövid, alacsony kockázatú, egyetlen párt használó időzítési próba lenne, majd a 121 karakter szegmensenkénti gyors frissítésének vizsgálata – kizárólag akkor, ha a GPIO-párok meghajtásának áramterhelése biztonságosan ellenőrizhető.


## Módszertani korrekció – három számjegy együttes értékelése

A korábbi „Karakterek és számjegyek megjeleníthetősége” fejezet pozíciónként, külön-külön vizsgálta a D1, D2 és D3 számjegyeket, és túl szigorú feltételként kezelte, ha egy meghajtási pár a vizsgált számjegyen kívüli szegmenst is bekapcsolhat. Ez a háromjegyű kijelzés szempontjából hibás értékelési módszer; az ottani pozíciónkénti igen/nem táblázat és a belőle levont karakterkövetkeztetés ezért nem tekinthető véglegesnek.

A helyes vizsgálat a teljes háromjegyű célkarakterre vonatkozik:

1. A három számjegy kívánt szegmenseit egyetlen közös célhalmazba kell összevonni (D1 + D2 + D3, és szükség esetén a pontok/indikátorok).
2. Minden alkalmazni kívánt GPIO-párnál a mérésben megfigyelt összes bekapcsolt LED-et figyelembe kell venni.
3. Egy pár által bekapcsolt másik számjegyhez tartozó szegmens nem hiba, ha az a szegmens a teljes célkarakterben szintén kívánt.
4. Csak az a bekapcsolt LED számít nem kívánt mellékhatásnak, amely nincs benne a háromjegyű célhalmazban.
5. A teljes célhalmaz minden elemét le kell fedni a kiválasztott párok együttesével; a párok mellékhatásainak uniója pedig nem lépheti túl a célhalmazt.

Formálisan: ha a kívánt háromjegyű karakter szegmenskészlete T, és a kiválasztott GPIO-párok mért LED-halmazai P1...Pn, akkor a feltétel: (P1 ∪ ... ∪ Pn) = T. Tehát nem az a feltétel, hogy minden Pi csak egy adott számjegy szegmenseit tartalmazhatja, hanem az, hogy a teljes unió pontosan a kívánt háromjegyű mintázat legyen.

A 30-as pártesztben a legtöbb pár egyetlen elemet adott, ezért az ottani párok globális célhalmaz szerinti kombinálása újraszámolható. A 42-es teszt többes jelöléseit (például AUX1;COOL és multiple;D3_dp) külön bizonytalanságként kell kezelni, nem szabad őket önkényesen egyetlen LED-re egyszerűsíteni. A 30-as és 42-es teszt eltérései, valamint az eredeti STC1000 csatlakoztatott kimenetei miatt az eredmény továbbra is előzetes.

**Javítás:** a korábbi, számjegyenkénti szigorú kizárásból levont következtetéseket vissza kell vonni. A háromjegyű karakterek tényleges megvalósíthatóságát a fenti teljes-halmaz egyenlőséggel kell újraértékelni. Ez az elemzés még nem történt meg, ezért jelenleg nem állítunk új, biztosan megjeleníthető háromjegyű számot.


## Újraértékelés – a három számjegy globális szegmenshalmaza (2026-12-02)

Ez a fejezet felülírja a korábbi, számjegyenként külön végzett igen/nem értékelést. A három számjegyet egyetlen kijelzőképként kell kezelni: a kiválasztott GPIO-párok által bekapcsolt LED-ek unióját kell összevetni a D1, D2 és D3 kívánt szegmenseinek közös célhalmazával.

### Számítási módszer

A 30 lépéses párteszt 28 nem üres eredményét használtam. Mindegyik ilyen sor egyetlen LED-címkét tartalmaz; a két üres páreredmény nem ad hozzá szegmenst. Minden lehetséges 000–999 számjegy-hármashoz összeállítottam a szabványos hét-szegmenses kódokból a teljes célhalmazt, majd ellenőriztem, hogy a mért párok eredményeinek uniója pontosan ezt adhatja-e.

A globális ellenőrzés feltétele:
- a célhalmaz minden eleme legyen lefedve;
- a kiválasztott párok uniójában ne legyen a célhalmazon kívüli LED;
- egy másik számjegy szegmensének bekapcsolása önmagában nem hiba, ha az a szegmens a teljes háromjegyű célhalmaz része.

Fontos adathatár: a 30-as pártesztben nem volt olyan sor, amely több LED-et sorolt volna fel, ezért a mérés nem tartalmazott bizonyított, másik számjegyre átterjedő több-LED-es párhatást. A 42-es tesztben szereplő `multiple` jelölések nem nevezik meg az összes érintett LED-et, így azokból pontos halmazt nem lehet képezni.

### A 30-as párteszt szerinti eredmény

A teljes 000–999 tartományban a 30-as mérésből ismert, pozíciónként címkézett szegmensek mellett két háromjegyű célminta fedhető le pontosan:

| Szám | D1 cél | D2 cél | D3 cél | Eredmény |
|---|---|---|---|---|
| **121** | b,c | a,b,d,e,g | b,c | lefedhető |
| **721** | a,b,c | a,b,d,e,g | b,c | lefedhető |

A 30-as mérés szerinti szükséges irányított párok:

| Kijelzőelem | HIGH → LOW GPIO |
|---|---|
| D1_a | 20 → 21 |
| D1_b | 1 → 21 |
| D1_c | 21 → 0 |
| D2_a | 1 → 20 |
| D2_b | 0 → 20 |
| D2_d | 7 → 20 |
| D2_e | 6 → 20 |
| D2_g | 20 → 0 |
| D3_b | 6 → 1 |
| D3_c | 6 → 0 **vagy** 6 → 21 |

A 121-hez a D1_b, D1_c, D2_a, D2_b, D2_d, D2_e, D2_g, D3_b és a D3_c-hez választott két pár egyikét kell időben egymás után meghajtani. A 721 ugyanezeket igényli, plusz D1_a párját.

A 30-as mérés címkéi alapján ezek uniója pontosan a kívánt szegmenskészlet; nem adódik hozzá más, nem kívánt LED. Ez a logikai unió-ellenőrzés, nem hardveres, gyors multiplexelési próba.

### Bizonytalanság a 42-es párteszt alapján

A 30-as tesztben D2_e-ként feljegyzett GPIO6 → GPIO20 pár a 42-es teszt megfelelő összevetésében D3_e-ként jelent meg. Ez nem egyezik a 30-as térképpel. Mivel a 2-es számjegy D2 pozícióban igényli az e szegmenst, a 121 és 721 csak a 30-as mérés szerinti D2_e hozzárendelés elfogadásával állítható elő.

Ha a D2_e hozzárendelést nem fogadjuk el stabilnak, akkor a jelenlegi adatokból **egyik háromjegyű szám sem igazolt teljesen**. A 42-es teszt további többes jelölései sem teszik lehetővé a pontos globális unió újraszámolását.

### Következtetés

- A korábbi karaktervizsgálat hibás módszertani feltételét elhagytuk: nem számjegyenként kell kizárni a másik pozíció szegmenseit, hanem a teljes kijelzőképet kell összevetni.
- A 30-as párteszt alapján a két lehetséges teljes minta **121 és 721**.
- A két eredmény közös, kritikus függősége a vitatott D2_e / GPIO6 → GPIO20 pár.
- A jelenlegi mérési adatok nem tartalmaznak elegendő részletet a több LED-et egyszerre felgyújtó egyedi párok pontos modellezéséhez. Ehhez a páronkénti mérésnél minden egyidejűleg világító szegmenst külön rögzíteni kellene.
- A 121 és 721 ezért a 30-as mérésből számított jelölt, nem megerősített kijelzési mód. A gyors multiplexelés, fényerő, villogásmentesség és elektromos biztonság továbbra sincs hardveren igazolva.


## Aktuális állapot – háromjegyű kombinációk (2026-12-02)

A legutóbbi globális célhalmaz-vizsgálat alapján a 30 lépéses párteszt adataiból a teljes 000–999 tartományban két pontosan lefedhető háromjegyű kombináció adódott:

- **121** – D1: b,c; D2: a,b,d,e,g; D3: b,c.
- **721** – D1: a,b,c; D2: a,b,d,e,g; D3: b,c.

A két jelölt a teljes háromjegyű LED-halmazra számított eredmény: a kiválasztott párok LED-uniója pontosan a célhalmaz. Nem számjegyenkénti elszigetelt értékelésről van szó.

**Kritikus bizonytalanság:** mindkét kombinációhoz szükséges a GPIO6 → GPIO20 pár D2_e-ként való értelmezése. A 30-as párteszt ezt D2_e-ként, a 42-es teszt D3_e-ként rögzítette. Ha a D2_e hozzárendelés nem stabil, akkor jelenleg egyetlen teljes háromjegyű kombináció sem tekinthető igazoltnak.

Ezért az aktuális válasz: **121 és 721 a két számított jelölt; más háromjegyű kombinációt a jelenlegi 30-as párteszt alapján nem találtunk.** Ezek még nem hardveren igazolt, gyorsan multiplexelt kijelzések. A következő döntő lépés a GPIO6 → GPIO20 pár célzott újramérése, majd a 121/721 rövid, biztonságosan áramkorlátozott kijelzési próbája.


## Módszertani újragondolás – miért túl szűk a 121/721 eredmény? (2026-12-02)

A felhasználó jogosan jelezte, hogy az eredeti STC1000-nek a teljes számtartományt kell kijeleznie, ezért a kizárólag két háromjegyű kombinációt adó jelenlegi elemzés valószínűleg nem írja le az eredeti meghajtási módszert. A felhasználó a mérési adatok rögzítésének körülbelül 90%-os megbízhatóságát becsüli; a szűk eredményt ezért nem szabad néhány elgépelésre vagy adatbeviteli hibára visszavezetni.

A 121/721 eredmény korlátozott modellből származik: a 30 lépéses tesztben külön-külön meghajtott, egy HIGH és egy LOW GPIO-pár egyedi címkéit kezeli elemi LED-halmazként, majd ezek unióját keresi. Ez csak azt mutatja meg, hogy ezzel a kétvonalas, páronkénti modelllel milyen teljes célképek fedhetők le. **Nem bizonyítja, hogy az eredeti STC1000 is kizárólag ilyen kétvonalas állapotokat használ.**

A több-GPIO-s mérésekben sok állapot egyszerre több LED-et kapcsolt be (a 180-as tesztben 170 több elemes rekord, a 210-esben 180 több elemes rekord). Ez arra utal, hogy a több vonal együttes meghajtásának külön viselkedése van. Az eredeti vezérlő használhat olyan egyidejű HIGH/LOW mintákat, amelyek egyetlen két-GPIO-s mérésből nem vezethetők le. A több-GPIO-s eredmények eddigi páronkénti unió-ellenőrzése is gyenge pontos egyezést adott, tehát a kétvonalas modell nem elegendő.

Következő elemzésként nem szabad a 121/721 jelölteket a kijelző képességeinek felső határaként kezelni. A 60/210/180 állapotok teljes, egyidejű LED-listáit kell a hozzájuk tartozó GPIO-állapotokkal együtt vizsgálni, és meg kell keresni, hogy a teljes célkarakter-halmazok előállíthatók-e egy vagy több ilyen többvonalas állapot, illetve időbeli multiplexelés kombinációjából. Ehhez a CSV-k minden rekordjában a teljes LED-lista szükséges; a hiányos vagy üres rekordokat bizonytalanként kell kezelni, nem automatikusan none-ként.

További lehetséges magyarázat, hogy az eredeti vezérlő időben váltogatja a meghajtási állapotokat, és a kijelzőn látott karakterek nem egyetlen statikus GPIO-állapothoz tartoznak. A korábbi, körülbelül 4,011 ms-os kijelzőciklus is összhangban lehet multiplexeléssel, de önmagában nem határozza meg a topológiát vagy a polaritást.

**Aktuális következtetés:** a 121 és 721 kizárólag a 30-as pártesztből származó kétvonalas modell jelöltjei. Nem helyes ezekből arra következtetni, hogy a kijelző csak ezt a két számot képes megjeleníteni. A következő lépés a több-GPIO-s CSV-k újraelemzése az egyidejű LED-halmazok és a GPIO-állapotok teljes összerendelésével, nem pedig további kézi adatbeviteli hibák feltételezése.


## Teljes állapotú újraelemzés – 60 / 210 / 180 mérés (2026-12-02)

A 60, 210 és 180 soros CSV-ket újra feldolgoztam, és a firmware-kód lépéssorrendjéhez rendeltem. A 60-as teszt 20 három-GPIO-csoportot futtat, csoportonként három polaritással (egy HIGH, kettő LOW; a többi scan GPIO Hi-Z). A 210-es teszt 15 négyes csoportot futtat 14 vegyes HIGH/LOW maszkkal, két Hi-Z vonallal. A 180-as teszt hat ötös csoportot futtat 30 vegyes maszkkal, egy Hi-Z vonallal. GPIO10/CH5 mindhárom firmware-ben fix LOW.

### CSV státuszok

| Teszt | Egy elem | Több elem | Explicit none | Üres/unknown |
|---|---:|---:|---:|---:|
| 60-as | 27 | 27 | 6 | 0 |
| 210-es | 24 | 180 | 0 | 6 (85, 112, 113, 126, 127, 140) |
| 180-as | 8 | 170 | 0 | 2 (31, 60) |

Az üres mezőket unknownként kezeltem, nem none-ként.

### Teljes háromjegyű célképek

A szabványos 0–9 hét-szegmenses mintákból az összes 000–999 kombinációt megvizsgáltam. A mért rekordok teljes, egyidejű LED-listáját használtam; nem bontottam őket GPIO-párokra. A tiszta számjegy-kombinációk kereséséhez csak olyan mért állapotot engedtem felhasználni, amelynek minden feljegyzett LED-je D1/D2/D3 valamelyik a–g szegmense; AUX, pont, fokjel vagy más extra LED esetén az állapotot kizártam.

A három CSV együtteséből **pontosan három** teljes háromjegyű célhalmaz állítható elő tiszta mért állapotok uniójával:

| Jelölt | D1 | D2 | D3 | Minimális állapotok száma |
|---|---|---|---|---:|
| **121** | b,c | a,b,d,e,g | b,c | 5 |
| **421** | b,c,f,g | a,b,d,e,g | b,c | 6 |
| **721** | a,b,c | a,b,d,e,g | b,c | 5 |

Példa minimális lefedésre:
- 121: 210-es lépések 125 (D1_c;D2_g), 21 (D2_b;D2_d), 99 (D3_b;D3_c), 129 (D1_b;D2_a), és 60-as lépés 28 (D2_e).
- 421: a 121 lefedése plusz 210-es lépés 135 (D1_f;D1_g).
- 721: 180-as lépések 165 (D2_a;D2_b;D2_d), 75 (D1_a;D1_b), 210-es lépések 125 (D1_c;D2_g), 99 (D3_b;D3_c), és 60-as lépés 28 (D2_e).

A 421 az új jelölt: a D1 f és g szegmenseit együtt adó négy-GPIO-s állapot teszi lehetővé, amely a korábbi két-GPIO-s páros modellben nem szerepelt.

### Értelmezési korlát

A fenti minimum azt mutatja, hány mért, tiszta LED-halmaz uniója adja pontosan a cél szegmenskészletét. Ez **nem** bizonyítja, hogy az eredeti STC1000 ezeket a fázisokat használta, vagy hogy a karakter már hardveren megjelent. A 60-as mérésben 27 két-LED-es rekord volt; a 210-esben 180 több-LED-es, a 180-asban 170 több-LED-es rekord. Ezért a teljes állapotokat kell elemezni, nem az egyedi párok egyszerű unióját.

Az eredeti STC1000 hét GPIO-vezetéke mindhárom mérés alatt csatlakoztatva maradt, így ezek a jelenlegi összekötött rendszer megfigyelései, nem a leválasztott kijelző bizonyított pinoutja. A 4,011 ms-os korábbi ciklusadatot ebben a körben nem ellenőriztem vissza nyers hullámforma-fájlból, ezért nem használtam a számításhoz.

A CSV-k: [60](measurements/2026-12-02_triple_scan_60.csv), [210](measurements/2026-12-02_four_gpio_210.csv), [180](measurements/2026-12-02_five_gpio_180.csv).

**Összegzés:** a teljes állapotú, globális háromjegyű újraelemzés eredménye **121, 421 és 721**. Ezek számított, időben kombinálható mért LED-halmazokból álló jelöltek, nem biztonságosan meghajtott, hardveren igazolt számok.


## Teljes háromjegyű célhalmaz – újraszámítás az összes mérés bevonásával (2026-12-02)

Ez a fejezet pontosítja és kibővíti az előző, kizárólag a 30-as pártesztre épülő globális vizsgálatot. A felhasználó által jelzett szempont szerint egyetlen teljes kijelzőképet vizsgálunk: a három számjegy kívánt szegmensei közös célhalmazt alkotnak, és egy mért GPIO-állapot több, akár különböző számjegyekhez tartozó LED-et is bekapcsolhat. Ez nem hiba, ha mindegyik bekapcsolt LED része a teljes célképnek.

### Számítás

A négy releváns nyers CSV-t együtt dolgoztam fel:
- 30-as két-GPIO-s párteszt
- 60-as három-GPIO-s teszt
- 210-es négy-GPIO-s teszt
- 180-as öt-GPIO-s teszt

A 000–999 tartomány minden számához elkészítettem a D1, D2 és D3 szabványos hétszegmenses célhalmazát. Ezután a CSV-kben szereplő megfigyelt állapotokból olyan részhalmazt kerestem, amelynek LED-listái egyesítve pontosan a célhalmazt adják:
- a célhalmaz minden szegmensét le kell fedni;
- egy kiválasztott állapot sem kapcsolhat be a célhalmazon kívüli, rögzített LED-et;
- egy állapot több számjegy szegmenseit is tartalmazhatja, és ezeket együtt értékeljük;
- az AUX, pont és egységjelzéseket tartalmazó állapot nem használható fel egy pont nélküli, csak számjegyekből álló célképhez, mert azok nem kívánt extra világítások lennének;
- az üres és a „multiple” jelölésű eredményeket nem alakítottam át kitalált LED-listává.

A négy CSV-ből összesen 203 olyan megfigyelt állapot maradt, amelynek minden rögzített eleme a három számjegy valamelyik szegmense volt. A 210-es és 180-as több-GPIO-s állapotokat is bevontam, nem csak az egyedi páreredményeket.

### Eredmény

A teljes 000–999 tartományban **három** háromjegyű célhalmaz fedhető le pontosan a rendelkezésre álló, név szerint rögzített szegmens-eredményekből:

| Szám | D1 | D2 | D3 | Megjegyzés |
|---|---|---|---|---|
| **121** | b,c | a,b,d,e,g | b,c | kizárólag a 30-as párteszt elemi eredményeiből lefedhető |
| **421** | b,c,f,g | a,b,d,e,g | b,c | D1_f-hez a 60-as teszt 30. lépésének eredménye szükséges |
| **721** | a,b,c | a,b,d,e,g | b,c | kizárólag a 30-as párteszt elemi eredményeiből lefedhető |

A 121-hez használt pártesztlépések: 2, 3, 4, 9, 14, 19, 20, 23, 28. Ezek megfigyelt LED-jeinek uniója pontosan a 121 szegmensképe.

**Közös bizonytalanság:** mindhárom jelölt igényli a D2_e szegmenst, amelyet a 30-as párteszt a 4. lépésben (GPIO6 → GPIO20) rögzített. A 42-es párteszt ugyanennek a párnak az eredményét eltérően címkézte, ezért a 121, 421 és 721 is csak akkor érvényes jelölt, ha a D2_e hozzárendelés helyes. Ez a bizonytalanság nem szűnik meg attól, hogy a teljes háromjegyű célhalmazt együtt vizsgáljuk.

A 721-hez ugyanezek mellett a 30-as párteszt 25. lépése (D1_a) is szükséges: 2, 3, 4, 9, 14, 19, 20, 23, 25, 28. Az unió pontosan a 721 szegmensképe.

A 421-hez a fenti közös szegmenseken túl D1_f és D1_g szükséges. D1_g a 30-as párteszt 29. lépésében, D1_f pedig a 60-as három-GPIO-s teszt 30. lépésében jelent meg. A 42-es párteszt 42. lépése szintén D1_f-et rögzített, de az a korábbi, GPIO10-et is használó tesztből származik. Ezért a 421 lehetséges, de a D1_f meghajtási módja külön megerősítendő.

### Miért fontos ez a korábbi vizsgálathoz képest?

A vizsgálat nem tekintette hibának, ha egy kiválasztott GPIO-állapot több számjegy szegmenseit kapcsolja be. A több-LED-es 60/210/180 mérések is részei voltak a keresésnek. A cél az volt, hogy a kiválasztott állapotok teljes LED-uniója egyezzen a teljes háromjegyű célképpel, ne pedig az, hogy minden állapot csak egy számjegyet érintsen.

A 210-es és 180-as több-GPIO-s állapotok bevonása nem adott további, negyedik vagy további háromjegyű számot. A teljes mért szegmenskészletből továbbra is hiányzik:
- D1_d
- D2_c
- D3_a és D3_g

Ezek hiánya korlátozza a 0–9 számjegyekből összeállítható háromjegyű kombinációkat. A D1_f viszont a 60-as, 42-es, 210-es és 180-as mérésekben megjelent, így a korábbi, csak 30-as pártesztből származó D1-f hiány már nem tartható fenn.

### Korlátok

Ez számítógépes halmazfedési vizsgálat a kézzel rögzített LED-megfigyelésekből; nem bizonyítja, hogy a kiválasztott állapotok időbeli váltogatása megfelelő fényerővel, villogásmentesen és biztonságosan működik. A mérések alatt az eredeti STC1000 hét jelvezetéke továbbra is csatlakoztatva maradt. A rögzítési hibák és a mérési topológia bizonytalansága miatt a három eredmény jelölt, nem hardveren igazolt kijelzési mód.

**Aktuális összegzés:** a teljes háromjegyű célhalmazra, a 30/60/210/180 mérési eredményeket együtt kezelve a jelöltek **121, 421 és 721**. A 421 a D1_f miatt bizonytalanabb; a 121 és 721 a 30-as párteszt egyedi eredményeiből adódik.


## Meghajtási elv – munkahipotézis (2026-12-02)

A 60/210/180 állapotmérések és a korábbi körülbelül 4,011 ms-os ciklusadat alapján a legvalószínűbb magyarázat, hogy az eredeti STC1000 a 7 kijelzővezetéket többvonalas, időben multiplexelt LED-hálózatként hajtja, nem pedig hét független szegmensvezetékként vagy kizárólag két GPIO egyidejű aktív meghajtásával.

Valószínű működés: a kontroller rövid meghajtási fázisokban több vonalat állít HIGH/LOW/Hi-Z állapotba; az egyes LED-ek az adott vonalpár közötti polaritásra és áramútra reagálnak. A különböző fázisok gyors ismétlése adja az emberi szem számára folyamatos kijelzést. A hét vezeték lehet sor- és oszlopfunkciót vegyítő, nem szabványos vagy többfázisú LED-mátrix, esetleg közös visszavezető/engedélyező vonallal.

GPIO10/CH5 végig LOW megfigyelése összeegyeztethető azzal, hogy ez egy állandó enable, közös referencia vagy más fix szerepű vezeték, de a jelenlegi adatok ezt nem bizonyítják. A fix LOW további tesztelés nélkül csak munkahipotézis.

A több-GPIO-s mérésekben gyakori több LED egyidejű felvillanása és a Hi-Z vonal cseréjének sokszor változatlan eredménye arra utal, hogy a kimeneti állapotok a hálózat teljes pillanatnyi elektromos állapotától függnek; ezért nem helyes őket egyszerű HIGH→LOW párokra bontani.

**Bizonytalanság:** mind a hét eredeti STC1000 GPIO továbbra is a kijelzőre volt kötve a mérések során. Ezért a mért jelenségek az összekapcsolt eredeti vezérlő és ESP32 tesztáramkör közös viselkedései lehetnek. A topológia, a fázissorrend és a 4,011 ms ciklus pontos jelentése külön, leválasztott vagy nagy impedanciájú hullámforma-méréssel még igazolandó.

A legjobb következő mérés nem újabb véletlenszerű kombinációs teszt, hanem az eredeti kontroller hét vonalának egy teljes kijelzőcikluson át történő egyidejű rögzítése (logic analyzer/oszcilloszkóp), a fázisok és a LED-ek tényleges bekapcsolási időablakainak összevetésével.


## Lehetőségek és vizsgálati határ – 2026-12-02

A felhasználóval áttekintettük, hogy a jelenlegi vizsgálati lehetőségek kimerültek-e. **A statikus GPIO-kombinációs tesztekből jelenleg elég adat gyűlt össze; ugyanennek a módszernek a további bővítése várhatóan kevés új információt ad.** Ez nem jelenti azt, hogy az STC1000 kijelző meghajtásának visszafejtése elvileg lehetetlen vagy minden módszer kimerült.

A következő módszerek maradnak elvileg:

1. Az eredeti kontroller hét kijelzővezetékének egyidejű, időbeli rögzítése logic analyzerrel vagy oszcilloszkóppal, hogy a multiplex fázisok, polaritások és időzítések közvetlenül láthatók legyenek.
2. A kijelző és az eredeti vezérlő kimeneteinek elektromos szétválasztása, vagy annak igazolása, hogy a vezérlő kimenetei valóban nagyimpedanciásak. A jelenlegi összeállításban a hét vezeték végig összekötve maradt, ezért a mérések nem izolált kijelzőt írnak le.
3. Az egyes LED-ek polaritásának és áramútjának célzott ellenőrzése áramkorlátozott diódateszttel vagy megfelelő mérőeszközzel, ha hozzáférhető a kijelzőcsatlakozó és biztonságosan elvégezhető.
4. A jelenlegi CSV-k és firmware-lépéssorrendek további számítógépes elemzése, különösen a teljes GPIO-maszkok, ismétlődő/azonos eredmények és a lehetséges időbeli állapotcsoportok vizsgálata. Ez új hardver nélkül is végezhető, de önmagában nem oldja fel a mérési topológia bizonytalanságát.

Ha nincs lehetőség a hét vonal leválasztására, hullámformájának rögzítésére vagy más független elektromos mérésre, akkor **a jelenlegi adatokból a pontos eredeti meghajtási algoritmus és teljes kijelzőtérkép nem állapítható meg megbízhatóan**. Ilyenkor helyes megállni, és az eredményt részleges visszafejtésként dokumentálni, nem pedig további statikus próbákkal bizonyosságot színlelni.

A már megszerzett eredmény továbbra is használható: 522 rögzített tesztállapot, a GPIO-párok előzetes térképe, a többvonalas mérések és a 121/421/721 számított háromjegyű célképek. Ezek azonban nem hardveren igazolt, eredeti STC1000-meghajtási fázisok.


## Új hipotézis: aktív kijelzőmodul / kommunikációs busz (2026-12-02)

A felhasználó felvetette, hogy a kijelző nem feltétlenül passzív LED-hálózat: elképzelhető, hogy a modulba vezérlőchip van integrálva, és az eredeti STC1000 kontroller kommunikál vele. Ez új, vizsgálandó hipotézis; a korábbi elemzések nem zárták ki.

Lehetséges jelek egy hétvezetékes modulon: órajel, adat, kétirányú adat, chip-select/enable, reset, illetve olyan vezeték, amelyen a modul rövid visszajelző impulzusokat ad. A CH5/GPIO10 korábbi „végig LOW” megfigyelése csak akkor zárja ki a kommunikációt, ha a mérés időfelbontása és a triggerelése alkalmas volt rövid impulzusok észlelésére. Nanosekundumos vagy nagyon rövid impulzusok lassú mintavételezés mellett valóban kimaradhatnak; ezt azonban jelenleg nem támasztja alá konkrét hullámforma.

A dedikált VCC/GND hiánya ellenérv egy hagyományos, külön táplált driverchip ellen, de nem végleges kizárás. Elméletileg lehetséges jelvezetékeken keresztüli, korlátozott/parazita tápellátás vagy rejtett közös referencia, viszont ez csak mérésből igazolható. A jelvezetékeken keresztüli tápellátás visszatáplálhat az eredeti kontroller vagy az ESP32 védődiódáin át, ezért ismeretlen protokollt nem szabad aktív GPIO-meghajtással találgatni.

### Javasolt vizsgálat, ha rendelkezésre áll megfelelő eszköz

1. Az eredeti STC1000 működése közben a hét vezetéket egyszerre rögzíteni kell, nagy mintavételi sebességgel és megfelelő sávszélességű oszcilloszkóppal vagy logic analyzerrel. A rövid CH5 események kereséséhez triggerelés és időalap finomítása szükséges.
2. Minden vonalon meg kell vizsgálni, hogy a jel csak egyirányú-e, vagy a kontroller meghajtása után a vonal rövid időre elengedett, majd a modul válaszol rajta. Ez lehetséges kétirányú buszra utalhat.
3. Az adatvonalak időzítését egymáshoz kell viszonyítani: van-e állandó órajel, adatváltozás órajelhez képest, keretkezdet, ismétlődő bitcsoport vagy a kijelzett számhoz kötött csomag.
4. A mérést nagy impedanciájú, kis kapacitású mérőfejjel kell végezni. Ne kössünk újabb tápot a vonalakra, ne hajtsuk őket az ESP32-vel, és ne feltételezzünk I2C/SPI/UART protokollt, amíg a hullámforma nem támasztja alá.

A jelenlegi 522 statikus tesztállapot nem alkalmas a kommunikációs protokoll kizárására vagy igazolására, mert nem rögzítettük nagy időfelbontással az eredeti kontroller és a kijelző közötti mind a hét jel egyidejű, kétirányú hullámformáját. A chip/busz hipotézis ezért nyitott, de még nincs rá közvetlen bizonyíték.


## CSV-időbélyegek ellenőrzése – órajel/busz nyomai (2026-12-02)

A felhasználó kérdésére ellenőriztem az öt archivált mérési CSV mezőit és tartalmát. A 42-es párteszt, 30-as párteszt és 60-as hármas teszt CSV-je csak a lépésszámot és a rögzített LED-eredményt tartalmazza; ezekben nincs időbélyeg vagy GPIO-jel mintavételezési adat. A 210-es négy-GPIO-s és 180-as öt-GPIO-s CSV-ben szerepel `updated_at` mező, de ez a mérési eredmény rögzítésének időpontja (ISO dátum/idő), nem a kijelzővezetékek elektromos élének vagy órajelének időzítése.

**Következtetés:** az archivált CSV-kből nem azonosítható órajel, bitperiódus, kommunikációs keret vagy visszirányú adatimpulzus. Az időbélyegek legfeljebb azt mutatják, mikor mentették az egyes lépésekhez tartozó megfigyeléseket. A busz/chip hipotézis sem igazolható, sem kizárható ezekből a CSV-kből. Ehhez az eredeti STC1000 hét jelvezetékének egyidejű, nagy időfelbontású hullámformarögzítése szükséges.


## Korai hétvezetékes hullámforma-felvételek elemzése – analysis/phase-diff-diagnostics (2026-12-02)

A felhasználó által megadott GitHub-ág (analysis/phase-diff-diagnostics) 11 nyers felvételét, a STC1000_REVERSE_ENGINEERING.md dokumentumot és a stc1000_decoder.py elemzőt áttekintettem.

### Mért adatok
- Mind a 11 CSV 24 576 mintát tartalmaz; oszlopok: Sample, Time_us, CH1–CH7.
- A mintaköz 50 µs, a felvétel hossza kb. 1 228 750 µs (1,229 s).
- A dekóder autokorrelációval és fázisra hajtogatással mind a 11 felvételben kb. 4 011 µs-os periodikus komponenst talált, 249,26–249,33 Hz frekvenciával.
- A 80 fázisrekeszben mért átlagos leggyakoribb állapotarány 84,8–88,5%.
- A CH5 mind a 11 felvételben végig LOW.
- Gyakori állapotmaszkok például: 0x2F (CH1,2,3,4,6 HIGH), 0x40 (CH7 HIGH), 0x20 (CH6 HIGH), 0x08 (CH4 HIGH), 0x04 (CH3 HIGH), 0x60 (CH6+CH7 HIGH), 0x22 (CH2+CH6 HIGH), 0x03 (CH1+CH2 HIGH).

### Értelmezés
A stabil, kb. 4,011 ms-onként ismétlődő hétbites állapotsorozat erős bizonyíték arra, hogy az eredeti kontroller periodikusan, fázisokra bontva vezérli a hét vezetéket. Ez összhangban van egy multiplexelt kijelzőmeghajtással vagy egy periodikusan ismételt vezérlési protokollal. Önmagában azonban nem bizonyít soros adatbuszt vagy külön kijelzővezérlő IC-t. A CSV-kben nem azonosítható egyértelmű, bitóraként működő, sok gyors és szabályos élből álló órajel, adatkeret, start/stop bit vagy visszirányú válasz.

Fontos korlát: az 50 µs-os mintavétel 20 kS/s mintavételi frekvenciát jelent. Ez a több tíz vagy száz mikroszekundumos fázisokat jól láthatóvá teszi, de a nanosekundumos, illetve néhány mikroszekundumos impulzusokat nem képes megbízhatóan feltárni. A CH5 állandó LOW értéke ezért csak a mintavételezett adatokra érvényes; rövid impulzusok hiányát nem bizonyítja.

A jelenlegi legjobb munkahipotézis: a felvételek egy kb. 249 Hz-es ismétlődő kijelzővezérlési ciklust mutatnak. A mintázat inkább fázisokra osztott, párhuzamos/multiplexelt meghajtással is magyarázható; a busz/protokoll lehetősége nyitva marad, de nincs rá közvetlen bizonyíték. A következő döntő mérés a hét vonal egyidejű, jóval nagyobb mintavételi sebességű rögzítése, lehetőleg a kontroller GPIO-irányának (kimenet HIGH/LOW vagy Hi-Z) megfigyelésével is.

Forráság: https://github.com/kohalmi666/teszt/tree/analysis/phase-diff-diagnostics


## Elemzési keret – kizárólag a meglévő adatokból (2026-12-02)

A felhasználó pontosította, hogy további hardvermérés, új eszköz vagy a vezetékek leválasztása nem lehetséges; a visszafejtést kizárólag a már rendelkezésre álló adatokból kell elvégezni. Ennek megfelelően a további elemzés nem támaszkodhat új mérési feltételekre, és nem kezelheti a további oszcilloszkópos/logic analyzeres felvételt szükséges következő lépésként.

A meglévő adatokból elvégzendő elemzések:
1. A 11 korai, 7 csatornás nyers felvétel teljes mintasorozatának összevetése: ismétlődő fázissorrend, állapotmaszkok, csatornák közötti együttmozgás, élpozíciók és a cikluson belüli stabil/átmeneti szakaszok.
2. Az egyes felvételek közötti különbségek összevetése, különösen a kijelzett érték/üzemállapot változásával együtt változó csatornák azonosítása, ha a felvételek metaadata ezt lehetővé teszi.
3. A 30/42 páros és 60/210/180 kombinációs tesztek eredményeinek közös elemzése, de a mérési topológia korlátját minden következtetésnél figyelembe véve.
4. A 4,011 ms-os periodicitás és a statikus kombinációs eredmények összekapcsolása: megvizsgálni, hogy a nyers állapotsorozat magyarázható-e egyszerű multiplexelt LED-mátrixként, vagy inkább adat/órajel/engedélyezés jellegű mintázatot mutat.
5. A következtetések bizonyossági szintjének szétválasztása: közvetlenül mért tény, adatokkal erősen támogatott modell, illetve több lehetséges magyarázat közül még el nem dönthető hipotézis.

A meglévő 50 µs-os mintaköz korlátját továbbra is figyelembe kell venni: az adatokból nem lehet kizárni a mintavételnél rövidebb impulzusokat. Ugyanakkor a rövid impulzusok puszta lehetőségét nem szabad bizonyítékként kezelni. A további válaszokban a meglévő adatokból levonható legerősebb pozitív következtetést kell keresni, nem pedig automatikusan új mérésre hivatkozni.


## A 11 nyers hullámforma időbeli állapotszerkezetének részletes vizsgálata (2026-12-02)

A 11 CSV-felvétel nyers mintáit ismételten feldolgoztuk, nem csak a korábban számolt periódus- és profilhasonlósági mutatókat vettük át.

### Megfigyelt időbeli szerkezet

- Mind a 11 felvétel 24 576 mintát tartalmaz, 50 µs-os mintaközzel; a teljes rögzítési idő kb. 1,229 s.
- A felvételekben 27–36 különböző 7 bites állapotmaszk fordul elő.
- A CH5 bit mind a 11 felvételben végig 0.
- A mintasorozatban sok rövid, 50–150 µs-os állapotfutam van, de hosszabb, több száz mikroszekundumos állapotblokkok és nullás szakaszok is előfordulnak. A mintavétel miatt a rövidebb, 50 µs-nál rövidebb impulzusok nem láthatók.
- A 4 011 µs körüli periódusra hajtogatott profil nem egyetlen folyamatos órajel- vagy adatbit-sorozatot mutat, hanem különböző hosszúságú, meghatározott fázisokban ismétlődő állapotblokkokat.

### Konkrét fázisprofil – 21,9 °C-os felvétel

A 4 011,2 µs-os ciklus 80 darab, egyenként kb. 50,14 µs-os fázisrekeszre bontásakor a leggyakoribb állapotok például:

| Ciklusfázis-rekesz | Leggyakoribb maszk | Jelentés |
|---:|---|---|
| 0–1 | `0x2F` | CH1, CH2, CH3, CH4, CH6 HIGH |
| 2–3 | `0x00` | mind a hét csatorna LOW |
| 4–6 | `0x40` | csak CH7 HIGH |
| 7–8 | `0x2F` | CH1, CH2, CH3, CH4, CH6 HIGH |
| 12–13 | `0x04` | csak CH3 HIGH |
| 14–16 | `0x20` | csak CH6 HIGH |
| 27–31 | `0x04` | csak CH3 HIGH |
| 37–38 | `0x60` | CH6 és CH7 HIGH |
| 42–46 | `0x08` | csak CH4 HIGH |
| 52–53 | `0x22` | CH2 és CH6 HIGH |
| 64–66 | `0x02` | csak CH2 HIGH |
| 69–73 | `0x2F` | CH1, CH2, CH3, CH4, CH6 HIGH |
| 77–78 | `0x40` | csak CH7 HIGH |

A felsorolás a 80 rekesz teljes profiljának kiemelt szakaszait mutatja; a szomszédos rekeszekben a tényleges állapot bizonytalanabb lehet. A fázisrekeszek tipikus leggyakoribb állapotának aránya változó, ezért a határpontok nem tekinthetők pontos elektromos élidőpontoknak.

### Mit mond ez a buszhipotézisről?

A felvételekben nincs egyértelműen felismerhető, szabályos, állandó periódusú bitórajel, start/stop keret vagy azonos hosszúságú adatbit-sorozat. A megfigyelt állapotok inkább ismétlődő, fázisokra rendezett meghajtási szakaszok. Ez jobban illik egy periodikus, multiplexelt vagy többvonalas kijelzőmeghajtási modellhez, mint egy hagyományos I²C/SPI/UART jellegű buszhoz.

Ez azonban nem bizonyítja, hogy nincs kommunikációs protokoll vagy kijelzővezérlő IC. A 50 µs-os mintavétel 20 kS/s-nak felel meg, ezért a néhány µs-os, ns-os vagy más gyors impulzusok, illetve egy ennél gyorsabb alréteg nem vizsgálható ezekből a CSV-kből. A csatornák logikai szintje látható, de a GPIO-kimeneti iránya és a Hi-Z állapot nem.

**Jelenlegi következtetés:** a rendelkezésre álló adatok alapján a legjobb magyarázat egy kb. 249,3 Hz-es, ismétlődő fázisciklus, amelyben a vezérlő több vezetéken, időben rendezett állapotblokkokat hoz létre. A busz/IC lehetősége nyitva marad, de a meglévő felvételek nem szolgáltatnak közvetlen bizonyítékot soros adatátvitelre.


## A teljes GitHub-repó és mind a 9 ág átvizsgálása – 2026-12-02

A felhasználó engedélyével a `kohalmi666/teszt` repository mind a 9 ágának rekurzív fájlfáját áttekintettük, majd a mérési ágak releváns CSV-it, elemzőit, recorder firmware-eit és visszafejtési jegyzeteit is megvizsgáltuk. Az ágak:

- `main`
- `analysis/phase-diff-diagnostics`
- `analysis/alternate-profile-diagnostics`
- `analysis/v3-capture-series`
- `analysis/15-8-c3-capture`
- `analysis/21-4-repeatability`
- `compat/arduino-esp32-3.3.1`
- `improve/constant-duration-25us-capture`
- `improve/esp32c3-recorder`

### Újonnan feltárt mérési anyag

A korábban vizsgált 11 alapfelvételen túl az elemzési ágakban egy 25 címkézett CSV-ből álló bővített sorozat található. Ennek része a 15,8 °C-os felvétel, a 19,4–20,0 °C közötti sorozat, valamint négy teljes hosszúságú V3-felvétel 22,4; 22,5; 22,7 és 23,3 °C címkével. A V3 fájlok 49 152 mintásak, 25 µs medián mintaközűek és kb. 1,229 s hosszúak. A rövid 25 µs-os 19,7/19,9/20,0 felvételek 12 288 mintásak, kb. 0,307 s hosszúak; ezek kb. 76 scan-ciklust fednek le, szemben a teljes felvételek kb. 306 ciklusával.

A 25 µs-os mintavétel kétszeres időbeli felbontás az 50 µs-hoz képest, de továbbra sem képes a néhány µs-os vagy ns-os impulzusok megbízható feltárására. A recorder GPTimer hardveres riasztást használ, de a GPIO-regiszter olvasása ISR-ben történik; a mentett időbélyegek ezért ISR-jittert tartalmaznak. Mind a hét logikai szintet egyetlen GPIO bemeneti regiszterolvasásból mintavételezi, de a GPIO-kimeneti irányt és a Hi-Z állapotot nem rögzíti.

### Az új sorozatból származó keresztellenőrzések

- A 19,7 °C-os 50 µs-os és 25 µs-os felvétel domináns fázisprofilja 80 rekesznél 98,16% bit-hasonlóságot és 95,33% pontos módusz-egyezést ad. Ez igazolja, hogy a 25 µs-os recorder ugyanazt az alapmintázatot képes rögzíteni, mint a korábbi 50 µs-os rendszer.
- A 22,4 °C-os régi 50 µs-os és az új V3 25 µs-os felvétel móduszprofilja 80 és 160 rekesznél 100%-osan egyezik; 320 rekesznél is 99,846% bit-hasonlóságot ad. Ez erős keresztellenőrzés a két recorder-verzió között.
- A 19,9 → 20,0 °C-os rövid 25 µs-os felvételek között a teljes fáziseloszlás hasonlósága csak kb. 68%; ez összhangban van a kijelzett számjegyek változásával, de a kijelző státuszjelzőinek változása sem zárható ki.
- A 22,5 és 23,3 °C-os V3 felvétel ezzel szemben 99,14% módusz bit-hasonlóságot mutat, miközben a 22,5/22,7 pár jóval kevésbé hasonló. A címkézett hőmérséklet tehát önmagában nem magyarázza meg a teljes hétvezetékes mintázatot. Az üzemállapot, Cool/Heat jelzés, kompresszorkésleltetés vagy más képernyőállapot is befolyásolhatja.
- A tíz ZIP-ben archivált 21,4 °C-os ismétlés között a (2) és (3) nyers hétbites maszksorozata bájtról bájtra azonos; a (7) domináns profilja is pontosan egyezik a (2)-ével fáziseltolás után. A korábban 80 rekeszes módusz alapján elkülönített három fájl ezért nem bizonyít három külön fizikai kijelzőállapotot. A teljes állapoteloszlásban maradnak kisebb eltérések.

A részletes számszerű eredmények és többfelbontású táblázatok az `analysis/v3-capture-series/STC1000_REVERSE_ENGINEERING.md` fájlban találhatók; az ismételhetőségi kód a `stc1000_repeatability.py` és `stc1000_profile_diagnostics.py` fájlokban.

### Különösen erős új bizonyíték: a Cool jelzőhöz kapcsolódó 0x22 impulzus

A main ág két teljes hosszúságú, 35,6 °C-os, egyébként azonos címkéjű felvételt tartalmaz:
- `stc1000_capture_35_6.csv`: COOL mód, COOL_LED=ON, HEAT_LED=OFF, SET_LED=OFF.
- `stc1000_capture_35_6_v2.csv`: COOL mód, COOL_LED=BLINK, HEAT_LED=OFF, SET_LED=OFF.

Mindkettő 49 152 mintás, 25 µs medián mintaközű, kb. 1,229 s hosszú. A `0x22` maszk CH2+CH6 HIGH állapotot jelent (a többi öt csatorna LOW).

- COOL_LED=ON esetén 306 darab pontos `0x22` impulzusesemény található; a kezdőpontok jellemző távolsága kb. 4 000 µs, hosszú megszakítás nincs.
- COOL_LED=BLINK esetén 172 esemény található; a normál impulzusok továbbra is kb. 4 ms-onként ismétlődnek, de két hosszú megszakítás 252 850 és 256 875 µs.
- Az impulzusok jellemző szélessége kb. 100–150 µs.

Ez erős, közvetlen időbeli korreláció a Cool jelző állapota és egy adott, scan-ciklusonként megjelenő elektromos mintázat között. A legjobb magyarázat az, hogy a `0x22` egy multiplexelt kijelző- vagy státusz-LED-meghajtási fázis része, amely a Cool jelző villogási állapotával együtt szünetel. Ez sokkal inkább LED-scan jellegű viselkedés, mint egy hagyományos folyamatos soros adatbusz.

Fontos korlát: a `0x22` csak a hét bemeneten mért logikai szinteket írja le. Nem tudjuk, melyik GPIO volt kimenet HIGH, kimenet LOW vagy Hi-Z állapotban. Ezért a `0x22` nem azonosítja önmagában a fizikai LED két elektródáját, és a Cool LED-hez való kapcsolat erős korreláció, nem teljesen rekonstruált áramút.

### A legvalószínűbb topológia frissített rangsora

1. **Multiplexelt, többvonalas LED-hálózat – jelenleg a legerősebb hipotézis.** A kb. 4,011 ms-os ismétlődő fázisciklus, a különböző fázisokban megjelenő állapotmaszkok, a 0x22 Cool-állapotfüggő impulzusvonata és a 7 vezetékes, fix VCC/GND nélküli csatlakozás mind ezzel egyeztethető össze.
2. **Charlieplexelt vagy ahhoz hasonló irányított LED-mátrix – valószínű részmodell.** A CH5/GPIO10 mind a 25 címkézett felvételben LOW; a korábbi hat aktív vonallal végzett páronkénti vizsgálat 30 irányított HIGH/LOW kombinációt használt. Hat vonal elméletileg 6×5=30 irányított LED-kapcsolatot tesz lehetővé. Ez közel van a kijelzőn leltározott kb. 31 fizikai elemhez, de a pontos megfeleltetés és a GPIO-irányok hiánya miatt a Charlieplex topológia nem bizonyított.
3. **Dedikált kijelzővezérlő IC és soros busz – továbbra sem kizárt, de nincs rá közvetlen jelalak-bizonyíték.** A meglévő 50/25 µs-os mintavételezésben nem látszik egyértelmű bitórajel, start/stop keret vagy szabályos soros bitfolyam. Egy ennél gyorsabb kommunikációs réteg azonban a felvételek felbontásával nem zárható ki.

A korábbi pairwise és több-GPIO-s tesztek fontos kiegészítő adatok, de az eredeti vezérlő GPIO-irányát nem rögzítették. A hat aktív vonalból számolt 30 lehetséges irányított pár nem bizonyítja, hogy a fizikai kijelző ténylegesen 30 darab különálló LED-párt használ.

### Összegzett következtetés

A teljes repo alapján most már erősebb a bizonyíték a kb. 249,3 Hz-es, fázisokra bontott LED-meghajtás mellett, mint amikor csak a korai 11 felvétel állt rendelkezésre. A Cool ON/BLINK kontrollpár különösen fontos: ugyanazon hőmérséklet és üzemmód mellett a 0x22 impulzusvonat kb. 4 ms-os ismétlődése a villogó állapotban kb. 253 ms-os szünetekkel megszakad. Ez jól illik egy multiplexelt státusz-LED meghajtásához.

A jelenlegi adatokból a legjobb munkamodell: az eredeti kontroller egy kb. 4 ms-os scan-ciklusban több vezeték kombinációját állítja, és a ciklus egyes fázisai a számjegyeket, tizedespontokat és státuszjelzőket hajtják. A 7 vezetékből legalább 6 aktívnak látszik a mért üzemállapotokban; a CH5/GPIO10 fix LOW szerepe továbbra sem tisztázott. A kijelzővezérlő IC/busz hipotézis nem zárható ki, de jelenleg másodlagos magyarázat.

A meglévő CSV-k nem rögzítik a GPIO irányát/Hi-Z állapotát, és a 25 µs-os V3 recorder sem hardveres DMA/logic-analyzer mintavétel. Ezért a pontos LED-áramutak, a fizikai szegmens-pinout és egy esetleges gyors kommunikációs alréteg nem rekonstruálható teljes bizonyossággal ezekből a fájlokból. További következtetéseknél a címkézett hőmérsékleteket és a státuszállapotokat külön változóként kell kezelni; a hullámforma-hasonlóság önmagában nem hőmérséklet-dekóder.


## A 35,6 °C-os 25 µs-os kontrollpár impulzusainak pontosított újraellenőrzése – 2026-12-02

A két main ági nyers CSV-t közvetlenül, a teljes 49 152 mintás sorozaton újra feldolgoztam. A CSV-ben az időbélyeg és a hét csatorna mezői idézőjelezettek; a számolás ezek helyes feloldása után történt.

| Mutató | COOL_LED=ON | COOL_LED=BLINK |
|---|---:|---:|
| Mintaszám | 49 152 | 49 152 |
| Időtartam | 1 228 775 µs | 1 228 775 µs |
| Egyedi hétbites maszk | 30 | 31 |
| CH5 HIGH minták | 0 | 0 |
| Pontos 0x22 impulzusok | 306 | 172 |
| Impulzusok közötti medián idő | 4 025 µs | 4 025 µs |
| Impulzusszélesség 100 µs | 87 | 52 |
| Impulzusszélesség 125 µs | 218 | 120 |
| Impulzusszélesség 150 µs | 1 | 0 |

A BLINK felvételben a normál, kb. 4 ms-os impulzusközök mellett pontosan két nagy szünet jelentkezik: 252 850 µs és 256 875 µs. Az ON felvételben 10 ms-nál hosszabb impulzusköz nem fordul elő. A 0x22 maszk továbbra is CH2+CH6 HIGH állapotot jelent.

Ez a közvetlen újraszámolás megerősíti, hogy a 0x22 nem egyszeri véletlen állapot: a kijelzőciklushoz kötötten, kb. 4 ms-onként ismétlődő, 100–150 µs-os esemény, amelynek előfordulását a COOL LED villogása hosszú szünetekkel megszakítja. Ez jól illik egy státusz-LED multiplexelt meghajtási slotjához. Nem illik viszont önmagában egy hagyományos folyamatos bitórajelhez: az esemény egy rövid, ciklusonként ismétlődő állapotablak, nem sűrű óraimpulzus-sorozat.

**Buszhipotézis szempontjából:** a 35,6 °C-os kontrollpárban sem jelent meg a CH5 aktivitása, sem a 0x22-n kívül új, egyértelműen keretezett adatimpulzus-sorozat. Ez a mintavételezett tartományban a hagyományos soros busz magyarázatát nem erősíti; ugyanakkor a 25 µs-os mintaköz miatt a néhány µs-os vagy gyorsabb alréteg hiánya továbbra sem bizonyítható. A megfigyelés erősebben támogatja a kb. 4 ms-os, többfázisú LED-scan modellt, mint a külön adat/órajel busz modelljét.




## Kiterjesztett 0x22 keresztellenőrzés négy független felvételen – 2026-12-02

A 0x22 állapotot (CH2 és CH6 HIGH, a többi csatorna LOW) nemcsak a 35,6 °C-os COOL ON/BLINK párban, hanem két V3 felvételben is újraszámoltam a teljes nyers mintasorozaton:

| Felvétel | Minták | Egyedi maszkok | Pontos 0x22 esemény | Eseményköz mediánja | Impulzusszélesség mediánja | >10 ms szünet |
|---|---:|---:|---:|---:|---:|---:|
| 35.6 COOL ON | 49 152 | 30 | 306 | 4 025 µs | 125 µs | nincs |
| 35.6 COOL BLINK | 49 152 | 31 | 172 | 4 025 µs | 125 µs | 252 850 és 256 875 µs |
| 22.4 V3 | 49 152 | 29 | 306 | 4 000 µs | 125 µs | nincs |
| 23.3 V3 | 49 152 | 29 | 306 | 4 000 µs | 125 µs | nincs |

Mind a négy felvételben a CH5 HIGH mintáinak száma nulla. A 0x22 események impulzusszélessége a felvételek között jellemzően 100–150 µs tartományú.

### Mit módosít ez az értelmezésen?

A 0x22 ismétlődése a 22.4 és 23.3 V3 felvételekben is 306 alkalommal, kb. 4 ms-onként jelentkezik. Ezekhez a CSV-khez nem áll rendelkezésre olyan státusz-metaadat, amelyből megállapítható lenne, hogy a COOL jelző éppen ON, BLINK vagy OFF állapotban volt. Ezért a 0x22-t nem szabad kizárólag a COOL LED fizikai meghajtásával azonosítani.

A 35.6 COOL BLINK felvételben ugyanennek a periodikus eseménynek a vonata két, kb. negyedmásodperces szünettel megszakad. Ez továbbra is erős bizonyíték arra, hogy a 0x22 egy kijelzőciklushoz kötött, státuszállapottal is befolyásolt scan-fázis lehet. A négy felvétel együttesen viszont pontosabban úgy támasztja alá a következtetést, hogy a 0x22 egy általános, kb. 4 ms-onként ismétlődő fázisállapot, amelynek előfordulását bizonyos kijelzőállapotok – például a COOL villogása – módosíthatják. Nem bizonyított, hogy egyetlen konkrét LED-et jelent.

A 0x22 egyetlen mintavételezett állapot, nem bitfolyam: a kb. 125 µs-os impulzusok között nem látszik szabályos, nagy sűrűségű bitórajel. Ez a megfigyelés tovább erősíti a periodikus multiplexelt meghajtás magyarázatát a hagyományos folyamatos soros buszhoz képest. Ugyanakkor a 25 µs körüli mintavétel nem alkalmas néhány µs-os vagy gyorsabb adat/órajel alréteg kizárására.

**Frissített következtetés:** a 0x22 nem önálló bizonyíték egy Cool LED-hez rendelt vezetékkapcsolatra. A legerősebb közös állítás az, hogy a hét vonalon egy kb. 4 ms-os ismétlődő scan-fázis látható; a fázis egyes státuszállapotokban kimaradhat. Ez a meglévő adatokkal összhangban van egy többvonalas, multiplexelt LED-hálózattal, de nem zárja ki teljesen, hogy a háttérben gyorsabb kommunikációs vezérlés is működik.


## Kiegészítő keresztág-elemzés és folytatási terv – 2026-12-02

A korábbi elemzés kiterjesztéseként a `analysis/v3-capture-series/STC1000_REVERSE_ENGINEERING.md` dokumentumban szereplő összehasonlításokat is figyelembe vesszük. Ezek fontos korlátai és eredményei:

- A 15,8 °C és 10,0 °C felvételek domináns fázisprofilja kb. 4,0118 ms-os ciklust mutat; a bitmintázat-hasonlóság 98,61%, a pontos móduszállapot-egyezés 90,30%. A különbségek főként CH3, CH4 és CH6 vonalakra koncentrálódnak.
- A 19,5 és 19,7 °C felvételek bitmintázat-hasonlósága 95,45%, pontos módusz-egyezése 82,16%; 80 fázisrekeszből 16 eltér. A változások CH4, CH6 és CH7 kitöltésében is megjelennek.
- A 19,7 °C-os 50 µs és 25 µs felvétel 80 rekeszes összevetése 98,16% bit-hasonlóságot és 95,33% pontos módusz-egyezést adott. Ez a két recorder alapmintázatának összevethetőségét támogatja.
- A 19,9→20,0 °C közti profilváltozás jelentős, de a CSV-k önmagukban nem választják szét a számjegyek és a Cool/Heat/Set státuszjelzők hatását.
- A 21,4 °C-os ismétlések között legalább két nyers maszksorozat bájtról bájtra azonos; ezért a fájlok száma nem azonos a független mérések számával.
- A fázisprofil módusza és a teljes 7 bites állapotmaszk-eloszlás két külön statisztika. A további elemzésben mindkettőt meg kell tartani, nem szabad az egyiket a másik helyettesítőjeként használni.

### CH4 / 0x08 megfigyelésének státusza

A 21,9 °C-os felvétel egyik kiemelt fázisában a `0x08` maszk (csak CH4 HIGH) tartósan előfordul. Ez CH4-et érdekes jelöltté teszi, de **nem bizonyítja**, hogy a CH4 a tizedespont vezetéke. Ezt több, egymástól független, ismert kijelzőállapotú felvétel közös fázisprofiljával kell ellenőrizni. A három számjegy és az összes pontjelzés együttes értelmezése kötelező; egyetlen karakterre vagy egyetlen szegmensre szűkített hibateszt félrevezető lehet.

### Kötelező folytatási munkafolyamat

1. A 25 címkézett felvételt egységes sémában feldolgozni: időbélyeg, hétbites maszk, mintaköz, felvétel címkéje és ismert státusz-metaadat.
2. A CH5-öt külön kezelni: az eddigi felvételekben végig LOW, de az enable-szerep nem bizonyított. A hat változó csatorna közös elemzését CH1–CH4, CH6–CH7 halmazon kell elvégezni.
3. Felvételenként kiszámítani a teljes 128 lehetséges 7 bites maszk eloszlását, a futamhosszakat, a ciklusperiódust és a több felbontású fázisprofilokat. Az üres/ritka állapotokat is meg kell őrizni.
4. A fázisprofilokat közös ciklusfázishoz igazítani, és külön vizsgálni a móduszprofilt, a teljes eloszlást, valamint a csatornánkénti HIGH-kitöltést. Az időbeli eltolást és a recorder jitterét nem szabad valódi állapotváltozásként félreérteni.
5. A CH4/0x08 jelöltet több felvételen ellenőrizni, de csak akkor rendelni tizedespont-jelzéshez, ha a felvételek közötti különbség és a három karakter teljes kijelzési képe ezt következetesen alátámasztja.
6. A kijelzett számjegyek változását és a Cool/Heat/Set, villogó és egyéb státuszállapotokat külön magyarázó változóként kezelni. Ahol a metaadat hiányzik, ott az okot nem szabad biztosan a hőmérséklethez rendelni.
7. Az időbeli hullámforma-eredményeket összevetni a 30/42 irányított GPIO-pár tesztjeivel és a 60/180/210 kombinációs tesztekkel, de az eredeti vezérlő csatlakoztatott kimeneteiből adódó korlátozást minden következtetésnél jelezni.
8. A végén a három lehetséges magyarázatot – többvonalas multiplex, Charlieplex-szerű irányított LED-hálózat, illetve dedikált vezérlő/busz – ugyanazon megfigyelések alapján, bizonyossági szintekkel rangsorolni. Ne tekintsük bizonyítottnak a buszt vagy a Charlieplexet.

### Munkamenet-fegyelem új beszélgetésekhez

Minden elemzési válasz végén:
- röviden rögzíteni kell a ténylegesen elvégzett elemzést és a még nyitott kérdéseket;
- meg kell nevezni a következő konkrét munkafolyamatot, amellyel a vizsgálat folytatódik;
- egyértelműen meg kell kérdezni a felhasználótól, hogy commitoljam-e az aktuális eredményt.

Ha a felhasználó jóváhagyja a commitot, a dokumentációba bele kell írni a commit után következő konkrét feladatot is. A következő beszélgetésnek a dokumentum „Kötelező folytatási munkafolyamat” pontjaiból kell folytatnia, nem újraindítani az elemzést.


## Három karaktert együtt kezelő hullámforma-ellenőrzés – 2026-12-02

A felhasználó pontosítása alapján a kijelzőt minden esetben egyetlen közös állapotként kell értelmezni: a három számjegy (D1, D2, D3), az összes tizedes-/felső pont és az indikátorok együtt alkotják a célképet. Egy elektromos kombináció nem minősíthető hibásnak pusztán azért, mert több karakterben is felkapcsol egy-egy szegmenst; csak a teljes célképhez viszonyítva lehet eldönteni, hogy megfelelő-e.

### Közvetlenül újraszámolt kontrollpárok

A `analysis/phase-diff-diagnostics` ág négy, egyenként 24 576 mintás, 50 µs mintaközű CSV-jét közvetlenül feldolgoztam:
- `stc1000_capture_21_8.csv`
- `stc1000_capture_21_9.csv`
- `stc1000_capture_22_1.csv`
- `stc1000_capture_22_4.csv`

Mind a négyben CH5 végig LOW. A teljes maszk-eloszlásban 29–33 különböző 7 bites állapot fordul elő. A 80 rekeszes, kb. 4,0117 ms-os fázisprofilok körkörös illesztése után:

| Összehasonlítás | Módusz bit-hasonlóság | Pontos módusz-egyezés | Eltérő rekeszek | Fázisillesztés |
|---|---:|---:|---:|---:|
| 21,8 → 21,9 | 98,10% | 92,27% | 8/80 | 51/80 |
| 22,1 → 22,4 | 96,96% | 85,45% | 13/80 | 45/80 |

A csatornánkénti HIGH-mintaarány:

| Vonal | 21,8 | 21,9 | Változás | 22,1 | 22,4 | Változás |
|---|---:|---:|---:|---:|---:|---:|
| CH1 | 15,80% | 15,71% | −0,09 pp | 18,45% | 18,47% | +0,01 pp |
| CH2 | 21,02% | 20,75% | −0,26 pp | 23,65% | 23,66% | +0,02 pp |
| CH3 | 22,91% | 22,45% | −0,46 pp | 19,79% | 19,47% | −0,32 pp |
| CH4 | 23,06% | 20,04% | **−3,02 pp** | 17,37% | 23,10% | **+5,74 pp** |
| CH5 | 0% | 0% | 0 pp | 0% | 0% | 0 pp |
| CH6 | 24,44% | 24,24% | −0,21 pp | 21,16% | 21,39% | +0,23 pp |
| CH7 | 8,55% | 8,70% | +0,15 pp | 5,64% | 5,81% | +0,17 pp |

### Fontos korrekció: nem csak CH4 változik

A korábbi munkaválasz azon megfogalmazása, hogy a 21,8→21,9 összehasonlításban „csak CH4” változik, **túlzó és a teljes fázisprofilra nem igaz**. A körkörösen illesztett móduszprofil 8 eltérő rekeszében CH1, CH2, CH3, CH4, CH6 és CH7 is szerepel. CH4 HIGH-kitöltése valóban a legnagyobb változást mutatja ebben a párban, de nem kizárólagos.

A 22,1→22,4 párban CH4 kitöltése még nagyobb, 5,74 százalékponttal nő; a móduszprofil különbségei ugyanakkor CH2-t, CH3-at és CH6-ot is érintik. Ez arra utal, hogy a CH4 erősen együtt változhat a kijelzett tizedesjeggyel, de nem rendelhető hozzá egyetlen konkrét szegmenshez pusztán ezekből a CSV-kből.

### A teljes háromkarakteres modell követelménye

A számjegy-összehasonlítás helyes modellje:

1. A célállapot egyetlen vektora legyen: `(D1, D2, D3, pontok, státuszjelzők)`.
2. Minden számjegyet hétszegmenses bitmintaként kell kódolni, de a pontokat és indikátorokat külön, ugyanabban a teljes kijelzővektorban kell tartani.
3. A két hőmérséklet közötti elvárt vizuális különbséget a teljes kijelzővektorok XOR-ja adja; nem elegendő kizárólag a tizedesjegy standard Hamming-távolságát használni.
4. A mért hétvezetékes maszkoknál a teljes 7 bites állapotot és a fázisrekeszen belüli teljes eloszlást kell összevetni. A CH1–CH4, CH6–CH7 vezetékek nem rendelhetők önálló szegmensekhez a maszkok puszta megfigyelése alapján.
5. A 30 irányított GPIO-pár teszt egyedi elemcímkéi csak jelölt-hozzárendelések. A 60/180/210 kombinációs tesztek több elem együttes felvillanásait teljes halmazként kell kezelni, nem szabad a nem célkarakterben megjelenő szegmenst automatikusan hibának venni.
6. Az ismert hőmérsékletcímkék önmagukban nem rögzítik a teljes fotózott kijelzőállapotot vagy a Cool/Heat/Set jelzők állapotát. Ahol ilyen kép/metaadat nincs, a teljes célvektor nem rekonstruálható biztosan.

**Következtetés:** a CH4 jelenleg erős, karakterváltozásokkal együtt mozgó vezetékjelölt, különösen a 22,1→22,4 párban. Nem bizonyított, hogy a tizedesponté vagy bármelyik egyedi szegmensé. A korábbi „csak CH4” állítást vissza kell vonni.

### Állapot és folytatás új beszélgetéshez

A munka a `kohalmi666/teszt` repó `main` ágán vezetett dokumentációban folytatandó; az elemzett hullámforma-CSV-k a `analysis/phase-diff-diagnostics` ágon vannak. A hardveres korlátozás változatlan: az eredeti STC1000 vezérlő jelvezetékei a GPIO-pár- és kombinációs tesztek alatt csatlakoztatva maradtak, a CSV-k pedig nem tartalmaznak GPIO-irány/Hi-Z információt.

**Következő konkrét munkafolyamat:**
1. A `measurements/2026-12-02_pair_scan_30.csv`, `measurements/2026-12-02_triple_scan_60.csv`, `measurements/2026-12-02_four_gpio_210.csv` és `measurements/2026-12-02_five_gpio_180.csv` adatokat a firmware pontos lépéssorrendjével együtt betölteni.
2. A 30 irányított párból kiindulva létrehozni egy elemenkénti jelöltmátrixot, de a többvonalas tesztek minden egyes lépésének teljes megfigyelt elemhalmazát megtartani.
3. A 3 számjegy, a pontok és a státuszjelzők teljes célvektoraira felépíteni a kombinációs illesztést; egy másik karakterben szükséges szegmens jelenléte nem büntetendő.
4. Külön vizsgálni a 21,8→21,9 és 22,1→22,4 teljes célkép-változásait, és csak a ténylegesen ismert kijelzőképekkel/állapotmetaadatokkal korrelált vonalakat értelmezni.
5. Ezután frissíteni a CH4 szerepének bizonyossági szintjét, és összevetni a közös meghajtóvonal, tizedespont és más multiplex-fázis hipotéziseket.

Minden további elemzési válasz végén kötelező megnevezni az elvégzett munkát, a következő konkrét munkafolyamatot, és megkérdezni, hogy az aktuális eredményt commitoljam-e. Minden jóváhagyott commit dokumentációjába kerüljön bele a teljes folytatási kontextus, az aktuális repo/ág/fájlok, a bizonytalanságok és a következő feladat.


## Korrekció: fázisprofilok külön-külön becsült periódussal – 2026-12-02

A négy 21.x/22.x felvétel újraellenőrzésekor kiderült, hogy az előző, kiegészítő számításban hibásan ugyanazt a 4 011,7 µs periódust használtam mind a négy CSV-hez. Ez a közel azonos, de nem teljesen azonos ciklusidők mellett hamis fázisrekesz-eltéréseket hozott létre. A korábbi kiegészítő szakaszban közölt 8/80 és 13/80 eltérő rekesz, valamint a több csatornát érintő XOR-eredmény **érvénytelen, azt nem szabad használni**.

A helyes eljárás: minden CSV-hez a saját, külön becsült ciklusidőt használni, utána a két fázisprofilt körkörösen illeszteni. A repo fő visszafejtési jegyzetében rögzített periódusok:
- 21,8: 4 011,4 µs
- 21,9: 4 011,0 µs
- 22,1: 4 011,8 µs
- 22,4: 4 010,9 µs

A nyers CSV-k újbóli, külön periódussal végzett ellenőrzése a következő eredményt adta:

| Összehasonlítás | Bit-hasonlóság | Pontos módusz-egyezés | Eltérő rekesz | Egyetlen móduszmaszk-változás |
|---|---:|---:|---:|---|
| 21,8 → 21,9 | 99,61% | 97,24% | 2/80 | 0x08 → 0x00 |
| 22,1 → 22,4 | 99,06% | 93,41% | 5/80 | 0x00 → 0x08 |

A két párban a móduszprofil eltérése kizárólag CH4-et érinti. A 21,8→21,9 párnál két egymás melletti rekeszben 0x08 tűnik el (konfidencia 97,1% és 94,1%); a 22,1→22,4 párnál öt egymás melletti rekeszben 0x08 jelenik meg (konfidencia kb. 73–99%). Ez egyezik a STC1000_REVERSE_ENGINEERING.md korábban dokumentált eredményével.

**Fontos statisztikai különbség:** a teljes nyers CSV-k csatornánkénti HIGH-kitöltési százaléka több vonalon is kismértékben változik, de ez nem azonos a külön periódusokkal illesztett, 80 rekeszes móduszprofil XOR-eltérésével. A „csak CH4 változik” állítás kizárólag a két pár fázisillesztett móduszprofiljának eltérésére vonatkozik; nem állítja, hogy a nyers minták összes csatorna-kitöltése teljesen azonos.

### A CH4-eredmény helyes értelmezése

Ez a két kontrollpár valóban erősíti, hogy a CH4-hez kapcsolódó fázisablak együtt változik a tizedesjegy változásával:
- 8 → 9 esetén a szabványos hétszegmenses mintából az e szegmens kialszik, és a CH4-es móduszablak eltűnik.
- 1 → 4 esetén az f és g szegmens bekapcsol, és a CH4-es móduszablak megjelenik.

Ez azonban **nem bizonyítja**, hogy CH4 közvetlenül az e, f vagy g szegmens vezetéke. Sokkal óvatosabb és jelenleg helyesebb állítás: CH4 egy olyan közös elektromos meghajtási/scan-fázis része, amelynek aktivitása együtt változik a tizedesjegy szegmensmintájával. A három karakter, a négy pont és a státuszjelzők együttes képe továbbra is a végső megfeleltetés alapja.

### A kombinációs tesztfájlok elérhetőségének ellenőrzése

A main, analysis/phase-diff-diagnostics és analysis/v3-capture-series ágak aktuális fájlfájában ellenőriztem a korábbi dokumentációban hivatkozott measurements/2026-12-02_pair_scan_30.csv, triple_scan_60.csv, four_gpio_210.csv és five_gpio_180.csv útvonalakat. Ezek a CSV-fájlok az ellenőrzött ágak jelenlegi fájlfájában nem találhatók; GitHub fájlkereséssel sem voltak visszakereshetők. A main gyökerében viszont elérhető a stc1000-led-map.csv (42 soros korai tesztadat), valamint az esp32c3_led_mapper/esp32c3_led_mapper.ino aktuális 180 lépéses, öt aktív GPIO-s firmware-e. A korábbi 30/60/210/180 teszteredmények részletes összefoglalói a dokumentációban megvannak, de a nyers 30/60/210/180 CSV-kre most nem lehet közvetlenül hivatkozni.

A 180 lépéses firmware sorrendje a kódból visszaállítható: a hat scan GPIO {6,7,0,1,20,21}; hat blokkban mindig egy GPIO marad Hi-Z; minden blokkban a másik öt GPIO összes 30 vegyes HIGH/LOW mintája fut. A blokkindex a kihagyott GPIO sorrendje, a blokkon belüli öt bites maszk a megmaradó GPIO-k sorrendjét követi. A stc1000-led-map.csv 42 sora azonban nem ehhez a 180 lépéses futáshoz tartozik, ezért a két adatsort nem szabad összekeverni.

### Következő munkafolyamat – frissítve

1. A main ágon elérhető stc1000-led-map.csv 42 sorát összekapcsolni az eredeti, hét GPIO-t használó korai pair-scan firmware pontos lépéssorrendjével; a firmware korábbi commitjait szükség esetén a Git-előzményekből kell visszakeresni.
2. A 30 irányított párra vonatkozó, dokumentációban szereplő jelölt-hozzárendeléseket külön táblában tartani a 42 soros korai mérés címkéitől és a 180 lépéses öt-GPIO-s teszt sorrendjétől.
3. A jelenleg nem elérhető 60/210/180 nyers CSV-k helyett csak a dokumentált összesítéseket használni; ha a felhasználó később feltölti vagy újra commitolja ezeket a nyers fájlokat, akkor a teljes kombinációs mátrixot újra kell számolni.
4. A három számjegy, a pontok és a státuszjelzők teljes célvektorát használni. Másik karakterben szükséges szegmens nem számít téves felvillanásnak.
5. A CH4-et továbbra is erős, tizedesjegy-változással korreláló közös meghajtási fázisjelöltként kezelni, nem közvetlen szegmens-hozzárendelésként.

Új beszélgetésben ezt a korrekciós szakaszt kell elsődlegesnek tekinteni a korábbi, hibás közös periódussal számolt kiegészítő táblázattal szemben.


## A 30 lépéses párteszt firmware-sorrendjének visszaállítása és a teljes számkép célvektora – 2026-12-02

A Git-előzményekből visszakerestem a 30 lépéses, CH5-öt fix LOW-ra állító firmware-t: commit 73ca57c54a61b7b9bd7f989b40bb03a753aa9bef, fájl: esp32c3_led_mapper/esp32c3_led_mapper.ino. A C++ pairForStep() függvény egyértelműen meghatározza a sorrendet:
- scan GPIO-sorrend: {6, 7, 0, 1, 20, 21};
- 6 forrásvonal, mindegyikhez az öt többi vonal egyenként nyelőként;
- 30 lépés = 6 × 5 irányított pár;
- GPIO10 / CH5 minden lépésben OUTPUT LOW, a hatos párvizsgálatból kimarad.

A 0-indexelt step esetén source = step / 5; offset = step % 5; sink = offset, ha offset < source, egyébként offset + 1. A 1-indexelt, ember által látott sorrend:

| Lépés | Forrás GPIO | Nyelő GPIO | Dokumentált 30-as teszteredmény |
|---:|---:|---:|---|
| 1 | 6 | 7 | AUX2 |
| 2 | 6 | 0 | D3_c |
| 3 | 6 | 1 | D3_b |
| 4 | 6 | 20 | D2_e |
| 5 | 6 | 21 | D3_c |
| 6 | 7 | 6 | AUX1 |
| 7 | 7 | 0 | unit_degree |
| 8 | 7 | 1 | D1_dp |
| 9 | 7 | 20 | D2_d |
| 10 | 7 | 21 | none |
| 11 | 0 | 6 | D3_dp |
| 12 | 0 | 7 | AUX3 |
| 13 | 0 | 1 | D2_dp |
| 14 | 0 | 20 | D2_b |
| 15 | 0 | 21 | D1_e |
| 16 | 1 | 6 | D3_dp |
| 17 | 1 | 7 | D3_e |
| 18 | 1 | 0 | D3_f |
| 19 | 1 | 20 | D2_a |
| 20 | 1 | 21 | D1_b |
| 21 | 20 | 6 | D3_dp |
| 22 | 20 | 7 | unit_C |
| 23 | 20 | 0 | D2_g |
| 24 | 20 | 1 | D2_f |
| 25 | 20 | 21 | D1_a |
| 26 | 21 | 6 | D3_dp |
| 27 | 21 | 7 | D3_d |
| 28 | 21 | 0 | D1_c |
| 29 | 21 | 1 | D1_g |
| 30 | 21 | 20 | none |

### A firmware kezelőfelületének figyelmeztetése

Ugyanebben a 73ca57c commitban a C++ pairForStep() sorrendje helyes és a /api/drive válasz a ténylegesen meghajtott GPIO-kat ebből a függvényből állítja elő. A weboldal kiegészítő driveInfo felirata viszont eltérő osztásokat használ (step/5 és step/6), ezért egyes lépéseknél a szöveges CH/GPIO felirat hibás lehet. A mérési lépéshez tartozó fizikai párt ezért a C++ pairForStep() képletből kell venni, nem a driveInfo szövegéből. A felhasználó által elmentett CSV csak a lépésszámot és a kijelölt elemeket tárolja, így ez a firmware-sorrend a lépésszám helyes értelmezésének alapja.

### A korábbi szigorú, karakterenkénti minősítés korrekciója

A dokumentum korábbi „melyik számjegy rajzolható ki” táblája csak azt mutatta meg, hogy a 30-as egyedi pártesztben mely szegmensekhez találtunk önálló, egyetlen elemként feljegyzett párt. Az ott alkalmazott szigorú feltétel – minden szegmenshez külön pár kell, és semmilyen másik elem nem gyulladhat ki – **nem használható végső kijelző-képességi tesztként**. Ez figyelmen kívül hagyja a több GPIO együttes meghajtásakor megjelenő, több karakterre kiterjedő kombinációkat, és ellentétes a teljes kijelző együttes értelmezésével.

A 30-as pártesztből származó pozíciónkénti készlet továbbra is csak egyedi pár-jelöltlista:
- D1: a, b, c, e, g;
- D2: a, b, d, e, f, g;
- D3: b, c, d, e, f.

Ez nem jelenti azt, hogy a hiányzó szegmensek kombinált meghajtással nem állíthatók elő. A többvonalas tesztben minden lépés teljes megfigyelt LED-halmazát kell értékelni, és a másik karakterben szükséges szegmens nem lehet automatikus büntetőfeltétel.

### Teljes célkép-vektor példák

A vizsgált hőmérsékletértékek három számjegyét egyetlen rendezett célvektorban kell tartani: (D1 szegmensei, D2 szegmensei, D3 szegmensei, pontok, fok/C jel, AUX1–AUX4 és Cool/Heat/Set). A két kontrollpárban az egészrész változatlan, ezért a szokásos hétszegmenses modellben:
- 21,8 → 21,9: D1=2 és D2=1 változatlan; csak D3 változik 8-ról 9-re, vagyis a D3_e szegmensnek kell kialudnia.
- 22,1 → 22,4: D1=2 és D2=2 változatlan; csak D3 változik 1-ről 4-re, vagyis a D3_f és D3_g szegmensnek kell bekapcsolnia.

A pontok és státuszjelzők állapotát ettől függetlenül a teljes vektorban kell megőrizni; a CSV-hullámforma önmagában nem bizonyítja, hogy ezek közül melyik volt aktív. A CH4-es móduszablak változása mindkét párban a D3 szegmensmintájának változásával korrelál, de ez nem teszi CH4-et automatikusan a D3 egyetlen szegmensének vezetékévé. Lehetséges közös meghajtási/scan-vonal vagy irányított áramút egyik elektródája.

### Jelenlegi adatkorlát és következő konkrét lépés

A 30 lépéses firmware sorrendje visszaállítható és a 30 pár eredménye dokumentálva van. A 42 soros stc1000-led-map.csv egy korábbi, hét GPIO-t használó mérés exportja; nem a 30 lépéses CH5-LOW teszt eredménye, ezért nem szabad a két táblát összekeverni. A 60/180/210 kombinációs tesztek teljes nyers CSV-i a vizsgált ágak aktuális fájlfájában nem találhatók; a dokumentált összesítések és példák állnak rendelkezésre.

**Következő munkafolyamat:**
1. A 30 pár jelöltlistáját és a 60/180/210 tesztek dokumentált teljes elemhalmazait külön adatforrásként kezelni.
2. A több-GPIO-s teszt minden ismert lépésénél a teljes LED-halmazt a teljes, háromkarakteres célvektorhoz illeszteni; nem szabad karakterenként izolálni vagy idegen karakter szegmensét automatikusan hibának venni.
3. Külön megvizsgálni, hogy a D3_e (21,8→21,9) és a D3_f+D3_g (22,1→22,4) változásaihoz kapcsolódó CH4 fázisablak milyen más CH-állapotokkal társul.
4. Ahol a nyers kombinációs CSV hiányzik, ott a következtetést „dokumentált összesítésből” származónak kell jelölni, nem szabad rekonstruált sorszintű mérésként bemutatni.
5. Új mérés vagy CSV feltöltése esetén ugyanebbe a modellbe beemelni a teljes állapotokat, az időzítést és a felvételhez tartozó fotó/státusz-metaadatot.

A következő beszélgetésnek innen kell folytatódnia. A dokumentum a projekt tartós kontextusforrása; minden új commitban frissíteni kell a legutóbbi eredményt, a korrigált állításokat, az ág/fájl/commit hivatkozásokat és a következő konkrét munkafolyamatot.


## A 30-as és a korai 42-es párteszt keresztellenőrzésének újraértékelése – 2026-12-02

A 30-as teszt dokumentált GPIO-pár térképét most a repóban ténylegesen elérhető stc1000-led-map.csv 42 sorával is összevetettem. A 42 lépéses firmware korábbi commitjában (2d2fb875de) a pin-sorrend {6,7,0,1,10,20,21}, a C++ pairForStep() pedig forrásonként hat másik nyelőt sorol fel. A 30-as firmware (73ca57c54a) pin-sorrendje {6,7,0,1,20,21}, tehát a két mérés közös 30 irányított párja a GPIO10/CH5 nélküli hat vonal.

A 42 soros CSV lépésszámát a firmware képletével a fizikai GPIO-párokhoz rendeltem, majd a 30-as teszt dokumentált címkéivel hasonlítottam össze. Eredmény:
- 18/30 közös irányított párnál egyezik pontosan a feljegyzett, nem üres elemcímke.
- 12/30 sornál nincs pontosan egyező feljegyzett címke.
- A 12 eltérésből több 42-es rekord üres selected_elements mezőjű. Az üres mező nem bizonyítja, hogy semmi nem világított, ezért ezeket nem szabad none-ként értékelni.
- A nem üres eltérő címkék között például a GPIO7→GPIO6 párnál a korai 42-es CSV COOL-t jelöl, míg a 30-as térkép AUX1-et; a GPIO21→GPIO20 párnál a 42-es CSV D1_f-et jelöl, míg a 30-as térkép none-t.

Ez **nem bizonyítja**, hogy a 30-as pártérkép hibás. A két mérés különböző időpontban, eltérő GPIO10-kezeléssel és eltérő firmware-állapottal készült; a 42-es fájl korai, hiányos kézi címkézést is tartalmaz. Viszont a jelenleg elérhető 42 soros CSV **nem támasztja alá** a dokumentum egy korábbi szakaszában szereplő 25/30 pontos egyezést. A 25/30 érték forrása a jelenlegi repófa alapján nem reprodukálható, ezért azt ellenőrizetlen korábbi összesítésként kell kezelni, nem bizonyított keresztvalidációként.

### Frissített adatminőségi állapot

- A 30-as CH5-LOW teszt eredményei a dokumentációban szereplő páronkénti térképből ismertek; a hozzá tartozó nyers 30 soros CSV jelenleg nem található a vizsgált ágakban.
- A korai 42-es teszt nyers exportja elérhető a main gyökerében, de több üres rekordot tartalmaz, és az eredeti 7 vonalas mérési topológia része volt.
- A 60/180/210 kombinációs tesztek nyers soronkénti CSV-jei a vizsgált ágakban nem találhatók; csak a dokumentált összesítések és néhány példasor áll rendelkezésre.
- Emiatt a különböző mérési sorozatok nem olvaszthatók össze egyetlen „igazságtáblává” hiányzó vagy üres adatok automatikus none értelmezésével.

### Következő munkafolyamat

1. A 30-as térképet elsődleges CH5-LOW jelöltlistaként megtartani, a 42-es korai tesztet külön, bizonytalan keresztellenőrző forrásként kezelni.
2. A 30/42 párok eltéréseit a GPIO10 szerepével, a korai firmware 1 ms/10 ms impulzusos meghajtásával, a későbbi statikus meghajtással és a kijelzőn látott többes jelzésekkel együtt vizsgálni.
3. A 60/180/210 összesítésekből csak azokat az állításokat használni, amelyekhez a dokumentációban konkrét lépésszám és teljes megfigyelt elemhalmaz szerepel.
4. A teljes háromkarakteres célvektorra épített értékelést folytatni; a 30-as pártérkép egyedi elemei nem tekinthetők a kombinációs meghajtás felső korlátjának.
5. A következő commitban minden új eredmény mellett megőrizni a forráságat, a fájlnevet, a firmware-commitot, az adatminőségi korlátozást és a következő konkrét feladatot.


## Elemzés jóváhagyott commitja és folytatási pont – 2026-12-02

A felhasználó jóváhagyta az előző elemzési állapot commitolását és a munka folytatását. A commitált állapot fő korrekciói:
- A négy hullámforma-felvételt külön becsült, 4 010,9–4 011,8 µs periódussal kell illeszteni; a fázisillesztett móduszprofilok közti különbség a vizsgált kontrollpárokban CH4-re korlátozódik.
- A 30 lépéses CH5-LOW párteszt firmware-sorrendje a 73ca57c54a61b7b9bd7f989b40bb03a753aa9bef commit C++ pairForStep() függvényéből állítható vissza.
- A 30-as és a korai 42-es párteszt újraellenőrzött összevetése 18/30 pontos, nem üres címkeegyezést ad; a korábbi 25/30 állítás nem reprodukálható.
- A kijelzőt mindig teljes, háromkarakteres vektorként kell kezelni, a pontokkal és státuszjelzőkkel együtt. Másik karakterhez szükséges szegmens felvillanása nem automatikus hiba.
- A 60/180/210 kombinációs tesztek nyers CSV-i jelenleg nem érhetők el a vizsgált ágakon; csak a dokumentált összesítések és példák használhatók.

### Folytatás – GPIO10 és a pártesztek eltérései

A következő vizsgálat célja a 30-as CH5-LOW párteszt és a korai 42-es, hét GPIO-s párteszt közti eltérések okának szűkítése:
1. A 42 lépéses firmware 2d2fb875de verziójában ellenőrizni a GPIO10/CH5 meghajtását, az impulzusidőket, a többi GPIO Hi-Z állapotát és a lépéssorrendet.
2. Ugyanezeket összevetni a 30 lépéses firmware 73ca57c54a61b7b9bd7f989b40bb03a753aa9bef verziójával, amely GPIO10-et fix OUTPUT LOW állapotban tartja.
3. A közös 30 irányított pár 12 eltérő/hiányzó rekordját külön osztályozni: valódi, nem üres címkeellentmondás; üres CSV-mező; vagy a firmware-meghajtás eltérése által potenciálisan magyarázható eset.
4. Nem szabad az üres selected_elements mezőt none-nak tekinteni, és a GPIO10 hatását sem szabad bizonyítottnak venni pusztán a két mérés eltérése alapján.
5. A következtetést a 30-as teszt egyedi párjelöltlistájának, a korai 42-es CSV-nek és a CH5 korábbi, végig LOW hullámforma-megfigyelésének együtt értékelésével kell megfogalmazni.

A vizsgálat forrásai: stc1000-led-map.csv a main ágon; a 42-es firmware a 2d2fb875de commitban; a 30-as firmware a 73ca57c54a61b7b9bd7f989b40bb03a753aa9bef commitban; jelen dokumentum. A következő frissítésben a konkrét kódrészleteket és a CSV-lépésekhez rendelt fizikai GPIO-párokat kell rögzíteni.


## A 42-es és 30-as párteszt firmware-különbségei – 2026-12-02

A két firmware tényleges C++ meghajtását közvetlenül összevetettem a Git-előzményekben:
- 42-es teszt: commit 2d2fb875de, GPIO-sorrend {6,7,0,1,10,20,21}.
- 30-as teszt: commit 73ca57c54a61b7b9bd7f989b40bb03a753aa9bef, aktív GPIO-sorrend {6,7,0,1,20,21}, GPIO10 fix LOW.

### Három lényeges eltérés

1. **GPIO10 / CH5 állapota a közös 30 párnál.** A 42-es firmware-ben a hét vezeték közül csak az aktuális forrás és nyelő volt OUTPUT; az összes többi `INPUT`/Hi-Z állapotba került. Ezért a közös, CH5-öt nem tartalmazó 30 pár vizsgálatakor GPIO10 Hi-Z volt. A 30-as firmware `allLinesHiZ()` függvénye ezzel szemben minden lépésben GPIO10-et OUTPUT LOW állapotba állítja, és csak a másik hat vonal közül választ párt. Ez a legfontosabb topológiai különbség.
2. **Meghajtási idő.** A 42-es firmware `PULSE_PERIOD_US=10000` és `PULSE_ON_US=1000` értékekkel 1 ms aktív / 10 ms periódusú, kb. 10%-os impulzuskitöltést alkalmazott. A 30-as firmware statikus meghajtást használ: a forrás HIGH és a nyelő LOW a következő lépésig vagy STOP-ig aktív marad.
3. **Hi-Z vonalak előkészítése.** A 42-es firmware az összes vezetéket `INPUT` módba teszi. A 30-as firmware a hat scan-vonalnál `INPUT` után LOW kimeneti latch-et is ír, hogy a belső felhúzás ne legyen aktív; GPIO10 külön OUTPUT LOW.

Ezek a különbségek azt jelentik, hogy a 42-es és 30-as mérés nem tekinthető azonos elektromos feltételek mellett végzett ismétlésnek. A 42-es teszt közös párjai CH5 szabadon lebegő/nagyimpedanciás állapotában és rövid impulzusokkal futottak; a 30-as teszt CH5 LOW mellett, folyamatos páronkénti meghajtással.

### A 42 soros CSV közös párjainak újraosztályozása

A 42-es firmware `pairForStep()` képlete szerint a közös 30 pár fizikai sorrendje a 42 soros CSV-ben visszaállítható. A dokumentált 30-as CH5-LOW pártérképhez viszonyítva:
- **18/30** esetben egyezik pontosan a két mérésben rögzített, nem üres címke.
- **10/30** esetben a 42-es CSV `selected_elements` mezője üres; ezeket nem szabad none-ként vagy ellentmondásként kezelni.
- **2/30** esetben van valódi, nem üres címkeeltérés: GPIO7 → GPIO6 esetén a 42-es CSV `COOL`, míg a 30-as térkép `AUX1`; GPIO21 → GPIO20 esetén a 42-es CSV `D1_f`, míg a 30-as térkép `none`.

A fenti felosztás pontosítja a korábbi 12/30 „nem egyező vagy hiányzó” kategóriát: abból csak kettő tényleges, két nem üres címke közötti ellentmondás, tíz pedig üres 42-es rekord.

### Mit magyarázhat a különbség?

A két valódi eltérés elvileg összefügghet a CH5 eltérő állapotával, a 10%-os impulzus és a statikus meghajtás különbségével, illetve az eltérő mérési időponttal és kézi címkézéssel. A jelenlegi adatokból nem lehet szétválasztani, melyik tényező okozta a két címkeeltérést. Különösen nem bizonyított, hogy a GPIO10 valóban enable bemenet: a 30-as firmware megjegyzése ezt csak lehetséges funkcióként nevezi meg.

### Firmware-kezelőfelületi megjegyzés

A 30-as firmware HTML/JavaScript `driveInfo` felirata hibás osztásokat vegyít (`step/5` a CH-sorszámhoz, `step/6` a pinindexhez és a nyelő számításához). Emiatt a webes felirat egyes lépéseknél nem megbízható. Mindkét firmware esetén a fizikai pár hiteles forrása a C++ `pairForStep()` és az `/api/drive` válasz, nem a böngészős felirat. A 42-es firmware felirata is csak kezelőfelületi információ; a C++ párszámítás az irányadó.

### Következő munkafolyamat

1. A GPIO10/CH5 szerepét külön hipotézisként kezelni: a meglévő adatok alapján a 30-as tesztben fix LOW, a korai 42-es teszt közös párjainál Hi-Z volt; ebből még nem következik enable funkció.
2. A két valódi címkeeltérést (GPIO7→GPIO6: COOL/AUX1; GPIO21→GPIO20: D1_f/none) összevetni a hullámforma-felvételek CH5 állapotával és az adott hőmérséklet teljes kijelzőképével, ha rendelkezésre áll ilyen metaadat.
3. Ha új mérés lehetséges, azonos impulzusidővel külön futtatni a közös párokat CH5 Hi-Z és CH5 LOW állapotban; külön kísérletben összehasonlítani a pulzált és statikus meghajtást. Egy változót szabad egyszerre módosítani.
4. A 30-as webes `driveInfo` hibás feliratát a jövőbeli firmware-verzióban a C++ `pairForStep()` logikájával egyező képletre javítani, hogy a mérési napló lépésszáma és a felhasználói felirat ne térhessen el.
5. A teljes háromkarakteres célvektor és a több-GPIO-s megfigyelt elemhalmazok együttes értékelését folytatni; a jelenleg hiányzó 60/180/210 nyers CSV-ket nem szabad rekonstruáltnak feltüntetni.


## A jelenlegi 180 lépéses firmware ellenőrzése és a hat-GPIO-s teszt hiánya – 2026-12-02

A main ág aktuális `esp32c3_led_mapper/esp32c3_led_mapper.ino` fájlját közvetlenül ellenőriztem. A firmware `quintForStep()` függvénye pontosan a dokumentált 180 állapotot állítja elő:
- scan GPIO-sorrend: {6,7,0,1,20,21};
- `groupIndex = step / 30`, tehát hat, egyenként 30 lépéses blokk;
- blokkonként az adott indexű GPIO marad Hi-Z, a másik öt aktív;
- `highMask = (step % 30) + 1`, így az öt aktív GPIO 1–30 közötti maszkjai futnak; a 0 (mind LOW) és a 31 (mind HIGH) kimarad;
- GPIO10 / CH5 minden lépésben OUTPUT LOW;
- a meghajtás statikus, a következő lépésig vagy STOP-ig tart.

A kezelőfelület az aktuális lépéshez a HIGH, LOW és Hi-Z GPIO-kat közvetlenül a fenti képletből írja ki. Ez a 30-as firmware hibás `driveInfo` feliratával ellentétben konzisztens a C++ lépésszámítással.

### Mit fed le, és mit nem fed le a 180 lépéses mérés?

A 180-as teszt minden olyan ötös csoportot megvizsgál, amelyben a hat scan GPIO közül pontosan egy Hi-Z. Nem vizsgálja azonban azt az esetet, amikor mind a hat scan GPIO egyszerre OUTPUT. A hat aktív vonal összes vegyes HIGH/LOW állapota:

- 2^6 = 64 teljes bináris állapot;
- a mind LOW és mind HIGH állapot elhagyásával 62 vegyes állapot.

Ez a 62 állapot új, nem redundáns tesztosztály a 180-as ötös méréshez képest: itt nincs Hi-Z scan-vonal, tehát a hat vonal mindegyikének van meghatározott HIGH vagy LOW kimeneti állapota. Ezzel vizsgálható, hogy a teljes hatvonalas meghajtás létrehoz-e olyan LED-elemhalmazokat, amelyek az öt aktív vonal + egy Hi-Z tesztben nem jelentek meg.

**Korlát:** a 62 állapot kimeneteit nem lehet a jelenleg elérhető dokumentációból megjósolni. A 180-as mérés több elemes eredményeiből nem szabad a hat-GPIO-s viselkedést lineárisan vagy egyszerű unióval extrapolálni. A hat-GPIO-s tesztet új mérésként kell kezelni, a CH5 fix LOW feltételt változatlanul tartva, és az eredeti vezérlő kimeneteinek csatlakoztatottságát külön dokumentálva.

### Következő munkafolyamat

1. A hat-GPIO-s, 62 állapotú teszt firmware-sorrendjét megtervezni a meglévő 180-as kód konzisztens mintájára: hat kimenet, 1–62 maszkok, a mind LOW és mind HIGH állapot kihagyásával; CH5 továbbra is fix LOW.
2. A teszt előtt tisztázni és rögzíteni az eredeti STC1000 hét jelvezetékének csatlakoztatottságát, valamint a kijelző áramkorlátozásának és a meghajtás biztonságának feltételeit. Ne induljon hosszú statikus teszt ellenőrizetlen áramkorlátozással.
3. Az új CSV minden sorához megőrizni a teljes kijelzőelem-halmazt, az üres és explicit none állapotokat külön kezelve.
4. A 62 állapot eredményeit a 30-as párteszt és a 60/180/210 tesztek dokumentált eredményei mellé, külön mérési sorozatként illeszteni; a teljes háromkarakteres célvektor maradjon az értékelés alapja.
5. A hat-GPIO-s tesztből csak ténylegesen megfigyelt kombinációkra szabad következtetni; a hiányzó nyers 60/180/210 CSV-k továbbra sem tekinthetők elérhetőnek.


## 62 állapotú, hat aktív GPIO-s firmware elkészült – 2026-12-02

A felhasználó kérésére elkészült és a `main` ágra került az új teljes hatvonalas kombinációs teszt:
- Fájl: `esp32c3_led_mapper/esp32c3_led_mapper.ino`
- Firmware commit: `5ab15968e57177b310a7bc9987c0a36f91e2ce4e` (`5ab1596`)
- A hat aktív vonal sorrendje változatlan: GPIO `{6, 7, 0, 1, 20, 21}` = CH1–CH4, CH6–CH7.
- GPIO10 / CH5 végig OUTPUT LOW; nincs benne a 6 bites maszkkombinációkban.
- A 62 tesztlépés a 6 bit összes nem homogén maszkja: `highMask = step + 1`, azaz `1..62`. A `0b000000` (mind LOW) és `0b111111` (mind HIGH) állapot kimarad. Ez 62 állapot, mindegyikben legalább egy HIGH és legalább egy LOW.
- Aktív lépésben mind a hat scan GPIO OUTPUT. A kód először beállítja a kimeneti latch-eket, majd OUTPUT módba teszi a hat vonalat. Következő lépéskor előbb mind a hat scan vonal Hi-Z állapotba kerül, CH5 pedig fix LOW marad.
- A webes kezelőfelület 62 lépést mutat, a HIGH/LOW GPIO-listákat automatikusan jeleníti meg, és külön localStorage kulcsot használ: `stc1000-led-mapper-six-line-all-mixed-masks-v1`, így nem keveri össze a korábbi 180 lépéses adatokkal.
- Az API a `step=0..61` tartományt fogadja; a STOP a hat scan vonalat Hi-Z-re teszi, CH5 LOW marad.

### Ellenőrzés és korlátok
A commit utáni GitHub-visszaolvasás megerősítette: 62-es lépéshatár, `step+1` maszkképzés, mind a hat GPIO OUTPUT módba állítása, 62 lépéses UI, és a régi `quintForStep` függvény eltávolítása. Ez forráskód-ellenőrzés, nem fordítás és nem hardveres validáció; a firmware-t ESP32-C3-on még le kell fordítani és óvatosan tesztelni.

**Biztonsági megjegyzés:** a 62 állapot mind a hat scan vonalat egyszerre hajtja HIGH/LOW kimenetként. Ezt csak az eredeti vezérlő kimeneteiről leválasztott kijelzőn szabad kipróbálni. Első futtatáskor korlátozott táplálással/áramfelügyelettel és hőmérséklet-ellenőrzéssel induljon; a korábbi megaohmos VCC/GND mérés önmagában nem bizonyítja az egyidejű GPIO-meghajtás biztonságát.

### Következő munkafolyamat
1. A 62 állapotú firmware lefordítása ESP32-C3 SuperMini célra, a `p.c` Wi-Fi deklarációival.
2. Ellenőrizni, hogy a web UI minden lépésnél a helyes HIGH/LOW pinlistát mutatja, és a STOP mind a hat scan GPIO-t Hi-Z-re teszi.
3. Az eredeti STC1000 vezérlőt leválasztva, áramfelvételt figyelve futtatni a 62 lépést, majd a teljesen megvilágított elemlistákat exportálni.
4. Az eredményeket három karakter, tizedespontok, fokjel, °C és AUX/Cool/Heat/Set jelzők együttes vektoraként elemezni; tilos az egyes számjegyeket izoláltan minősíteni.
5. A hatvonalas eredményeket a korábbi 30/60/180/210 tesztek dokumentált adataival összevetni, és külön jelezni, ha valamely régi nyers CSV hiányzik.


## Hat aktív GPIO – 62 állapotú mérés első eredményei (2026-12-02)

A felhasználó megadta a teljes, 62 soros kézi címkézési exportot (step, special, selected_elements, updated_at). A firmware sorrendje a 5ab15968e57177b310a7bc9987c0a36f91e2ce4e commit alapján:
- bit0..bit5 = GPIO {6, 7, 0, 1, 20, 21}, azaz CH1, CH2, CH3, CH4, CH6, CH7;
- a lépésszám 1..62 közvetlenül a HIGH-maszk értéke (highMask = step);
- mind a hat scan GPIO aktív OUTPUT, CH5/GPIO10 fix OUTPUT LOW.

### A 62 sorban megfigyelt szegmensek és egyéb elemek

A megadott CSV összes címkéjének uniója alapján:

| Karakter | Megfigyelt szegmensek | Nem szereplő szegmensek |
|---|---|---|
| D1 | a, b, c, e, f, g | d |
| D2 | a, b, d, f, g | c, e |
| D3 | b, c, d, e, f, g | a |

További megfigyelt elemek: D1_dp, D2_dp, unit_degree, AUX1, AUX2, AUX3.

A megadott 62 sorban nem szerepel: D1_topdot, D3_dp, unit_C, AUX4, továbbá Cool, Heat és Set címke sem. Ezek hiánya kizárólag erre a 62 állapotra és a felhasználó címkézésére vonatkozik; nem bizonyítja, hogy az elemek fizikailag nem vezérelhetők.

### Első értelmezés

1. A hatvonalas, minden scan GPIO-t OUTPUT-ra állító teszt több olyan kombinált szegmensállapotot adott, amelyet nem szabad az egyedi két-GPIO-s pártérképre redukálni. A korábbi párteszt hiányzó szegmensei nem jelentik azt, hogy többvonalas meghajtással sem érhetők el.
2. D1-en a d, D2-n a c és e, D3-on az a szegmens nem került feljegyzésre. Ezek célzott ellenőrzést igényelnek, de egyelőre csak nem megfigyelt státuszt kaphatnak.
3. D1_dp és D2_dp megjelent, D3_dp nem. A fokjel megjelent, a Celsius-jel nem.
4. AUX1–AUX3 megjelent, AUX4 nem. Cool/Heat/Set külön címke nem szerepel a 62 sorban.
5. A sorokban gyakori a több karakter szegmenseinek együttes megjelenése. Ez nem automatikusan áthallási hiba: a cél az egész háromkarakteres kijelzőkép, a pontok és a státuszjelzők együttes előállítása. Egy másik karakterben szükséges szegmens megjelenését nem szabad önmagában hibának minősíteni.

### Adatminőség és korlátozások

- A felhasználó által megadott export 62 sort tartalmaz, a special mező minden sorban üres, a selected_elements mező minden sorban legalább egy címkét tartalmaz.
- Ez az elemzés a címkék unióját rögzíti; nem állítja, hogy bármelyik állapot önmagában teljes számjegyet vagy teljes kijelzőképet rajzol ki.
- A 62 állapotú firmware forráskódja commitolva van, de a korábbi státusz szerint a fordítás és a hardveres validáció külön ellenőrzendő.
- A korábbi mérésekkel való számszerű, sorszintű összehasonlításhoz a korábbi 30/60/180/210 tesztek hiányzó nyers CSV-it nem szabad rekonstruáltnak feltüntetni.

### Következő konkrét munkafolyamat

1. A 62 soros exportot külön nyers CSV-fájlként archiválni, változatlanul megőrizve a felhasználó által megadott lépéseket, címkéket és időbélyegeket.
2. A firmware bitmaszkja alapján minden lépéshez hozzárendelni a hat GPIO HIGH/LOW állapotát.
3. A teljes megfigyelt LED-halmazokból célvektorokat képezni: (D1, D2, D3 szegmensei, pontok, fok/C, AUX1–AUX4, Cool/Heat/Set). Az elemzésnél a három karaktert mindig együtt kell kezelni.
4. Megvizsgálni, hogy a 62 állapot önállóan vagy gyors váltogatásban milyen teljes, kívánt kijelzőképeket tud lefedni; külön jelölni a nem megfigyelt D1_d, D2_c/e, D3_a, D3_dp és egyéb elemeket.
5. A mérés topológiáját ismét ellenőrizni: az eredeti vezérlő kimeneteinek csatlakoztatottsága és a kijelző leválasztottsága alapvetően befolyásolja, hogy az eredmény a kijelző saját hálózatát vagy a teljes összekötött rendszert írja-e le.


## A 62 állapotú mérés bitmaszk- és irányított pár elemzése – 2026-12-02

A felhasználó 62 soros exportját a firmware maszk-képzésével összerendeltem. Az 1-indexelt CSV-lépés egyben a HIGH-maszk decimális értéke: `highMask = step`. A bitkiosztás: bit0=GPIO6/CH1, bit1=GPIO7/CH2, bit2=GPIO0/CH3, bit3=GPIO1/CH4, bit4=GPIO20/CH6, bit5=GPIO21/CH7. A 0 és 63 maszk kimarad; a többi 62 állapotban mind a hat GPIO OUTPUT.

### Irányított HIGH→LOW feltételek

A 62 megfigyelés mindegyike különböző teljes címkehalmazt tartalmazott (62/62 egyedi kombináció). A 62 megfigyelést címkénként végigvizsgálva több LED-nél pontosan egy irányított GPIO-pár feltétele rajzolódik ki: a forrás GPIO HIGH, a nyelő GPIO LOW, miközben a másik négy GPIO tetszőleges állapotú. Az alábbi 16 megfeleltetés mind a 16 lehetséges, az adott párt tartalmazó maszknál megjelent, és más maszkban nem jelent meg:

| HIGH GPIO | LOW GPIO | Elem |
|---:|---:|---|
| 6 | 7 | AUX2 |
| 7 | 6 | AUX1 |
| 7 | 0 | unit_degree |
| 7 | 1 | D1_dp |
| 0 | 1 | D2_dp |
| 0 | 20 | D2_b |
| 0 | 21 | D1_e |
| 1 | 0 | D3_f |
| 1 | 20 | D2_a |
| 1 | 21 | D1_b |
| 20 | 0 | D2_g |
| 20 | 1 | D2_f |
| 20 | 21 | D1_a |
| 21 | 0 | D1_c |
| 21 | 1 | D1_g |
| 21 | 20 | D1_f |

Négy további címke közel ugyanilyen párfeltételt követ, de hiányos vagy rendellenes rekorddal:
- GPIO7→GPIO20: D2_d 15/16 megfelelő maszkban; a 46. lépésből hiányzik.
- GPIO0→GPIO7: AUX3 15/16; az 5. lépésből hiányzik.
- GPIO1→GPIO7: D3_e 14/16; a 9. és 44. lépésből hiányzik.
- GPIO21→GPIO7: D3_d 14/16; a 33. és 44. lépésből hiányzik.
- D3_f a GPIO1→GPIO0 pár mind a 16 maszkjában megjelenik, de a 44. lépésben pluszban is feljegyezték, amikor ez a pár nem aktív.
- D3_g kizárólag a 44. lépésben szerepel; egyetlen előfordulásból nem rendelhető hozzá megbízható pár.

Ez a struktúra **erős bizonyíték Charlieplexing-szerű, irányított LED-mátrixra**: az egyes elemek jellemzően egy GPIO HIGH és egy másik GPIO LOW állapotához kötődnek. Ez nem bizonyítja önmagában a teljes kijelző leválasztott belső kapcsolását, mert a korábbi mérési topológia és az eredeti vezérlő kimeneteinek csatlakoztatottsága továbbra is befolyásoló tényező lehet.

### Eltérés a korábbi 30-as párteszttől

A 62 állapotú mérés megerősíti a korábbi 30-as pártérkép több megfeleltetését, és újra előhozza a D1_f elemet a GPIO21→GPIO20 párnál. Ez utóbbi a korai 42-es teszttel egyezik, a 30-as CH5-LOW teszt „none” eredményével viszont nem.

Ugyanakkor több korábbi pártesztben feljegyzett elem nem jelenik meg a 62 sorban, például a D3_b (GPIO6→GPIO1), D3_c (GPIO6→GPIO0 vagy GPIO6→GPIO21), D2_e (GPIO6→GPIO20), unit_C (GPIO20→GPIO7) és D3_dp (korábban több párhoz rendelve). Ezeket nem szabad automatikusan érvénytelennek nyilvánítani: a két-GPIO-s mérésben a többi scan-vonal Hi-Z volt, míg a 62 állapotban mind a hat scan-vonal aktív OUTPUT. A két meghajtási topológia nem azonos.

### Teljes számjegyek elérhetősége a 62 állapot címkeuniójából

A megfigyelt szegmens-unió:
- D1: a,b,c,e,f,g; hiányzik d.
- D2: a,b,d,f,g; hiányzik c és e.
- D3: b,c,d,e,f,g; hiányzik a.

A szabványos hétszegmenses számjegyek szükséges szegmenskészleteivel összevetve:
- D1-en a jelenleg megfigyelt készletből az 1, 4 és 7 teljesíthető.
- D2-n a 0–9 közül egyik sem teljesíthető, mert minden szabványos számjegyhez kell legalább az egyik hiányzó c vagy e szegmens.
- D3-on az 1 és 4 teljesíthető.

Ezért **a jelenleg rögzített 62 állapot címkéi alapján teljes háromjegyű decimális kijelzés még nem állítható elő**: a középső D2 karakterből hiányzik legalább egy szükséges szegmens minden számjegyhez. Ez nem bizonyítja, hogy a D2_c/D2_e fizikailag nem vezérelhető; csak azt, hogy ebben a 62 állapotban nem lett feljegyezve. Egyetlen állapotokból álló gyors sorozat sem tud olyan elemet előállítani, amely egyik állapot címkéi között sem szerepel.

### Következő munkafolyamat

1. A D2_c és D2_e célzott ellenőrzése, különösen a korábbi GPIO6→GPIO20 / D2_e megfigyelés ellentmondásának feloldása.
2. A D3_b, D3_c, D3_dp és unit_C korábbi párteszt-eredményeinek ellenőrzése az eredeti firmware-sorrend és a CH5 állapotának figyelembevételével.
3. Ha a 62 állapotú firmware-rel ismételhető mérés lehetséges, a címkéket legalább a kritikus hiányzó elemeknél külön ellenőrizni; a 44. lépés D3_f/D3_g anomáliáját is megismételni.
4. A következő célzott tesztben lehetőleg egyetlen változót módosítani: például az adott két GPIO HIGH/LOW párját megtartva a többi négy GPIO állapotát vagy Hi-Z állapotát összehasonlítani.
5. A teljes háromkarakteres célvektor és az összes pont/státuszjelző maradjon az értékelés egysége; másik karakterben szükséges szegmens nem minősíthető hibának önmagában.



## A 62 állapotú firmware webes felületének konzisztencia-javítása – 2026-12-02

A `main` ág aktuális firmware-forrásának ellenőrzésekor a hardveres meghajtás már helyesen a hat aktív GPIO 62 vegyes maszkját használta, de két kezdeti UI-felirat a korábbi öt-GPIO-s tesztből maradt vissza:
- a `driveInfo` kezdeti szövege tévesen hat öt-GPIO-csoportról és 30 mintáról beszélt, továbbá Hi-Z scan vonalat említett;
- a mentési számláló kezdeti HTML-szövege `0 / 210` értéket mutatott.

A két szöveget javítottam:
- a meghajtási tájékoztató most egyértelműen hat scan GPIO 62 vegyes HIGH/LOW állapotát írja le, mind a hat vonal aktív OUTPUT, CH5/GPIO10 fix LOW;
- a kezdeti mentési számláló most `0 / 62`.

Firmware módosítás commitja: `4979edffe8547d07f916c4c5604bfe314b8ba005` (`4979edf`).
Fájl: `esp32c3_led_mapper/esp32c3_led_mapper.ino`.

A forrásellenőrzés során megerősítve:
- `LINE_COUNT = 6` és `DISPLAY_PINS = {6, 7, 0, 1, 20, 21}`;
- `maskForStep()` csak 0..61 indexet fogad el, és `step + 1` maszkot képez, tehát a fizikai maszkok 1..62;
- `selectDriveStep()` minden érvényes lépésben mind a hat scan GPIO-t OUTPUT-ra kapcsolja;
- a `GPIO10` / CH5 fix LOW marad;
- a webes `TOTAL_STEPS` értéke 62, a léptetés és az API indexelése 0-indexelt.

Ez a módosítás csak a félrevezető kezdeti feliratokat javította; a meghajtási logikát nem változtatta. A firmware továbbra sincs ebben a munkamenetben Arduino/ESP32-C3 fordítással vagy hardveres méréssel validálva.

### Következő munkafolyamat

1. A friss firmware fordítása a tényleges ESP32-C3 SuperMini és Arduino-ESP32 core 3.x célra, a `p.c` Wi-Fi konfigurációs fájllal.
2. A webes UI-n ellenőrizni, hogy 1/62-től 62/62-ig helyes a HIGH/LOW lista, a számláló 62-es maximumot mutat, és a STOP után a hat scan GPIO Hi-Z, CH5 pedig LOW.
3. A D2_c/D2_e és a korábban pártesztben megfigyelt D3_b, D3_c, D3_dp, unit_C elemek célzott megismétlése, az eredeti vezérlő kimeneteinek leválasztását és a meghajtás áramkorlátait előzetesen ellenőrizve.
4. A teljes háromkarakteres kijelzőképet és az összes pont/státuszjelzőt együtt értékelni; egyetlen karakter különálló szegmenskészlete alapján ne minősítsünk kombinációt hibásnak.
5. A teljes nyers 62 soros CSV-t archiválni, ha a felhasználó ismét megadja; a jelenlegi dokumentációs összesítésből nem szabad hiányzó nyers sorokat rekonstruáltnak állítani.


## Célzott, kétvonalas izolált párteszt firmware – 2026-12-02

A D2_e ellentmondásának (korábbi 30-as pártesztben GPIO6→GPIO20 mellett megjelent, a 62 állapotú mérésben nem szerepelt) és a D2_c ismeretlen meghajtási útjának célzott vizsgálatához új, külön firmware készült.

- Fájl: `esp32c3_led_mapper_targeted/esp32c3_led_mapper_targeted.ino`
- Alap firmware commit: `36cfd3e92401a0975253b1b2334364b99cd3c74c`; IP-cím soros monitorra írásának javítása: `05d2778ecfb3fda09961af3e94d02a2ed32d72cd`
- Külön könyvtárban van; a meglévő 62 lépéses firmware-t nem írja felül.
- 30 irányított párt vizsgál: minden forrás GPIO HIGH, minden másik GPIO közül pontosan egy LOW.
- A maradék négy scan GPIO minden lépésben INPUT/Hi-Z.
- GPIO10 / CH5 fix OUTPUT LOW.
- A kimeneti latch-eket a két pin OUTPUT-ra kapcsolása előtt állítja be.
- Webes felülete a meglévő kijelző-rajzot és címkéző/export funkciót használja, de külön localStorage kulccsal: `stc1000-led-mapper-targeted-pair-isolation-v1`.
- 0..29 API indexek; a 30 lépéses UI minden irányított párhoz kiírja a HIGH, LOW és Hi-Z GPIO-kat.
- A STOP mind a hat scan GPIO-t Hi-Z állapotba teszi, CH5 LOW marad.

### Mit kell vele csinálni

1. A repóból töltsd le a `esp32c3_led_mapper_targeted` könyvtárat, és Arduino IDE-ben nyisd meg a `esp32c3_led_mapper_targeted.ino` fájlt. A `p.c` Wi-Fi konfigurációs fájlt ugyanabba a sketch könyvtárba másold be.
2. Válaszd ki az ESP32-C3 SuperMini lapot és a megfelelő portot, majd fordítsd le és töltsd fel.
3. **Ne indítsd el a mérést, amíg az eredeti STC1000 vezérlő kimenetei elektromosan össze vannak kötve az ESP32 által hajtott vonalakkal, vagy nem bizonyított, hogy nagyimpedanciásak.** A korábbi dokumentáció szerint a hét eredeti jelvezeték csatlakoztatva maradt, és a felhasználó korábban azt jelezte, hogy nem tudja őket leválasztani. Két kimenet egyidejű, ellentétes meghajtása is okozhat kimeneti fokozat-károsodást. A CH5 fix LOW beállítása sem bizonyítja, hogy az eredeti vezérlő kimenete biztonságosan elviseli ezt.
4. Ha a vonalak biztonságosan izoláltak, csatlakozz a `STC1000-LED-Mapper` Wi-Fi hálózathoz (jelszó: `stc1000test`), és nyisd meg a `http://192.168.4.1` címet. Ha a `p.c` fájlban beállított otthoni Wi-Fi-hez csatlakozik, nyisd meg a 115200 baud sebességű soros monitort; a firmware kiírja a használható IP-címet.
5. A 30 pár mindegyikénél várd meg, amíg a kijelző stabilan beáll, és jelöld be az összes világító elemet a rajzon. A három számjegyet, a pontokat és minden státuszjelzőt együtt rögzítsd. Ha semmi nem világít, használd a „Semmi nem világít” gombot; ne hagyd üresen a sort.
6. A 30. lépés után exportáld a CSV-t, és küldd vissza. Különösen fontos a 4. lépés (GPIO6 HIGH → GPIO20 LOW), ami a korábbi D2_e megfigyelés célzott ismétlése.
7. Ha bármelyik állapotnál rendellenes áramfelvétel, melegedés vagy bizonytalan viselkedés jelentkezik, azonnal nyomd meg a GPIO STOP gombot, majd kapcsold le a tápot.

### Mit fog eldönteni a mérés

- Ha a GPIO6→GPIO20 pár ismét D2_e-t gyújt, akkor a korábbi kétvonalas eredmény reprodukálható, és a 62-es mérés eltérése a többi négy scan GPIO aktív meghajtásával vagy a mérési körülményekkel függhet össze.
- Ha nem gyújt D2_e-t, akkor a korábbi párteszt eredménye nem reprodukálódott; a kábelezést, a mérési topológiát és a címkézést kell újra ellenőrizni.
- A többi 29 irányított pár új, egységes Hi-Z háttér mellett rögzített kontrolladatot ad. Ha D2_c valamelyik egyedi párból előállítható, ez a mérés megmutatja a jelölt párt. Ha egyikben sem jelenik meg, az még nem bizonyítja, hogy csak többvonalas kombinációval vezérelhető.
- Ez a teszt nem próbálja ki a 62-féle hatvonalas kombinációt újra; célja kifejezetten az egyedi, kétvonalas meghajtás izolált ellenőrzése.

### Validációs státusz

A létrehozott fájlt GitHubról visszaolvastam; ellenőriztem a 30 lépéses határt, a párok képletét, a négy Hi-Z vonalat, az egyedi tárolókulcsot és a biztonsági figyelmeztetést. Arduino-fordítás és hardveres próba még nem történt.


## Célzott, kétvonalas párizolációs mérés – eredmény (2026-12-02 12:01–12:02)

A felhasználó megadta a célzott firmware mind a 30 lépésének CSV-exportját. A nyers adat változatlanul archiválva:
- `measurements/2026-12-02_targeted_pair_isolation_30.csv`
- A tesztelt firmware: `esp32c3_led_mapper_targeted/esp32c3_led_mapper_targeted.ino`
- GPIO-sorrend: `{6, 7, 0, 1, 20, 21}`; minden lépésben egy forrás HIGH, egy nyelő LOW, a maradék négy scan GPIO Hi-Z; GPIO10/CH5 fix OUTPUT LOW.
- A firmware párosítási képlete: `sourceIndex = floor(stepIndex/5)`; `offset = stepIndex % 5`; `sinkIndex = offset >= sourceIndex ? offset+1 : offset`.

### A 30 lépés címkézett eredménye

| Lépés | HIGH GPIO | LOW GPIO | Megfigyelt címke |
|---:|---:|---:|---|
| 1 | 6 | 7 | AUX2 |
| 2 | 6 | 0 | nincs kijelölve |
| 3 | 6 | 1 | nincs kijelölve |
| 4 | 6 | 20 | nincs kijelölve |
| 5 | 6 | 21 | nincs kijelölve |
| 6 | 7 | 6 | AUX1 |
| 7 | 7 | 0 | unit_degree |
| 8 | 7 | 1 | D1_dp |
| 9 | 7 | 20 | D2_d |
| 10 | 7 | 21 | nincs kijelölve |
| 11 | 0 | 6 | nincs kijelölve |
| 12 | 0 | 7 | AUX3 |
| 13 | 0 | 1 | D2_dp |
| 14 | 0 | 20 | D2_b |
| 15 | 0 | 21 | D1_e |
| 16 | 1 | 6 | nincs kijelölve |
| 17 | 1 | 7 | D3_e |
| 18 | 1 | 0 | D3_f |
| 19 | 1 | 20 | D2_a |
| 20 | 1 | 21 | D1_b |
| 21 | 20 | 6 | nincs kijelölve |
| 22 | 20 | 7 | nincs kijelölve |
| 23 | 20 | 0 | D2_g |
| 24 | 20 | 1 | D2_f |
| 25 | 20 | 21 | D1_a |
| 26 | 21 | 6 | nincs kijelölve |
| 27 | 21 | 7 | D3_d |
| 28 | 21 | 0 | D1_c |
| 29 | 21 | 1 | D1_g |
| 30 | 21 | 20 | D1_f |

### Értelmezés

- A mérés 20 lépésében van legalább egy kijelölt elem, 10 lépésben nincs kijelölés.
- **Adatminőségi korlátozás:** mind a 10 üres rekordban a `special` mező is üres. A firmware külön `special=none` értéket ír, ha a felhasználó a „Semmi nem világít” gombot használja. Mivel ez itt nem történt meg, az üres sorokat nem szabad bizonyított negatív megfigyelésként kezelni; csak „nem lett elem kijelölve” jelentésük van.
- A 62 állapotú mérésből levezetett 16 teljes, irányított HIGH→LOW pár-hozzárendelés mindegyike újra megjelent a célzott pártesztben.
- A részleges/hiányos 62-es mintázatok közül a GPIO7→GPIO20 / D2_d (9. lépés), GPIO1→GPIO7 / D3_e (17. lépés), GPIO21→GPIO7 / D3_d (27. lépés) is megjelent.
- A GPIO21→GPIO20 párnál a D1_f a célzott teszt 30. lépésében megjelent. Ez megerősíti a 62 állapotú mérés ugyanezen irányra vonatkozó címkéjét, és ellentmond a korábbi 30-as párteszt „none” címkéjének. A két mérés közti eltérés oka egyelőre nem ismert.
- A korábbi 30-as pártesztben említett D2_e, D3_b, D3_c, D3_dp és unit_C ebben az exportban nem szerepel. Az üres rekordok miatt ez nem bizonyítja, hogy ezek a párok nem gyújtottak ki LED-et; csak azt, hogy az exportban nem lett ilyen címke rögzítve.
- A pozitív címkéket megerősítő kontrolladatként lehet használni. A teljes háromkarakteres kijelzőképet és a pontokat/státuszjelzőket továbbra is együttesen kell értékelni.

### Következő munkafolyamat

1. A D1_f GPIO21→GPIO20 eredményt ismételd meg legalább néhányszor, és minden üresnek látszó párnál használd a „Semmi nem világít” gombot, ha valóban semmi nem világít.
2. Ha a korábbi D2_e / D3_b / D3_c / D3_dp / unit_C párok célzott megismétlése szükséges, csak teljesen azonos, dokumentált kábelezési és leválasztási feltételek mellett hasonlítsuk össze őket.
3. A célzott párteszt pozitív eredményeit egyelőre erősítsük meg a 62-es maszkos teszttel; a kétféle meghajtási mód eltérő, ezért az eltéréseket ne mossuk össze.
4. A következő nagyobb feladat a teljes kijelző kívánt képeinek (három számjegy, pontok és összes jelző együtt) olyan meghajtási állapotokra bontása, amelyek váltogatásával a kijelző a kívánt képet mutathatja.


## Mérési címkézés pontosítása: halványan világító LED-ek – 2026-12-02

A felhasználó jelezte, hogy az utóbbi mérésekben többnyire csak a vakítóan erős LED-eket jelölte be; a halványan világító elemeket nem tekintette világítónak. Korábbi méréseknél előfordulhatott, hogy ezeket mégis kijelölte. A halvány elemek tehát fizikailag jelen lehettek akkor is, ha a CSV-ben nem szerepelnek.

### Következmények az eddigi adatokra

- A címkézett LED-halmaz nem feltétlenül a teljes optikai kimenetet tartalmazza; a korábbi és újabb adatsorok között eltérhetett a felhasználó által alkalmazott fényerő-küszöb.
- Az üres rekord nem tekinthető bizonyított „semmi nem világít” állapotnak, és még az explicit none címke is csak a méréskori megfigyelési küszöb mellett értelmezhető.
- A korábbi párok közötti eltérések (különösen D1_f GPIO21→GPIO20 esetén) származhatnak a halvány fény következetlen címkézéséből is; ez egy lehetséges magyarázat, nem bizonyított ok.
- A halvány fény nem automatikusan mérési zaj: lehet valós, több LED-en vagy parazita áramúton átfolyó kisebb áram, ezért külön adatként meg kell őrizni.

### Új adatfelvételi szabály

A további teszteknél ne egyetlen „világít/nem világít” címkézést használjunk. Minden látható elemet rögzítsünk, és adjunk neki fényerő-osztályt:
- `bright`: erős, egyértelmű fény;
- `dim`: halvány, de látható fény;
- `off`: nem látható fény.

Az egyes állapotok teljes kijelzőképét együtt rögzítsük (D1, D2, D3, pontok és minden jelző). Ha egy LED kétes, jelöljük `uncertain` megjegyzéssel ahelyett, hogy automatikusan kihagynánk.

### Következő munkafolyamat

1. A következő mérés előtt egyeztessünk és tartsunk végig azonos fényerő-küszöböt.
2. A következő adatfelvételhez módosítsuk a felületet úgy, hogy ugyanaz az elem külön „erős” és „halvány” állapotban legyen jelölhető, vagy vezessünk be külön fényerő-osztályozó mezőt.
3. A korábbi CSV-ket ne írjuk át emlékezetből; a régi címkéket őrizzük meg eredeti formájukban, és ezt a megfigyelési bizonytalanságot kapcsoljuk hozzájuk.
4. A következő elemzésben a bright és dim címkéket külön vizsgáljuk. A teljes háromkarakteres kijelzővektor maradjon az értékelés alapja.


## A Charlieplexing-hipotézis kritikus újraértékelése – 2026-12-02

A felhasználó jogosan megkérdőjelezte, hogy az eredeti kontroller valóban egyszerű, egy HIGH és egy LOW vezetékkel meghajtott irányított LED-párokként működteti-e a kijelzőt. Az eddigi következtetés túl erősen támaszkodott a páronkénti megfeleltetésekre; a Charlieplexing-szerű viselkedés továbbra is lehetséges, de nem kezelhető igazolt fő modellként.

### Miért nem elég a 30 pár eredménye?

- Hat aktív vezeték mellett 6 × 5 = 30 irányított HIGH→LOW pár van. A célzott pártesztben 20 lépéshez került címke, 10 lépésben nem történt kijelölés. Mivel ezekben az üres sorokban a `special` mező is üres volt, a 10 pár nem tekinthető bizonyítottan negatívnak.
- A felhasználó pontosítása szerint az utóbbi mérésekben többnyire csak az erős fényeket jelölte; a halvány fények száma azonban a felhasználó megítélése szerint nem volt olyan nagy, hogy önmagában megmagyarázza az összes hiányzó kombinációt. Ezt az ellenvetést nyitva kell hagyni, nem szabad minden eltérést a fényerő-küszöbre visszavezetni.
- A célzott firmware mesterségesen egyetlen HIGH, egyetlen LOW és négy Hi-Z állapotot állított elő. Ez csak azt vizsgálta, hogy a kijelző és a továbbra is csatlakoztatott eredeti vezérlő ebben a mesterséges állapotban mit mutat. Nem bizonyítja, hogy az eredeti kontroller is így hajtja a kijelzőt.
- A 62 állapotú mérésben a többi négy scan vezeték is aktív OUTPUT volt; a 30-as célzott pártesztben ezek Hi-Z állapotban voltak. A két mérés topológiája tehát eltér, és a két adatsor közötti egyezés nem bizonyítja azonos eredeti meghajtási elv használatát.

### Nyitva tartandó alternatívák

1. Egyszerű irányított pár-/Charlieplexing-hálózat, amelyben nem minden lehetséges párhoz tartozik külön LED.
2. Többvonalas meghajtás: egyes LED-ek csak több HIGH és LOW vezeték együttes állapotában kapnak megfelelő áramot.
3. Multiplexelt, időben váltakozó meghajtás, ahol a vonalak szerepe és kombinációja fázisonként változik.
4. A kijelző saját hálózatának és a továbbra is csatlakoztatott eredeti kontroller kimeneti fokozatainak kölcsönhatása, amely az ESP32 mesterséges tesztállapotaiban is befolyásolja a megfigyelést.

Ezek közül jelenleg egyik sem bizonyított teljes modell. A korábbi 62 állapotú adatokban látott 16 stabil HIGH→LOW címke-hozzárendelés valós mintázat, de önmagában nem elég a teljes meghajtási topológia azonosítására.

### Módosított következtetés

A jelenlegi adatokból nem állítható biztosan, hogy az eredeti kontroller egyszerű Charlieplexinggel hajtja a kijelzőt. A párteszt eredményeit részleges, adott tesztfeltételek mellett megfigyelt összefüggésként kell kezelni, nem végleges GPIO-pár → LED bekötési térképként. A több-GPIO-s mérések és a hullámformák együttes, fázishelyes elemzése fontosabbá válik, mint egy újabb, azonos logikájú párteszt.

### Következő elemzési lépések – új firmware készítése előtt

1. A meglévő 30, 62, 60, 180 és 210 állapotú eredményeket meghajtási topológia szerint külön kell tartani; ne olvasszuk össze őket egyetlen pártérképpé.
2. A 62 állapotú mérésnél minden LED címkéjének előfordulását a teljes hatbites maszk függvényében kell vizsgálni, és meg kell nézni, hogy az adott LED valóban egyetlen HIGH→LOW pár feltételét követi-e, vagy további vonalak állapotától is függ.
3. A több-GPIO-s adatoknál tesztelni kell, hogy a megfigyelt LED-halmaz előrejelezhető-e az egyedi párok uniójából. A korábbi 180/210 adatok már jelentős eltérést mutattak, ezért az egyszerű szuperpozíciós modell nem tekinthető megfelelőnek.
4. A CH1–CH7 eredeti vezérlő és kijelző közötti elektromos kapcsolatának tisztázása nélkül ne készüljön újabb aktív, ellentétes kimeneteket használó mérőfirmware, és ne javasoljuk annak futtatását.
5. A következő mérés tervezése előtt a meglévő hullámforma-CSV-ket és a 62 állapotú teljes címkézést kell újraelemezni; új hardveres teszt csak az elemzés után indokolt.



## A meglévő mérések teljesebb újraelemzése – irányított párhálózat és multiplexelt vezérlés (2026-12-02)

A felhasználó kérésére a meglévő nyers CSV-ket és a hozzájuk tartozó firmware-lépéssorrendeket újraértékeltem. A cél annak eldöntése volt, hogy az eddigi eredmények tényleg egy egyszerű, egy HIGH + egy LOW + négy Hi-Z vezetékkel működő, páronkénti meghajtást támasztanak-e alá, vagy a kijelző összetettebb többvonalas meghajtást használ.

### Felhasznált és ellenőrzött fájlok

A `main` ágból közvetlenül visszaolvasott nyers fájlok:
- `docs/measurements/2026-12-02_five_gpio_180.csv` – 180 sor;
- `docs/measurements/2026-12-02_four_gpio_210.csv` – 210 sor;
- `docs/measurements/2026-12-02_pair_scan_30.csv` – korábbi 30-as párteszt;
- `docs/measurements/2026-12-02_pair_scan_42.csv` – korábbi 42-es teszt;
- `docs/measurements/2026-12-02_triple_scan_60.csv` – 60 soros három-GPIO-s teszt;
- `measurements/2026-12-02_targeted_pair_isolation_30.csv` – célzott, új 30-as párteszt;
- `stc1000_capture_35_6.csv` és `stc1000_capture_35_6_v2.csv` – két 49 152 mintás hullámforma;
- az `analysis/phase-diff-diagnostics` ágból a 21.8, 21.9, 22.1 és 22.4 °C-os hullámforma-CSV-k.

A 180-as és 210-es tesztek GPIO-sorrendjét a tényleges firmware-kódból állítottam vissza, nem a webes feliratból. A 180-as mérésnél a firmware 6 blokkban egy-egy GPIO-t hagyott Hi-Z-n, blokkonként 30 maszkot futtatva. A 210-es mérésnél a firmware lexikografikus sorrendben végigvette a 15 négyes GPIO-csoportot, csoportonként 14 vegyes HIGH/LOW maszkkal. A GPIO-sorrend mindkettőnél `{6,7,0,1,20,21}`, a CH5/GPIO10 fix LOW.

**Adatkorlát:** a korábban a beszélgetésben megadott teljes 62 soros CSV jelenleg nem található a GitHub `main` fái között. A 62 állapotból származó 16 teljes és 4 közel teljes pár-hozzárendelést ezért a korábban kiszámított, dokumentált eredményből vettem át; ezt a részt nem állítom úgy be, mintha a hiányzó nyers CSV-t most újra feldolgoztam volna. A 62 soros nyers fájl későbbi archiválása szükséges a teljes reprodukálhatósághoz.

### 1. A 20 irányított pár-hozzárendelés ellenőrzése a 4- és 5-GPIO-s nyers adatokon

A korábbi 62 állapotú elemzésből 20 irányított pár jelöltje áll rendelkezésre (16 teljes, 4 közel teljes):

| HIGH → LOW | Elem | 5 aktív GPIO: elem megjelent / pár aktív állapot | 4 aktív GPIO: elem megjelent / pár aktív állapot |
|---|---|---:|---:|
| 6 → 7 | AUX2 | 32 / 32 | 24 / 24 |
| 7 → 6 | AUX1 | 31 / 32 | 22 / 24 |
| 7 → 0 | unit_degree | 32 / 32 | 24 / 24 |
| 7 → 1 | D1_dp | 32 / 32 | 24 / 24 |
| 0 → 1 | D2_dp | 32 / 32 | 24 / 24 |
| 0 → 20 | D2_b | 29 / 32 | 24 / 24 |
| 0 → 21 | D1_e | 28 / 32 | 20 / 24 |
| 1 → 0 | D3_f | 32 / 32 | 22 / 24 |
| 1 → 20 | D2_a | 32 / 32 | 24 / 24 |
| 1 → 21 | D1_b | 31 / 32 | 24 / 24 |
| 20 → 0 | D2_g | 32 / 32 | 24 / 24 |
| 20 → 1 | D2_f | 32 / 32 | 22 / 24 |
| 20 → 21 | D1_a | 32 / 32 | 24 / 24 |
| 21 → 0 | D1_c | 30 / 32 | 24 / 24 |
| 21 → 1 | D1_g | 31 / 32 | 24 / 24 |
| 21 → 20 | D1_f | 32 / 32 | 24 / 24 |
| 7 → 20 | D2_d | 29 / 32 | 24 / 24 |
| 0 → 7 | AUX3 | 28 / 32 | 20 / 24 |
| 1 → 7 | D3_e | 30 / 32 | 18 / 24 |
| 21 → 7 | D3_d | 29 / 32 | 24 / 24 |

A táblázat azt mutatja, hogy a 20 jelöltből mind a 20 esetében az adott LED a megfelelő irányított párt tartalmazó állapotokban ismét megjelent. Az öt-GPIO-s mérésben páronként 32, a négy-GPIO-s mérésben páronként 24 olyan állapot van, ahol a pár HIGH→LOW feltétele fennáll. A címke néhány esetben kevesebb ilyen állapotban jelent meg, illetve néhány címke más állapotokban is felbukkant; ezért ez nem tökéletes, minden helyzetben kizárólagos kapcsolat.

**Ez a 4- és 5-GPIO-s nyers adat a 20 pár-hozzárendelést erősen támogatja.** Különösen fontos, hogy a D1_f GPIO21→GPIO20 kapcsolat a 180-as mérésben 32/32, a 210-esben 24/24 megfelelő párállapotban megjelent. Ez összhangban van a célzott 30-as párteszt 30. lépésével és a 62 állapotú korábbi elemzéssel.

### 2. A több-GPIO-s állapotok előrejelzése a 20 párból

A következő próbában minden 4- és 5-GPIO-s állapothoz kiszámítottam a benne aktív összes irányított HIGH→LOW párt, és ezek 20 ismert LED-jelöltjének unióját hasonlítottam össze a teljes, egyidejűleg feljegyzett LED-halmazzal. Nem karakterenként, hanem a teljes kijelzővektort kezeltem.

| Mérés | Pontosan egyező teljes LED-halmaz | Mért elemek mind az előrejelzésben | Előrejelzett elemek mind a mérésben | Címke-előfordulások precíziója | Visszahívás | Jaccard |
|---|---:|---:|---:|---:|---:|---:|
| 5 aktív GPIO, 180 állapot | 160 / 180 | 164 / 180 | 160 / 180 | 96,3% | 96,9% | 93,3% |
| 4 aktív GPIO, 210 állapot | 191 / 210 | 191 / 210 | 194 / 210 | 95,8% | 95,0% | 91,3% |

A 180-as adatsorban 636 mért LED-címke-előfordulásból 616-ot, a 210-esben 484-ből 460-at lefed a 20 párból számított unió. Ez erős bizonyíték arra, hogy a többvonalas állapotokban megjelenő LED-ek nagy része a 20 irányított párkapcsolat egyidejű aktiválásával magyarázható.

Ez **nem** jelenti azt, hogy az eredeti kontroller minden időpillanatban csak egy párt kapcsol. Épp ellenkezőleg: a többvonalas mérésekben több HIGH és több LOW vonal aktív egyszerre, ezért egy állapotban több irányított pár is fennállhat, és több LED világíthat együtt. A több-LED-es eredmények tehát önmagukban nem cáfolják a páronkénti elektromos LED-hálózatot; a párok uniója sokkal jobban magyarázza őket, mint az a feltételezés, hogy egy állapotnak csak egyetlen LED-et szabadna adnia.

### 3. A 60 állapotú, három-GPIO-s mérés orderfüggetlen ellenőrzése

A 60 soros adat dokumentált tesztterve 20 három-GPIO-csoport és csoportonként 3 polaritás: egy HIGH, két LOW, a többi négy scan GPIO Hi-Z. Ez matematikailag lefedi mind a 60 lehetséges „egy forrás HIGH, két különböző nyelő LOW” konfigurációt (6 × C(5,2) = 60).

Mivel a pontos, lépésenkénti három-GPIO firmware-sorrend nem áll rendelkezésre a jelenlegi `main` fában, nem állítok fel hamis step→GPIO táblázatot. Ehelyett a 60 mért LED-halmaz multihalmazát hasonlítottam a 20 pár-hozzárendelésből előálló mind a 60 lehetséges kombináció multihalmazához, sorrendtől függetlenül.

- Mért eloszlás: 6 üres, 27 egy-LED-es, 27 két-LED-es állapot.
- A 20 párból előrejelzett eloszlás: 7 üres, 26 egy-LED-es, 27 két-LED-es állapot.
- A 60 eredményből **55 teljes LED-halmaz előfordulásszáma egyezik** a párokból előrejelzett multihalmazzal.

Az öt eltérés kicsi, de valós: az AUX1 és AUX2 egyszeri előfordulásszám-eltérése, a D1_c/D1_g és D1_c/D2_d kombinációk eltérései, valamint egy D2_e címke, amelyet a 20 páros modell nem tartalmaz. Ez az eredmény erős, de nem tökéletes megerősítés; a hiányzó firmware-sorrend miatt csak multihalmaz-szinten értelmezhető.

### 4. A két 30-as párteszt közötti ellentmondás

A korábbi `2026-12-02_pair_scan_30.csv` és a későbbi `2026-12-02_targeted_pair_isolation_30.csv` soronkénti összevetése:
- 19 / 30 lépésben pontosan ugyanaz a címke vagy státusz szerepel;
- a korábbi CSV 28 pozitív címkéjéből 9 olyan van, amely a későbbi célzott tesztben nem reprodukálódott;
- a későbbi CSV 20 lépésben tartalmaz címkét, 10 lépésben viszont üres a címke és a `special` mező is;
- a 30. lépésben a korábbi `none` helyett a célzott teszt D1_f-et rögzített.

Ez a különbség **nem magyarázható bizonyítottan** pusztán a halvány LED-ekkel. A felhasználó megfigyelése szerint a halvány fények száma nem volt nagy. Ezért a régi 30-as teszt 9 nem reprodukált pozitív címkéjét bizonytalan, esetleg mérési körülményhez vagy megfigyelési küszöbhöz kötődő eredményként kell kezelni, nem szabad mindet valós pár-hozzárendelésnek tekinteni.

A korábbi 30-as teszt különösen gyanús része, hogy ugyanazt a D3_dp címkét négy különböző irányított párhoz, a D3_c címkét pedig két különböző párhoz rendelte. Ez nem illeszkedik az egy LED–egy irányított pár egyszerű modelljéhez. Ezzel szemben a célzott párteszt 20 pozitív címkéje megfelel a 62 állapotból korábban levezetett 16 teljes + 4 közel teljes párkapcsolatnak. A 10 üres rekord azonban nem explicit `none`, ezért nem tekinthető bizonyított negatív mérésnek.

### 5. Mit mondanak az eredeti kontroller hullámformái?

A 35,6 °C-os, COOL ON és COOL BLINK állapotban rögzített két 49 152 mintás felvétel:
- 30, illetve 31 különböző hétbites GPIO-maszkot tartalmaz;
- a becsült ismétlődő ciklus 4 014,6 és 4 013,5 µs (kb. 249,1 Hz);
- a CH5 mindkét felvételben végig LOW;
- a gyakori `0x2F` állapotban CH1, CH2, CH3, CH4 és CH6 egyszerre HIGH, CH5 és CH7 LOW;
- a `0x40` állapotban csak CH7 HIGH;
- a `0x22` (CH2 + CH6 HIGH) impulzusok medián szélessége 100 µs, kb. 4 ms-onként ismétlődnek COOL ON alatt, COOL BLINK alatt pedig kb. 253–257 ms-os szünetek jelennek meg.

Ez a hullámforma **nem egy olyan eredeti vezérlőt mutat, amely egyszerre csak egy HIGH és egy LOW kimenetet használ, a többi négy vonalat pedig Hi-Z-ra teszi**. A kontroller időben változó, többvonalas logikai maszkokat használ. A 21.8/21.9 és 22.1/22.4 felvételek korábban periodusonként külön illesztett fázisprofil-elemzése is stabil, kb. 4,011 ms-os, 249 Hz-es scan-komponenst mutatott; a tizedesjegy változásakor a fázisprofilban lokalizált CH4-eltérés jelent meg.

A hullámformákból GPIO-irány és Hi-Z állapot nem olvasható ki, ezért a logikai maszk nem árulja el önmagában, hogy egy vonal éppen OUTPUT HIGH, OUTPUT LOW vagy INPUT/Hi-Z volt-e. A 0x2F ezért nem közvetlen LED- vagy pinout-bizonyíték, de erős bizonyíték a többvonalas, időben multiplexelt vezérlési mintára.

### 6. Módosított műszaki következtetés

A korábbi „Charlieplexing-szerű” megállapítást pontosítani kell:

1. **A kijelző elektromos hálózata erősen kompatibilis egy irányított GPIO-pár alapú LED-mátrixszal.** A 20 ismert párkapcsolat a 60-as teszt 55/60 kombinációját, a 180-as teszt címkéinek 96,9%-át, a 210-es teszt címkéinek 95,0%-át magyarázza.
2. **Az eredeti kontroller nem egyszerűen egyetlen párt kapcsolgat.** A hullámformák többvonalas, ismétlődő, kb. 4 ms-os scan-ciklust mutatnak. Egy adott fázisban több HIGH és több LOW vezeték is jelen lehet, így egyszerre több irányított LED-út aktiválódhat.
3. A legjobb jelenlegi modell tehát: **irányított párkapcsolatokból álló LED-hálózat, amelyet az eredeti kontroller többvonalas, időben multiplexelt maszkokkal hajt meg**. Ez pontosabb, mint az „egy LED = egy pár, és a kontroller mindig csak egy párt kapcsol” leegyszerűsítés.
4. A 20 ismert pár nem a teljes kijelző pinoutja. A további 10 irányított pár, a hiányzó kijelzőelemek, a státuszjelzők és a CH5 szerepe továbbra is nyitott kérdés.
5. A régi 30-as párteszt eltérései valós adatminőségi problémát jelentenek; a halvány fények lehetséges tényezők, de nem tekinthetők bizonyított teljes magyarázatnak.
6. Az eredeti STC1000 hét vezetéke a korábbi ESP32-es mérések alatt csatlakoztatva maradt. Ezért a páros összefüggések a jelenlegi összekötött rendszerben erősen reprodukálódó viselkedést írnak le, de a kijelző leválasztott belső kapcsolását még nem bizonyítják véglegesen.

### 7. Következő munka – új firmware nélkül

1. A 20 párból építsünk szoftveres logikai modellt, amely bármely hatbites GPIO-maszkra előállítja a várható LED-halmazt.
2. A 62 állapotú teljes CSV-t archiváljuk a repóba, hogy a 16 teljes és 4 közel teljes kapcsolat reprodukálható legyen.
3. A régi 30-as párteszt 9 nem reprodukált pozitív címkéjét tartsuk külön bizonytalan listán; ne írjuk át őket és ne használjuk őket a fő modellben.
4. Az eredeti hullámformák időbeli maszkjait a 20 pár modelljével vessük össze. Mivel a CSV nem tartalmaz GPIO-irányt, a következő lépés a fázisok és a lehetséges kimeneti állapotok óvatos értelmezése, nem újabb statikus párteszt.
5. Új aktív hardveres tesztet ne futtassunk addig, amíg az eredeti kontroller kimeneteinek elektromos leválasztása vagy bizonyított nagyimpedanciás állapota nincs megoldva.



## Munkafolytatási döntés – 2026-12-02 15:27

A felhasználó egyelőre bizonytalan a következő lépésben. A jelenlegi elemzés alapján nem indokolt újabb nagy kombinációs hardveres mérés vagy újabb aktív meghajtású firmware.

### Javasolt következő sorrend

1. A meglévő eredeti kontroller-hullámformák időbeli maszkjait kell fázisonként elemezni, és összevetni a jelenlegi 20 irányított LED-párból álló modellel. A kontroller kb. 4,01 ms-os, ~249 Hz-es scan-ciklusa és a többvonalas maszkjai legyenek a kiindulópont.
2. A 20 párból készült logikai modellt kell formalizálni: minden időpillanatban a lehetséges HIGH és LOW csoportokból számítsuk ki az aktív irányított párokat, majd a hozzájuk tartozó teljes kijelzőképet (D1, D2, D3, pontok és AUX jelzők együtt).
3. Külön kell választani a bizonyított megfigyeléseket, a valószínű értelmezéseket és a nyitott kérdéseket. Különösen a régi 30-as teszt 9 nem reprodukált pozitív címkéje nem kerülhet a fő modellbe bizonyíték nélkül.
4. A következő mérés csak akkor legyen tervezve, ha az elemzés konkrét, megkülönböztethető hipotézist ad, és a hardveres kockázatot az eredeti vezérlő kimeneteinek csatlakoztatottsága miatt előzetesen tisztáztuk.

### Jelenlegi munkahipotézis

A legjobban alátámasztott modell egy irányított GPIO-párkapcsolatokból álló LED-hálózat, amelyet az eredeti kontroller többvonalas, időben multiplexelt maszkokkal hajt meg. Ez nem azonos azzal az egyszerűsítéssel, hogy a kontroller egyszerre csak egy HIGH→LOW párt kapcsol. A meglévő 20 pár a több-GPIO-s mérések jelentős részét megmagyarázza, de a teljes kijelző pinout és az eredeti meghajtás minden részlete még nincs bizonyítva.

**Következő konkrét feladat:** új firmware írása előtt a hullámforma-CSV-k fázisprofiljának és a 20 pármodellnek a közös, időalapú elemzése.

## Időbeli maszkok és a 20 ismert LED-pár összevetése – 2026-12-02

A felhasználó kérésére a két eredeti, 35,6 °C-os felvételt (stc1000_capture_35_6.csv, stc1000_capture_35_6_v2.csv) teljes mintaszámban újra feldolgoztam. A cél az volt, hogy az eredeti vezérlő által kiadott hétbites logikai maszkokat fázis szerint rendezzem, majd minden maszkhoz kiszámítsam a 20 ismert irányított LED-párból következő feltételes LED-halmazt.

### 1. A két felvétel közötti ismételhetőség

Mindkét CSV 49 152 mintát tartalmaz, 50 µs körüli mintavételezéssel, kb. 1,229 s időtartamban.

| Mutató | 35,6 °C COOL ON | 35,6 °C második felvétel |
|---|---:|---:|
| Minták | 49 152 | 49 152 |
| Különböző 7 bites maszkok | 30 | 31 |
| Becsült scan-periódus | 4014,6 µs | 4013,5 µs |
| Scan-frekvencia | kb. 249,09 Hz | kb. 249,16 Hz |
| CH5 magas kitöltése | 0% | 0% |

A saját periódusával 80 fázisrekeszre hajtogatott móduszprofilok legjobb illesztése 0 rekesznyi eltolásnál adódott:
- súlyozott bit-hasonlóság: **99,728%**;
- pontos hétbites móduszmaszk-egyezés: **99,049%**;
- egyetlen eltérő fázisrekesz volt: a 48. rekeszben az első felvétel 0x22, a második 0x00 móduszt adott; az eltérés kizárólag CH2 és CH6.

Ez erős bizonyíték arra, hogy a két felvétel vezérlési ciklusa és fázissorrendje gyakorlatilag azonos. A CH2+CH6 kombináció gyakorisága a második felvételben csökkent; ez az egyetlen lokalizált eltérés összhangban van a korábban megfigyelt COOL ON/BLINK különbséggel, de önmagában nem azonosítja a fizikai COOL LED-et.

### 2. A leggyakoribb maszkok

| Maszk | Jelentése (CH1…CH7) | COOL ON | Második felvétel |
|---|---|---:|---:|
| 0x00 | 0000000 – mind a hét logikai szint LOW | 40,59% | 41,87% |
| 0x08 | 0001000 – csak CH4 HIGH | 11,44% | 11,41% |
| 0x2F | 0101111 – CH1, CH2, CH3, CH4, CH6 HIGH | 10,46% | 10,54% |
| 0x20 | 0100000 – csak CH6 HIGH | 8,90% | 8,83% |
| 0x40 | 1000000 – csak CH7 HIGH | 8,65% | 8,64% |
| 0x04 | 0000100 – csak CH3 HIGH | 5,72% | 5,73% |
| 0x03 | 0000011 – CH1 és CH2 HIGH | 3,07% | 3,09% |
| 0x22 | 0100010 – CH2 és CH6 HIGH | 2,94% | 1,64% |
| 0x02 | 0000010 – csak CH2 HIGH | 2,91% | 2,91% |
| 0x60 | 1100000 – CH6 és CH7 HIGH | 2,89% | 2,90% |

A CH5 mindkét teljes felvételben végig LOW logikai szintű. Ez nem bizonyítja, hogy a hozzá tartozó GPIO kimenetként LOW-ra van állítva: a CSV nem rögzíti a GPIO irányát, így a kimeneti LOW és a nagyimpedanciás állapot elektromosan nem különíthető el belőle.

### 3. A 80 rekeszes fázisciklus

A 35,6 °C-os első felvétel 4014,6 µs-os periódusával hajtott 80 rekeszes móduszprofilja (egy rekesz kb. 50,2 µs). A táblázat a móduszmaszkot és az ismert 20 párból feltételesen előrejelzett LED-eket mutatja. A 48. rekesz a második felvételben már 0x00.

| Fázisrekesz | Maszk | Ismert pármodell szerinti LED-jelöltek |
|---:|---|---|
| 0 | 0x40 | D1_c, D1_f, D1_g, D3_d |
| 1–3 | 0x2F | D1_a, D1_b, D1_e |
| 4–5 | 0x08 | D1_b, D2_a, D3_e, D3_f |
| 6–8 | 0x00 | nincs ismert párból előrejelzett LED |
| 9–10 | 0x20 | D1_a, D2_f, D2_g |
| 11–13 | 0x03 | D1_dp, D2_d, unit_degree |
| 14–15 | 0x00 | nincs ismert párból előrejelzett LED |
| 16–20 | 0x20 | D1_a, D2_f, D2_g |
| 21–25 | 0x04 | AUX3, D1_e, D2_b, D2_dp |
| 26–30 | 0x00 | nincs ismert párból előrejelzett LED |
| 31–33 | 0x60 | D1_c, D1_g, D2_f, D2_g, D3_d |
| 34–40 | 0x08 | D1_b, D2_a, D3_e, D3_f |
| 41–45 | 0x00 | nincs ismert párból előrejelzett LED |
| 46–48 | 0x22 | AUX1, D1_a, D1_dp, D2_f, D2_g, unit_degree |
| 49–58 | 0x00 | nincs ismert párból előrejelzett LED |
| 59–60 | 0x02 | AUX1, D1_dp, D2_d, unit_degree |
| 61–63 | 0x00 | nincs ismert párból előrejelzett LED |
| 64–68 | 0x2F | D1_a, D1_b, D1_e |
| 69–73 | 0x40 | D1_c, D1_f, D1_g, D3_d |
| 74–78 | 0x00 | nincs ismert párból előrejelzett LED |
| 79 | 0x40 | D1_c, D1_f, D1_g, D3_d |

A móduszprofil fázisrekeszei nem egyenlő hosszú, digitális vezérlési parancsokat jelentenek: a felvétel mintavételezése nem teljesen egyenletes, és a profil statisztikai móduszt mutat. A táblázat ezért időbeli szerkezetet mutat, nem bizonyított firmware-utasításlistát.

### 4. Mit jelent a 20 pármodell az eredeti maszkokra?

A CH1…CH7 sorrend a dokumentált bekötés szerint GPIO {6,7,0,1,10,20,21}. A 20 pármodell csak a hat nem-CH5 vezetéket tartalmazza. A feltételes előrejelzésnél minden logikai HIGH vonalat lehetséges forrásnak, minden logikai LOW vonalat lehetséges nyelőnek vettem, majd az összes ismert HIGH→LOW párhoz tartozó LED-címkét egyesítettem.

Néhány különösen fontos maszk:

- **0x2F**: öt vonal HIGH egyszerre (CH1, CH2, CH3, CH4, CH6). Az ismert pármodell ebből D1_a, D1_b és D1_e egyidejű aktiválását jósolja. Ez jól szemlélteti, hogy az eredeti vezérlő nem egyetlen párt kapcsol: egy maszk több ismert LED-áramutat is létrehozhat.
- **0x08**: csak CH4/GPIO1 HIGH, a többi hat logikai szint LOW. A modell D1_b, D2_a, D3_e és D3_f jelölteket ad.
- **0x20**: csak CH6/GPIO20 HIGH. A modell D1_a, D2_f és D2_g jelölteket ad.
- **0x40**: csak CH7/GPIO21 HIGH. A modell D1_c, D1_f, D1_g és D3_d jelölteket ad.
- **0x04**: csak CH3/GPIO0 HIGH. A modell AUX3, D1_e, D2_b és D2_dp jelölteket ad.
- **0x03**: CH1 és CH2 HIGH. A modell D1_dp, D2_d és unit_degree jelölteket ad.

Ezek nem optikai méréssel megerősített LED-listák: a hullámforma CSV nem tartalmaz egyidejű fényképet vagy LED-fényerő-címkézést. A számított LED-halmaz azt jelenti, hogy az adott logikai maszkban a 20 ismert pár közül melyek teljesítik a feltételezett HIGH→LOW feltételt.

### 5. Műszaki következtetés

1. **A többvonalas, időben multiplexelt meghajtás közvetlenül látható a hullámformákban.** A 0x2F maszkban öt vonal HIGH, más fázisokban két vonal HIGH, és sok fázisban minden logikai szint LOW.
2. **A 20 ismert irányított pármodell alkalmas arra, hogy az eredeti vezérlő maszkjaihoz feltételes LED-jelölteket rendeljen.** A leggyakoribb maszkok mind több ismert párt aktiválnak egyszerre; ezért a több LED-es kijelzőkép nem ellentmondás a párhálózati modellnek.
3. **A teljes kijelzőkép még nincs dekódolva.** A 20 pár nem tartalmazza a hat aktív vezeték mind a 30 lehetséges irányított párját, és a CH5/GPIO10 felé vezető esetleges áramutakat sem. A nem ismert párok miatt a fenti LED-halmazok hiányosak lehetnek.
4. **A logikai HIGH/LOW nem egyenlő a GPIO kimeneti irányával.** A CSV-ből nem lehet megállapítani, hogy egy LOW vonal aktív nyelő, OUTPUT LOW vagy Hi-Z. Ezért a maszk→LED hozzárendelés feltételes modell, nem végleges elektromos bizonyítás.
5. A két 35,6 °C-os felvétel közel azonos fázisprofilja azt mutatja, hogy a ciklus stabil és reprodukálható. A CH2+CH6 eltérés egyetlen fázisrekeszre koncentrálódik, és külön vizsgálandó állapotjelző/üzemmód-komponens lehet.

### 6. Reprodukálható elemzőszkript

Új, önálló szkript került a repó gyökerébe: stc1000_phase_pair_model.py. A CSV-ket fázisrekeszekre hajtja, kilistázza a leggyakoribb maszkokat, és minden maszkhoz hozzárendeli a 20 ismert párból következő feltételes LED-jelölteket.

Példa futtatás a 35,6 °C-os első felvételre:

~~~bash
python stc1000_phase_pair_model.py stc1000_capture_35_6.csv --period-us 4014.6
~~~

A második felvételhez a periódusparaméter 4013.5. A szkript kimenete sem tekinti a GPIO-irányokat vagy a fizikai LED-fényeket bizonyítottnak; csak a jelenlegi pármodell következményeit számolja ki.

## CH5/GPIO10 bevonása a fizikai szegmensmodellbe – 2026-12-02

A későbbi, célzott fizikai meghajtási tesztek új információt adtak a korábbi 20 irányított párhoz. A felhasználó a CH5/GPIO10 vonalat HIGH forrásként, a másik vonalat LOW nyelőként hajtva az alábbi két kapcsolatot három-három alkalommal reprodukálta; mindkét esetben a kitöltés növelése erősítette a célzott LED fényét, és 400 us / 4000 us (10%) mellett sem jelent meg más látható LED:

| Forrás GPIO / csatorna | Nyelő GPIO / csatorna | Megfigyelt szegmens | Bizonyíték |
|---|---|---|---|
| GPIO10 / CH5 HIGH | GPIO0 / CH3 LOW | D1_c – első nagy számjegy jobb alsó függőleges | 3/3 ismétlés + kitöltésfüggő fényerő |
| GPIO10 / CH5 HIGH | GPIO1 / CH4 LOW | D1_g – első nagy számjegy középső vízszintes | 3/3 ismétlés + kitöltésfüggő fényerő |

A két kapcsolat bekerült a `stc1000_phase_pair_model.py` `KNOWN_PAIRS` táblájába:
- `(10, 0): "D1_c"`
- `(10, 1): "D1_g"`

A modell `SCAN_CHANNELS` listája most már mind a hét csatornát tartalmazza, beleértve a CH5/GPIO10-et is. Így egy olyan hétbites maszk esetén, ahol CH5 HIGH, CH3 vagy CH4 LOW, a modell már előrejelzi a megfelelő D1 szegmenst. A modell továbbra is csak feltételes HIGH→LOW pár-kiértékelés: a logikai szintekből nem következtet a GPIO tényleges kimeneti irányára vagy Hi-Z állapotára.

### Fontos visszamenőleges korlátozás

Az eredeti 11 hullámforma-CSV-ben és a korábban elemzett 35,6 °C-os felvételekben CH5 végig LOW volt. Emiatt az új CH5-forrású kapcsolatok **nem adnak új találatot ezekben a régi felvételekben**, és nem szabad a korábbi hullámforma-elemzést úgy átírni, mintha az eredeti kontroller ott CH5 HIGH állapotot használt volna. A fizikai párteszt és az eredeti vezérlő logikai felvételei két külön bizonyítékcsoport maradnak.

A korábbi 20 párból származó modell és az új két CH5-kapcsolat így együtt **22 ismert irányított párt** tartalmaz. Ez még nem teljes pinout: a 42 lehetséges irányított pár közül további kapcsolatok ismeretlenek vagy nem igazoltak, és a régi scanek mérési korlátai továbbra is érvényesek.

### Biztonsági megjegyzés

A felhasználó 400 us impulzusszélességnél (4000 us periódus, 10% duty) tesztelte a két CH5-forrású párt. Ez a korábban műszeres árammérés nélkül kijelölt 200 us / 5% vizsgálati határ fölött van. A 400 us-os beállítás vizuális megfigyelése nem bizonyít biztonságos LED-áramot vagy tartós terhelhetőséget; további tesztelés legfeljebb 200 us-on történjen, amíg az áramkorlátozás nem igazolt.

### Elemzőszkript futtatása

A meglévő eredeti CSV-ken a parancs változatlan:

~~~bash
python stc1000_phase_pair_model.py stc1000_capture_35_6.csv --period-us 4014.6
~~~

Mivel ezekben CH5 végig LOW, a két új CH5-forrású pár nem aktiválódik a történeti maszkokban. Új, CH5 HIGH állapotot is tartalmazó hétcsatornás felvételnél a modell már figyelembe veszi a két új kapcsolatot.



## A többvonalas pármodell és a célzott kétvonalas tesztek összevetése – 2026-12-02

A későbbi célzott, két aktív vonallal végzett tesztekben a CH3 és CH4 LOW nyelőként különösen jellegzetes, forráscsatornától nagyrészt független optikai eredményt adott:

- CH3 LOW mellett CH1, CH2, CH5, CH6 és CH7 HIGH esetén D1_c jelent meg; CH4 HIGH esetén D1_c és D3_f együtt, azonos fényerőváltozással.
- CH4 LOW mellett CH1, CH2, CH3, CH5, CH6 és CH7 HIGH esetén halvány D1_g jelent meg.

Ezeket a célzott megfigyeléseket nem szabad összemosni a korábbi 4- és 5-GPIO-s scanekkel. A tesztkonfiguráció eltér: a célzott mérésben egy HIGH forrás és egy LOW nyelő aktív, a többi vonal Hi-Z; a többvonalas scanekben több HIGH és LOW logikai szint szerepel egyszerre. Az eredeti STC1000 vezérlő jelvezetékei a korábbi scanek alatt csatlakoztatva maradtak, ezért a különböző mérési sorozatok nem azonos elektromos peremfeltételeket bizonyítanak.

### A két bizonyítékcsoport jelenlegi értékelése

| Bizonyítékcsoport | Eredmény | Mit támaszt alá? |
|---|---|---|
| 4 aktív GPIO, 210 állapot | 191/210 pontos teljes kijelzőkép-egyezés a 20 pár modelljével | A többvonalas állapotok jelentős része a 20 irányított pár egyidejű aktiválásával magyarázható |
| 5 aktív GPIO, 180 állapot | 160/180 pontos teljes kijelzőkép-egyezés a 20 pár modelljével | Ugyanezt a párhálózati modellt erősen támogatja egy másik többvonalas mérés is |
| 3 aktív GPIO, 60 állapot | 55/60 multihalmaz-egyezés | További, de nem tökéletes ellenőrzés |
| Célzott kétvonalas tesztek | CH3 és CH4 nyelő mellett több forrásból azonos szegmens, illetve CH4→CH3 esetén két együtt változó szegmens | A kétvonalas tesztkörnyezetben nyelőcsatorna-függő optikai jelenség van; az oka még nem ismert |

### Következtetés

A célzott CH3/CH4 eredmények **nem cáfolják önmagukban** a többvonalas mérésekből felépített irányított párhálózatot. A két mérési mód eltérő elektromos állapotokat hoz létre, és az eredeti vezérlő csatlakoztatottsága is befolyásoló tényező lehet.

A jelenlegi legjobb modell ezért továbbra is:
- a többvonalas vezérléshez egy irányított GPIO-párkapcsolatokból álló LED-hálózat használható, amelynek 20 korábbi párját a 4- és 5-GPIO-s teljes kijelzőképek erősen támogatják;
- a CH5/GPIO10 két közvetlen optikai tesztje két további párjelöltet adott, így a modellben 22 ismert irányított pár szerepel;
- a célzott CH3/CH4 nyelőtesztek eredményei külön, kétvonalas optikai megfigyelésként maradnak nyilvántartva, és nem kerülnek automatikusan a `KNOWN_PAIRS` táblába.

A célzott mérések elektromos okának eldöntéséhez az eredeti vezérlő kimeneteinek leválasztása vagy igazolt Hi-Z állapota szükséges lenne. Amíg ez nem oldható meg, nem indokolt újabb aktív hardveres tesztet futtatni. Műszeres árammérés nélkül a korábbi legfeljebb 200 us impulzushatár változatlan.


## Matematikai szűkítés: a 42 irányított GPIO-pár és a hiányzó szegmensek – 2026-12-02

A hét csatorna hét GPIO-jából összesen 7×6 = 42 különböző irányított HIGH-forrás → LOW-nyelő pár képezhető. A jelenlegi `KNOWN_PAIRS` modell 22 kapcsolatot tartalmaz: 20 korábbi több-GPIO-s adatokból származó kapcsolatot és két későbbi célzott optikai megfigyelést (GPIO10→GPIO0 = D1_c, GPIO10→GPIO1 = D1_g). Így 20 irányított pár nem szerepel a jelenlegi modellben.

### A modellben nem szereplő 20 irány

| Forrás GPIO | Nyelő GPIO | Csatornák |
|---:|---:|---|
| 6 | 0 | CH1→CH3 |
| 6 | 1 | CH1→CH4 |
| 6 | 10 | CH1→CH5 |
| 6 | 20 | CH1→CH6 |
| 6 | 21 | CH1→CH7 |
| 7 | 10 | CH2→CH5 |
| 7 | 21 | CH2→CH7 |
| 0 | 6 | CH3→CH1 |
| 0 | 10 | CH3→CH5 |
| 1 | 6 | CH4→CH1 |
| 1 | 10 | CH4→CH5 |
| 10 | 6 | CH5→CH1 |
| 10 | 7 | CH5→CH2 |
| 10 | 20 | CH5→CH6 |
| 10 | 21 | CH5→CH7 |
| 20 | 6 | CH6→CH1 |
| 20 | 7 | CH6→CH2 |
| 20 | 10 | CH6→CH5 |
| 21 | 6 | CH7→CH1 |
| 21 | 10 | CH7→CH5 |

A „nem szerepel a KNOWN_PAIRS-ban” nem azonos azzal, hogy „soha nem volt megmérve”. A régi 30-as párteszt a CH5/GPIO10 nélküli hat GPIO mind a 30 irányított párját végigvizsgálta. A fenti listából tíz, GPIO10-et nem érintő párhoz ezért van régi optikai eredmény, de azok más címkét adtak, illetve egyes esetekben eltértek a 42-es teszttől. Ezeket nem szabad hiányzó szegmenshez tartozó jelöltként átértelmezni.

A fennmaradó, GPIO10-et érintő irányokat a 30-as teszt nem vizsgálta. A 42-es hétcsatornás párteszt ugyanakkor a hét vonal páronkénti kombinációit is tartalmazta; a rendelkezésre álló dokumentáció szerint annak eredményei több helyen eltértek a 30-as teszttől. Emiatt ezek sem minősíthetők automatikusan szabad, még nem tesztelt jelölteknek.

### A négy közös hiányzó szegmens

A korábbi mérések összesített hiánylistája:
- D1_d – az első nagy számjegy alsó vízszintes szegmense;
- D2_c – a második nagy számjegy jobb alsó függőleges szegmense;
- D3_a – a jobb oldali kis számjegy felső vízszintes szegmense;
- D3_g – a jobb oldali kis számjegy középső vízszintes szegmense.

A 30-as célzott pártesztben egyik címke sem jelent meg. A dokumentált 180-as és 210-es több-GPIO-s eredményekben sem szerepeltek. A 22 elemű jelenlegi `KNOWN_PAIRS` táblában sincs egyikhez sem hozzárendelt pár.

**Matematikailag jelenleg nem lehet felelősen egyetlen GPIO-párt sem kijelölni e négy hiányzó szegmens jelöltjeként.** A kombinatorika csak a lehetséges irányokat sorolja fel; nem tartalmaz olyan információt, amely a hiányzó LED-eket valamelyik irányhoz kötné. A régi hullámformákban CH5 végig LOW, ezért azokból a GPIO10→másik GPIO forrásirányú párok aktiválódási gyakorisága sem becsülhető. A logikai LOW/HIGH értékek ráadásul nem bizonyítják, hogy az adott láb ténylegesen OUTPUT LOW vagy OUTPUT HIGH állapotban volt.

### Következtetés és modellkezelés

1. A négy hiányzó szegmenshez jelenleg nincs adatvezérelt, egyedi GPIO-pár-jelölt.
2. A 20, modellben nem szereplő irány nem tekinthető húsz új mérési feladatnak: egy részük korábbi pártesztben már szerepelt, másoknál a korábbi 42-es mérés körülményei/eredményei nem teszik lehetővé az egyértelmű besorolást.
3. A `KNOWN_PAIRS` táblát nem módosítjuk.
4. A CH3/CH4 közös nyelőkkel kapott, több forrásból azonos szegmenst mutató célzott megfigyeléseket továbbra is külön optikai megfigyeléscsoportként kezeljük, nem egyedi LED-párokként.
5. Új fizikai tesztet nem tervezünk addig, amíg az eredeti vezérlő kimeneteinek leválasztása vagy igazolt Hi-Z állapota nem megoldott. Műszeres árammérés nélkül a tesztimpulzus felső határa 200 us.

A további matematikai elemzésnek akkor van értelme, ha a nyers 42-es párteszt és az eredeti hullámformák lépés-/időbeli adatai közös táblába rendezhetők, és a mérési körülmények külön jelölve vannak. A jelenlegi adatokból a négy hiányzó szegmens GPIO-párja nem azonosítható egyértelműen.


## A 42-es párteszt, a több-GPIO-s mérések és az eredeti hullámformák közös összevetése – 2026-12-02

Az összevetéshez a 42-es és 30-as páros mérés, a 60-as hármas mérés, a 210-es négyes mérés, a 180-as ötös mérés nyers CSV-it, továbbá az analysis ágon tárolt 11 eredeti STC1000 logikai analizátoros felvételt dolgoztam fel. A fizikai tesztek és az eredeti vezérlő felvételei külön adatcsoportok maradnak: az utóbbiak nem tartalmaznak LED-megfigyelést vagy GPIO-irányinformációt.

### 1. A 42-es páros teszt teljes lefedettsége

A 42-es firmware forráskódja szerint a lépésszámítás:
- pin-sorrend: `{6, 7, 0, 1, 10, 20, 21}`;
- forrásindex = `step / 6`;
- a nyelő a forrásindexet kihagyó, soron következő pin;
- forrás HIGH, nyelő LOW, a másik öt pin Hi-Z;
- 1 ms bekapcsolási impulzus 10 ms periódusonként.

Ez a 42 lehetséges irányított GPIO-párt mind lefedi. Következésképpen a korábban felsorolt, `KNOWN_PAIRS`-ban nem szereplő 20 irány **nem tekinthető automatikusan meg nem mért párnak**: a 42-es tesztben mind a 42 irányt meghajtották, bár egyesek eredménye none vagy többes megfigyelés volt.

A `docs/measurements/2026-12-02_pair_scan_42.csv` fájl 42 rekordja:
- 32 rekordnál van nem üres kijelzőcímke (ebből 30 egyedi címkézés és 2 `multiple` jelölés);
- 10 rekord explicit `none`;
- a négy jelenleg hiányzó szegmens – D1_d, D2_c, D3_a, D3_g – egyik rekordban sem szerepel.

### 2. A 42-es és 30-as párteszt páronkénti keresztellenőrzése

A két CSV közös 30 irányított párját a firmware tényleges sorrendje alapján egyeztettem. **25/30 esetben a teljes címke/státusz pontosan egyezik.** Az öt eltérés:

| GPIO-forrás → nyelő | 30-as teszt | 42-es teszt |
|---|---|---|
| 6 → 20 | D2_e | D3_e |
| 7 → 6 | AUX1 | AUX1;COOL |
| 7 → 21 | none | unit_degree |
| 1 → 6 | D3_dp | multiple;D3_dp |
| 21 → 20 | none | D1_f |

Ez megerősíti, hogy a 30-as és 42-es páros teszt nagy részben hasonló eredményt adott, de a címkék nem teljesen stabilak. Különösen a D2_e/D3_e eltérés és a D1_f 30-as none → 42-es D1_f eltérése fontos: az egyedi páreredmények mérési körülményektől vagy kézi címkézéstől is függhetnek.

### 3. Két különböző 42-es export eltérése

A repóban két, 42 lépéses eredményt hordozó fájl van:
- `docs/measurements/2026-12-02_pair_scan_42.csv`: 32 nem üres címke, 10 explicit none;
- gyökérbeli `stc1000-led-map.csv`: 20 nem üres rekord, 22 üres rekord.

A két fájl 24/42 lépésben eltér. A gyökérbeli fájl üres mezőit nem szabad none-nak tekinteni, és a két export nem olvasztható össze automatikusan. A páronkénti összevetéshez a részletes, explicit none értékeket is tartalmazó `docs/measurements` CSV-t használtam, de a két export közötti eredet-/verziókülönbség feloldatlan adatminőségi probléma marad.

### 4. A négy hiányzó szegmens a teljes optikai mérési adathalmazban

A négy célzott hiányzó címke előfordulásszáma:

| Mérési adatkészlet | D1_d | D2_c | D3_a | D3_g |
|---|---:|---:|---:|---:|
| 42-es páros teszt | 0 | 0 | 0 | 0 |
| 30-as páros teszt | 0 | 0 | 0 | 0 |
| 60-as hármas teszt | 0 | 0 | 0 | 0 |
| 210-es négyes teszt | 0 | 0 | 0 | 0 |
| 180-as ötös teszt | 0 | 0 | 0 | 0 |

A 60/210/180 tesztek több-LED-es sorait teljes címkelistaként kezeltem; nem tekintettem hibának, ha egy állapot több számjegy vagy indikátor LED-jeit kapcsolta. Ennek ellenére a négy hiányzó szegmens egyetlen felsorolt teljes kijelzőképen sem jelenik meg. Ez a jelenleg archivált optikai adatokban valódi, ismétlődő hiány, nem pusztán az egyedi pármodell hiányossága.

### 5. A 42-es teszt és a későbbi célzott CH3/CH4/CH5 próbák közti ellentmondások

A 42-es CSV és a későbbi, külön célzott optikai mérések néhány fontos iránynál nem egyeznek:
- CH4→CH3 (GPIO1→GPIO0), 42-es teszt 21. lépés: D3_f; a későbbi célzott tesztben D1_c + D3_f jelent meg halványan, a két elem fényereje együtt változott.
- CH5→CH3 (GPIO10→GPIO0), 42-es teszt 27. lépés: none; a későbbi célzott tesztben D1_c jelent meg.
- CH5→CH4 (GPIO10→GPIO1), 42-es teszt 28. lépés: none; a későbbi célzott tesztben D1_g jelent meg.

Ezeket nem szabad úgy összevonni, mintha azonos mérési feltételek mellett ugyanazt a párt vizsgálták volna. A 42-es firmware 1 ms / 10 ms meghajtást használt, míg a későbbi célzott tesztek más impulzus-/periódusbeállítással futottak. A különbség oka nem bizonyított, de azt bizonyítja, hogy a korábbi none címkéből nem lehet végleges elektromos „nincs kapcsolat” következtetést levonni.

### 6. A 11 eredeti hullámforma és a 42 irány logikai lehetősége

A 11 eredeti STC1000 CSV mindegyike 24 576 mintát tartalmaz; összesen **270 336 mintát** elemeztem. Mind a 11 felvételben:
- CH5 minden mintában LOW (összesen 0 HIGH minta);
- felvételenként 27–36 különböző hétbites maszk fordul elő;
- a leggyakoribb maszkok között ismételten megjelenik a `0x2F` (CH1, CH2, CH3, CH4, CH6 HIGH; CH5 és CH7 LOW), továbbá a `0x04`, `0x08`, `0x20`, `0x40` és `0x03`.

A mintákból kiszámítottam, hogy egy adott logikai maszkban hányszor állt egyszerre HIGH-on egy forrásbit és LOW-on egy másik bit. Ez csak **logikai HIGH/LOW együttállás mintaszáma**, nem bizonyított GPIO-kimeneti meghajtás és nem LED-aktiválási eseményszám. A 11 felvétel összesített, gyakori nem-CH5 irányai például:
- CH2→CH7: 58 968 minta;
- CH6→CH7: 58 583;
- CH4→CH7: 56 077;
- CH3→CH7: 55 654;
- CH1→CH7: 45 302;
- CH6→CH3: 29 097;
- CH6→CH4: 27 378;
- CH6→CH1: 26 170.

A CH5 LOW állapota miatt CH1/CH2/CH3/CH4/CH6/CH7 → CH5 logikai HIGH/LOW együttállások előfordulnak, de CH5→másik csatorna irányú HIGH-forrás együttállás **egyetlen mintában sem** fordul elő. Ez nem cáfolja a későbbi célzott CH5-forrású optikai teszteket: azok más mérési környezetben, külső meghajtással készültek.

Az eredeti hullámformák nem tartalmazzák a GPIO-kimeneti irányt, a Hi-Z állapotot vagy az adott időpillanat optikai LED-címkéjét. Emiatt a maszkokból nem lehet a négy hiányzó szegmenshez GPIO-párt rendelni. A CH4 fázisprofilban korábban azonosított, hőmérsékletértékek között változó impulzus továbbra is a tizedesjegy környezetének jelöltje; nem ad új bizonyítékot D1_d, D2_c, D3_a vagy D3_g meghajtására.

### 7. Összesített következtetés

1. A 42-es páros teszt mind a 42 irányt lefedte; a `KNOWN_PAIRS`-on kívüli irányok nem automatikusan teszteletlenek.
2. A 42-es és 30-as páros CSV 25/30 közös irányban egyezik, ötben eltér.
3. A két külön 42-es export 24 lépésben különbözik; ezt adatminőségi eltérésként kell megőrizni.
4. D1_d, D2_c, D3_a és D3_g egyetlen 30/42/60/210/180 optikai CSV-ben sem szerepel.
5. A 11 eredeti hullámforma CH5-öt végig LOW-on tartalmazza, és nem ad GPIO-irány/Hi-Z vagy optikai címkeinformációt; ezért nem tudja megkülönböztetni a négy hiányzó szegmens lehetséges párjait.
6. A CH4→CH3 és CH5→CH3/CH4 42-es és későbbi célzott teszteredményei közti eltérések miatt a mérési feltételeket külön kell tartani.

**Döntés:** a `KNOWN_PAIRS` táblát nem bővítjük spekulatív kapcsolatokkal, és a négy hiányzó szegmenshez nem rendelünk párt. Új fizikai tesztet nem tervezünk addig, amíg az eredeti vezérlő kimeneteinek leválasztása vagy igazolt Hi-Z állapota nincs megoldva; műszeres árammérés nélkül a további impulzusszélesség legfeljebb 200 us.


## A két 42 soros CSV eredetének tisztázása – 2026-12-02

A Git-előzmények alapján a két fájl különálló adatfelvételként/exportként kezelendő; nem ugyanannak a CSV-exportnak két formátuma.

- A gyökérbeli `stc1000-led-map.csv` a `5918652cb05c6cba3a4d70649cf57d716d8d7e03` commitban jelent meg (`2026-12-02T06:42:06Z`). A CSV 4 oszlopos: `step,special,selected_elements,updated_at`. A 42 lépéshez tartozó 42 mentési időpont 06:35:16.706Z és 06:37:57.605Z közé esik. A jelenlegi mapper webes exportkódja ugyanezt a sémát állítja elő: a `saveCurrent()` a böngészőben `new Date().toISOString()` értéket ment `updated_at` mezőként, az export pedig a négy oszlopot írja ki. Ez az időbélyeg tehát a kezelőfelületen történt annotáció/mentés ideje, nem GPIO-impulzus vagy műszeres mérési időbélyeg.
- A `docs/measurements/2026-12-02_pair_scan_42.csv` külön commitban, a `30a6db3718795abf76e5266a7cd31a4b4d6cc325` commitban jelent meg (`2026-12-02T09:31:03Z`), kifejezetten `Archive raw 42-step pair scan` üzenettel. Ez 2 oszlopos (`step,selected_elements`), 42 sort tartalmaz, 32 nem üres és 10 explicit `none` címkével.
- A két fájl nem egyezik lépésenként: a gyökérbeli export 20 nem üres és 22 üres címkét tartalmaz; a dokumentált pair-scan CSV 32 nem üres és 10 explicit `none` eredményt. Több azonos lépésnél eltér a címke vagy a kitöltöttség. A gyökérbeli üres mezők nem explicit `none` értékek.

**Bizonyított következtetés:** külön commitban, külön sémával archivált, tartalmilag eltérő adatállományokról van szó. A gyökérbeli fájl egy webes mapper-annotációs export; a docs fájl külön archivált 42 lépéses párteszt-adat. **Nem bizonyított**, hogy a két állomány két külön fizikai tesztfutásból származik-e, vagy a második egy korábbi mérés későbbi átirata/újracímkézése. A commitüzenet és a Git-időpont önmagában ezt nem dönti el.

**Adatkezelési döntés:** a két fájlt külön forrásként tartjuk meg; nem egyesítjük, a gyökérbeli üres mezőket nem alakítjuk `none`-ná, és a `KNOWN_PAIRS` modellt nem módosítjuk. A korábbi „ugyanannak tűnő export” megfogalmazást pontosítjuk: a fájlok csak a 42 lépéses terjedelemben hasonlók, eredetük és szemantikájuk eltérő.


## A két 42 lépéses CSV lépéssorrendjének ellenőrzése – korrekció, 2026-12-02

A korábbi eredetvizsgálatot a történeti firmware-kóddal pontosítottuk. A `stc1000-led-map.csv` első commitjának közvetlen szülőcommitjában (`58e08a2213086e871596827ce81693e29be74f11`) az `esp32c3_led_mapper/esp32c3_led_mapper.ino` még a 42 irányított GPIO-pár tesztfirmware-e. A kód pontos sorrendje:

```cpp
source = step / 6;
offset = step % 6;
sink = offset >= source ? offset + 1 : offset;
DISPLAY_PINS = {6, 7, 0, 1, 10, 20, 21};
```

A lépésindex 0-alapú, a CSV lépésszáma 1-alapú. Ez a következő sorrendet adja:

- 1–6: CH1/GPIO6 → CH2, CH3, CH4, CH5, CH6, CH7
- 7–12: CH2/GPIO7 → CH1, CH3, CH4, CH5, CH6, CH7
- 13–18: CH3/GPIO0 → CH1, CH2, CH4, CH5, CH6, CH7
- 19–24: CH4/GPIO1 → CH1, CH2, CH3, CH5, CH6, CH7
- 25–30: CH5/GPIO10 → CH1, CH2, CH3, CH4, CH6, CH7
- 31–36: CH6/GPIO20 → CH1, CH2, CH3, CH4, CH5, CH7
- 37–42: CH7/GPIO21 → CH1, CH2, CH3, CH4, CH5, CH6

A két CSV 42 sorát ezzel a sorrenddel hasonlítottuk össze. Eredmény:
- A gyökérbeli `stc1000-led-map.csv` 20 nem üres pozitív címkéje közül **mind a 20 megjelenik** a dokumentált `docs/measurements/2026-12-02_pair_scan_42.csv` megfelelő lépésében.
- Ebből 18 címke pontosan egyezik; a 7. lépésnél a gyökérbeli `COOL` a dokumentált CSV-ben `AUX1;COOL`, a 19. lépésnél a `D3_dp` `multiple;D3_dp` formában szerepel. Ezek bővítések, nem ellentmondások.
- A gyökérbeli fájl 22 üres sora közül a dokumentált CSV 12-ben pozitív címkét, 10-ben explicit `none` értéket tartalmaz.
- Így a korábbi „24/42 eltérés” megállapítás félrevezető volt: az üres mezőket tévesen különböző mérési eredményként számolta. Az üres mező nem negatív eredmény.

**Következtetés:** a két fájl lépéssorrendje ugyanahhoz a 42 irányított GPIO-párhoz tartozik, és a címkék között nincs pozitív eredmény-visszavonás. A docs CSV a gyökérbeli fájl annotációit kiegészíti: 12 korábban üres lépést pozitívan címkéz, 10-et explicit `none`-ként jelöl, két korábbi pozitív címkét pedig további megfigyeléssel bővít. Ez erősen arra utal, hogy a dokumentált CSV a korábbi 42 lépéses adatsor teljesebb átirata vagy utólagos annotációja.

**Korlát:** a lépéssorrend azonossága bizonyított a történeti firmware alapján; azt azonban a CSV-k önmagukban nem bizonyítják, hogy minden címkét ugyanabban a fizikai futásban jegyeztek-e fel. A gyökérbeli `updated_at` mező a böngészős mentés ideje. A docs CSV eredeti mérési időbélyeget és firmware-verziót nem tartalmaz.

**Korrekció a korábbi jegyzethez:** nem két eltérő GPIO-sorrendű adatforrásról van szó. A két CSV ugyanazon 42-pár sorrendű teszt két különböző teljességű annotációja; a fizikai futások azonossága továbbra sem bizonyított. A `KNOWN_PAIRS` változatlan marad.


## A mapper mentési logikája és az időbélyegek jelentése – 2026-12-02

A 42 lépéses mapper firmware-kódját a gyökérbeli CSV-t létrehozó commit szülőverziójában ellenőriztük (`esp32c3_led_mapper/esp32c3_led_mapper.ino`). A webes JavaScriptben:

- `saveCurrent()` minden mentéskor ezt hajtja végre: `records[String(step)]={step:step+1,items:labels(),special:special,updated_at:new Date().toISOString()}; persist()`.
- A `nextStep()` először meghívja a `saveCurrent()`-et, majd a következő lépésre lép.
- A `previousStep()` szintén menti az aktuális lépést, mielőtt visszalép.
- A `loadStep()` a korábban elmentett címkéket tölti vissza, és elindítja az adott GPIO-pár meghajtását; önmagában nem hoz létre mérési rekordot.
- A `markNothing()` külön `special="none"` állapotot állít be; a `markMultiple()` `special="multiple"` értéket állít be.
- A CSV export a `special`, `items` és `updated_at` mezőket külön oszlopba írja.

**Fontos következmények:**
1. Az `updated_at` nem a LED-megfigyelés pillanatát vagy a GPIO-impulzus idejét méri. Azt mutatja, mikor mentette a kezelő az adott lépés állapotát (jellemzően a Tovább/Vissza navigáció során).
2. A gyökérbeli CSV üres `special` és üres `selected_elements` mezői nem jelentik azt, hogy a felhasználó semmit nem látott. Azt jelentik, hogy az adott lépés elmentett rekordjában nem volt címke és nem volt explicit `none` jelölés.
3. Az explicit `none` csak a külön `markNothing()` műveletből származhat; a gyökérbeli exportban egyik sorban sincs ilyen jelölés.
4. A docs CSV 10 `none` értéke ezért érdemi, explicit negatív annotáció, nem az üres gyökérbeli mezők átnevezése.
5. A docs CSV 32 pozitív/multiple annotációja magában foglalja a gyökérbeli CSV mind a 20 pozitív címkéjét; a 12 további címke a korábban üres rekordokhoz ad megfigyelést. A 7. és 19. lépésnél bővebb címkézés szerepel.

**Legjobb jelenlegi rekonstrukció:** a gyökérbeli export a 42 lépés végigjárásakor elmentett, részlegesen kitöltött mapper-annotáció. A docs CSV ennek a 42 lépésnek egy később archivált, lényegesen teljesebb annotációja. A lépéssorrend és a 20 pozitív címke teljes részhalmaz-egyezése ezt támogatja. Mivel a docs fájlhoz nincs eredeti időbélyeg, és a Git-commit csak a későbbi archiválás idejét mutatja, nem állítható bizonyossággal, hogy a 32 címkét ugyanazon fizikai mérési futás alatt vagy későbbi újramérésből jegyezték fel.

**Adatkezelési döntés:** a docs CSV-t használjuk a 42 pár legteljesebb jelenleg elérhető címkézett annotációjaként; a gyökérbeli CSV-t megőrizzük a korábbi részleges annotáció és a mentési időpontok bizonyítékaként. A két állományt nem olvasztjuk össze úgy, mintha mindkettő független mérési futás lenne. A `KNOWN_PAIRS` nem változik automatikusan: a címkék ismétlődése és a korábbi célzott tesztekkel való ellentmondások miatt minden új kapcsolatot külön kell értékelni.


## A 42-es teljes páros annotáció és a későbbi CH3/CH4/CH5 célzott optikai mérések összevetése (2026-12-02)

Az összevetés a következő forrásokat használja:
- `docs/measurements/2026-12-02_pair_scan_42.csv`: teljesebb 42 lépéses, hétcsatornás annotáció.
- `docs/measurements/2026-12-02_pair_scan_30.csv`: korábbi, hatcsatornás páros scan.
- `measurements/2026-12-02_targeted_pair_isolation_30.csv`: későbbi, hatcsatornás célzott izolációs annotáció.
- A 2026-12-02-i beszélgetésben rögzített újabb fizikai célzott megfigyelések: CH3 és CH4 nyelő, illetve CH5 és CH4 forrás esetek.

A csatorna/GPIO kiosztás: CH1=GPIO6, CH2=GPIO7, CH3=GPIO0, CH4=GPIO1, CH5=GPIO10, CH6=GPIO20, CH7=GPIO21. A 42-es sorrend forrásonként sorolja a többi hat csatornát.

### 1. A 42-es és a későbbi 30-as célzott CSV egyezése

A 30-as célzott fájl a CH5 nélküli hatcsatornás párok 20 pozitív annotációját tartalmazza; a 10 üres rekord nem explicit `none`. A 42-es CSV-ből a CH5-öt nem érintő 30 párra szűrve a célzott fájl 20 pozitív címkéjéből **19 pontosan egyezik**, az egyetlen bővítés:

| Irány | 42-es teljes annotáció | 30-as célzott annotáció |
|---|---|---|
| CH2 → CH1 | AUX1;COOL | AUX1 |

Ez a két fájl közötti jó egyezés támogatja a 42-es párok címkézési sorrendjét. Nem oldja fel a későbbi, közvetlen optikai próbák eltéréseit.

### 2. CH3 mint nyelő (CHx → CH3)

| Forrás → nyelő | 42-es lépés | 42-es annotáció | Későbbi célzott optikai megfigyelés |
|---|---:|---|---|
| CH1 → CH3 | 2 | D3_c | D1_c |
| CH2 → CH3 | 8 | unit_degree | D1_c |
| CH4 → CH3 | 21 | D3_f | halvány D1_c + D3_f |
| CH5 → CH3 | 27 | none | D1_c |
| CH6 → CH3 | 33 | D2_g | D1_c |
| CH7 → CH3 | 39 | D1_c | D1_c |

A későbbi célzott tesztben tehát CH3 LOW mellett öt különböző forrás (CH1, CH2, CH5, CH6, CH7) ugyanazt a D1_c elemet gyújtotta; CH4 forrásnál D1_c mellett D3_f is megjelent halványan. A 42-es CSV ezek közül csak a CH7→CH3 esetben egyezik közvetlenül a D1_c címkével. Ez **nem kis annotációs eltérés**, hanem lényeges modellütközés.

### 3. CH4 mint nyelő (CHx → CH4)

| Forrás → nyelő | 42-es lépés | 42-es annotáció | Későbbi célzott optikai megfigyelés |
|---|---:|---|---|
| CH1 → CH4 | 3 | D3_b | halvány D1_g |
| CH2 → CH4 | 9 | D1_dp | halvány D1_g |
| CH3 → CH4 | 15 | D2_dp | halvány D1_g |
| CH5 → CH4 | 28 | none | D1_g |
| CH6 → CH4 | 34 | D2_f | halvány D1_g |
| CH7 → CH4 | 40 | D1_g | halvány D1_g |

A későbbi célzott tesztben mind a hat forrás ugyanazt a D1_g szegmenst eredményezte (CH5 esetében a korábban rögzített megfigyelés D1_g; a többi esetben halvány D1_g). A 42-es annotáció itt is csak a CH7→CH4 párnál egyezik.

### 4. CH5 mint forrás és a fordított irány

| Irány | 42-es lépés | 42-es annotáció | Későbbi közvetlen optikai mérés |
|---|---:|---|---|
| CH5 → CH1 | 25 | none | sötét |
| CH5 → CH2 | 26 | none | sötét |
| CH5 → CH3 | 27 | none | D1_c, ismételt célzott próba |
| CH5 → CH4 | 28 | none | D1_g, ismételt célzott próba |
| CH5 → CH6 | 29 | none | sötét |
| CH5 → CH7 | 30 | none | sötét |

A 42-es CSV mind a hat CH5-forrású irányt `none`-ként címkézi, míg a későbbi célzott teszt két irányban pozitív, négyben sötét eredményt adott. A CH1/2/3/4/6/7 → CH5 fordított irányok a korábbi célzott próbákban mind sötétek voltak. Ez alátámasztja, hogy CH5 aktív forrásként használható, de nem bizonyítja, hogy az eredeti vezérlő normál működésében milyen kimeneti állapotban van.

### 5. Mit mondanak együtt az eltérések?

1. A 42-es és a hatcsatornás célzott CSV közötti annotációs egyezés jó: 20 pozitív címkéből 19 pontos. A nagy eltérések nem a hatcsatornás sorrend egyszerű félreolvasásából erednek.
2. A későbbi CH3-nyelő és CH4-nyelő tesztek mintázata forrásfüggetlen: sok különböző HIGH forrás ugyanazt a kijelzőelemet eredményezi. Ez nem egyezik azzal a feltételezéssel, hogy minden irányított párhoz stabilan egyetlen, kizárólagos LED-címke tartozik.
3. A CH5→CH3 és CH5→CH4 esetben a 42-es `none` annotációt a későbbi közvetlen teszt felülírja pozitív optikai megfigyeléssel. A `none` ezért csak az adott korábbi scan feltételei mellett értendő, nem a fizikai kapcsolat hiányaként.
4. A CH4→CH3 esetén a későbbi két együtt változó fényjelenség (D1_c és D3_f) nem két független párbizonyíték; lehet közös áramút vagy együttes panelreakció.
5. A CH4-nyelőnél megjelenő egységes halvány D1_g és a CH3-nyelőnél megjelenő egységes D1_c erősen arra utal, hogy a későbbi tesztkörnyezetben a nyelőcsatorna vagy a panel egyéb része domináns szerepet játszik. A pontos elektromos okot a jelen adatok nem különítik el.

### 6. Következtetés és modellkezelés

- A 42-es CSV címkéit meg kell őrizni mint korábbi mérési annotációkat, de a CH3/CH4/CH5 irányokban nem tekinthetők a későbbi célzott optikai eredményeknél erősebb bizonyítéknak.
- A későbbi célzott optikai eredményekből sem szabad automatikusan új `KNOWN_PAIRS` bejegyzéseket gyártani, mert a forrásfüggetlen ismétlődés és a nyelőcsatorna-függő viselkedés nem támasztja alá a tiszta egy-pár/egy-LED modellt.
- A jelenlegi 22 elemű `KNOWN_PAIRS` táblát ezért **nem módosítjuk**. A CH5→CH3 és CH5→CH4 két közvetlenül megfigyelt, feltételes optikai kapcsolatként marad dokumentálva, nem általánosítható teljes dekóder-hozzárendeléssé.
- A legvalószínűbb vizsgálati probléma most nem a CSV-k sorrendje, hanem a tesztkörnyezetek elektromos különbsége: eredeti STC-vezérlő leválasztása/Hi-Z állapota, a panel más áramútjai, valamint a meghajtási időzítés és fényerő-küszöb. Ezek közül a jelenlegi adatok egyiket sem bizonyítják külön.

**Biztonsági korlát:** további meghajtásos teszt előtt az eredeti STC-vezérlő kimeneteit le kell választani vagy igazolt Hi-Z állapotba kell hozni. Műszeres árammérés nélkül a további impulzusszélesség legfeljebb 200 µs / 5% legyen. Az adatelemzéshez most nem szükséges új hardveres próba.


## Eredeti hullámformák: 4,011 ms-os ismétlődő ciklus és a D3 részleges fázisdekódolása – 2026-12-02

Ez az elemzés már nem a mesterséges GPIO-pár meghajtásokból, hanem közvetlenül az eredeti STC1000 működése közben rögzített digitális hullámformákból indul ki.

### Felhasznált felvételek

- 11 felvétel az `analysis/phase-diff-diagnostics` ágon: 10.0, 20.9, 21.3, 21.4, 21.8, 21.9, 22.0, 22.1, 22.2, 22.4 és 35.4 °C címkékkel; 24 576 minta/felvétel, 50 µs névleges mintaköz.
- Két további 35.6 °C-os felvétel a `main` ágon: `stc1000_capture_35_6.csv` és `stc1000_capture_35_6_v2.csv`; 49 152 minta/felvétel, 25 µs medián és átlagos mintaköz, 13–39 µs közötti mintaköz-ingadozással.
- Mind a 13 felvételben CH5 végig LOW.

### 1. Az eredeti vezérlő ismétlődő ciklusa

A hét bites állapotvektorok 80 fázisrekeszbe hajtogatásával (a tényleges `Time_us` időbélyegek felhasználásával, nem egyszerű `sample_index % 80` szerint) a következő periódusok adódnak:

| Adatcsoport | Becsült periódus | Fázisstabilitás |
|---|---:|---:|
| 11 db, 50 µs-os felvétel | 4010.7–4011.8 µs | 84.8–88.5% |
| 35.6 °C, 25 µs-os felvételek | 4013.5 és 4014.6 µs | 88.67 és 89.48% |

Az összesített tartomány körülbelül **4.011–4.015 ms**, azaz **248.9–249.3 Hz**. A 35.6 °C-os két felvétel fázisprofilja egymással 99.73%-os súlyozott bit-hasonlóságot és 99.05%-os pontos állapot-egyezést ad körfázis-illesztés után.

**Fontos korrekció:** a 4 000 µs-os, pontosan 80 mintás illesztés nem a valódi ciklus. A tényleges periódus kb. 80.23 darab 50 µs-os minta, ezért a fázis a mintarácshoz képest ciklusról ciklusra elcsúszik. A 16.05 ms, 20.05 ms és 36.1 ms körüli autokorrelációs csúcsok a kb. 4.011 ms-os ciklus 4-szeres, 5-szörös, illetve 9-szeres környezetében jelennek meg; nem önálló, elsődleges ciklusként kell kezelni őket.

A 80 fázisrekeszes móduszprofil átlagos stabilitása 84.8–89.5%, vagyis a felvételekben van egy erősen ismétlődő, időben rendezett vezérlési ciklus. Ez már tényleges, eredeti vezérlőből származó időzítési szerkezet, nem a GPIO-pár tesztekből kikövetkeztetett hipotézis.

### 2. Első részleges dekódolás: a jobb oldali kis számjegy (D3)

A fájlnevekben szereplő hőmérsékleti tizedesjegyeket a szokásos 7-szegmenses mintákkal összevetve a 12 különböző felvétel azonos fázisablakokban ismétlődő, szegmensállapottal egyező jeleket mutat. A profilokat körfázis-eltolással közös referenciához igazítottuk. A fázisindexek 80 rekeszre vonatkoznak; egy rekesz kb. 50 µs. A 0. fázis a közös illesztési referencia, nem abszolút hardveres cikluskezdőpont.

| D3 szegmens | Fázisrekeszek | Jel | Egyezés a 12 felvételen |
|---|---:|---|---:|
| a vagy d | 0 | CH3 HIGH | 12/12 az elvárt állapot |
| a vagy d | 7–8 | CH6 és CH7 HIGH | 12/12 az elvárt állapot |
| e | 9–10 | CH4 HIGH | 12/12 |
| f | 12–13 | CH4 HIGH | 12/12 |
| g | 14–15 | CH4 HIGH | 12/12 |

Az e/f/g megfeleltetés különösen erős: a CH4 a megfelelő fázisablakban pontosan akkor HIGH, amikor az adott szegmens a kijelzett tizedesjegyben világít, és LOW, amikor nem. Példák:
- 0: e és f aktív, g inaktív.
- 1: e, f, g mind inaktív.
- 2: e és g aktív, f inaktív.
- 3: csak g aktív ezek közül.
- 4: f és g aktív.
- 6 és 8: e, f és g aktív.
- 9: f és g aktív, e inaktív.

Az a/d jelölés szándékosan közös: a vizsgált számjegyek között nincs 7-es, amelynél az a és d szegmens eltérő állapotú lenne. Ezért a két fázisablak külön a-hoz és d-hez rendelése még nem bizonyított, csak az, hogy mindkettő ugyanazt a jelenlegi adatkészletben közös a/d állapotmintát követi.

A D3 b és c szegmenséhez még nincs megbízható, kizárólag a tizedesjegyhez rendelhető fázisablak. A 59–63. fázis környékén látható eltérések több kijelzett számjeggyel is összefügghetnek, ezért ezeket nem szabad jelenleg D3-b vagy D3-c jelként rögzíteni.

### 3. Mit bizonyít ez, és mit nem?

1. Az eredeti vezérlő nem véletlenszerűen változtatja a hét vezetéket: kb. 249 Hz-es, stabil, ismétlődő fázisszerkezete van.
2. A ciklus bizonyos fázisablakaiban a hét bites állapotvektor reprodukálhatóan változik a kijelzett D3 tizedesjegy szegmensképével. A CH4 9–15. fázisablakai az e/f/g szegmenseket 12 felvételen hibátlanul követik.
3. Ez az első közvetlen bizonyíték arra, hogy a kijelzett számjegy információja a passzívan rögzített eredeti hullámformában, időbeli fázisok szerint kódolva van. Ez lényegesen közelebb visz az elektromos leolvasáshoz, mint a korábbi mesterséges LED-gyújtási párok.
4. Ez még nem teljes dekóder: D3 a/d nem különíthető el 7-es minta nélkül; D3 b/c és a két nagy számjegy (D1/D2) teljes fázistérképe nincs lezárva.
5. A logikai analizátor továbbra sem különbözteti meg az aktív LOW meghajtást a Hi-Z állapottól. A mostani eredmény a digitális jelsorozat időbeli kódolását fejti vissza, nem az elektromos kimeneti irányokat vagy az áramutakat.

### 4. Következő elemzési feladat

A további passzív elemzés célja a már azonosított 4.011–4.015 ms-os ciklus többi fázisablakának szétválasztása:
- D3 b/c fázisainak megtalálása a több számjegyet érintő változások kizárásával.
- D2 (második nagy számjegy) fázisablakainak feltérképezése.
- D1 (első nagy számjegy) fázisablakainak feltérképezése.
- A kapott részdekóderek összeillesztése a teljes, egyszerre értékelt háromjegyű kijelzőképpé.

Nem indítunk újabb véletlenszerű GPIO-pár tesztet. A következő lépés a már meglévő eredeti hullámformák fázisprofiljainak célzott, számjegyhelyenkénti elemzése.


## Felülvizsgálat: a 4 ms-os ciklus és D3 fázisállításainak bizonyítási státusza – 2026-12-03

A 2026-12-02-i eredmény ígéretes, de a korábbi összefoglaló túl határozottan fogalmazott. A következőket külön kell kezelni:

- **Ciklusjelölt:** a 4.011–4.015 ms körüli ismétlődés hihető és további elemzésre érdemes. A dokumentált fázisstabilitási számok azonban önmagukban nem adják meg a becslési módszer bizonytalanságát, a zajhoz képesti szignifikanciát vagy azt, hogy más periódusokkal összevetve mennyivel jobb az illesztés.
- **Mintaszám-ellentmondás:** a felsorolt adat 11 db 50 µs-os felvétel és 2 db 35.6 °C-os nagyobb felbontású felvétel, tehát összesen 13 fájl. A 35.6 °C két felvétele azonos kijelzett tizedesjegyű eset, így 12 különböző hőmérsékleti címke lehet, de ezt nem szabad 12 felvételként megadni. A „12/12” egyezés nevezőjét és azt, hogy a két 35.6 °C-os felvétel közül melyik/ mindkettő szerepel-e, egyértelműsíteni kell.
- **D3 e/f/g:** a CH4 fázisablakai és a kijelzett tizedesjegy e/f/g állapotai közötti egyezés erős korrelációs eredmény. Egyelőre „jelölt fázis–szegmens megfeleltetésként” kell nevezni, nem végleges elektromos dekódolásként. Az abszolút fáziskezdés közös illesztésből származik, nem hardveres frame-startból.
- **Reprodukálhatóság:** a hivatkozott commitok dokumentációs változtatások. A jelenlegi bejegyzés nem tartalmazza a perióduskeresés, fázisillesztés, binning, súlyozás és egyezésszámítás teljes reprodukálható lépéseit, illetve egy géppel újrafuttatható kimenetet. Ezeket a számokat ezért a nyers CSV-kből és rögzített elemzőkódból újra kell számolni, mielőtt végleges eredményként hivatkozunk rájuk.

**Jelenlegi minősítés:** a 4 ms körüli ismétlődő időstruktúra vizsgálatra érdemes; a D3 e/f/g hozzárendelés erős, de még auditálandó hipotézis. A teljes három számjegyű kijelző dekódolása és az elektromos meghajtási mód továbbra sincs megoldva.

Következő lépés: a nyers CSV-kből reprodukálható elemzés, külön riporttal a periódusbecslésre, a 13 felvétel/12 címke számlálására, a 35.6 °C-os ismétlésre, valamint a fázis–szegmens egyezésekre és ellenpéldákra. Új hardveres mérés egyelőre nem szükséges.


## Felülvizsgálat: 32 időréses kijelző-dekóder (2026-12-03)

A felhasználó által megadott Python dekóder 32 slotos, ~125.4 µs-os időrésmodellt használ a ~4.012 ms-os ciklusra. Ez érdemi és fizikailag hihető irány: a dekódolás a slotban megjelenő digitális mintázat jelenlétére épül, nem a mesterséges GPIO-pár tesztek LED-hozzárendeléseire.

A kódot azonban még nem szabad kész, validált dekóderként elfogadni. Kiemelt javítási/ellenőrzési pontok:

1. **Frame/ciklus indexelési hiba gyanúja (`frames`)**: a slot indexet a `o` fázishatárhoz képest számolja, de a keretet `int(ti // P)` alapján csoportosítja. A fázishatár nem feltétlenül esik a `ti=0` ciklushatárra. Emiatt az o-hoz közeli slotok egy keretben szétszakadhatnak, és teljes vagy hiányos keretek hibásan csoportosulhatnak. A frame indexet a becsült fázisorigóhoz (`o * P / 256`) igazítva kell számítani.
2. **Slot ON/OFF binárisítás**: `mi != 0` minden nem nulla hétbites maszkot LED-ON-nak vesz. Ezt a teljes 27 felvételen igazolni kell: a „sötét” slotokban valóban nulla-e a hét vonal, és a világos slotok mintázata nem szivárog-e szomszédos slotból vagy más kijelzőhelyből.
3. **A `SLOT_SEG` részleges és ambivalens**: a hiányzó D1 b/f, D2 e, D3 b/c szegmensek miatt több számjegy többértelmű maradhat. A `('D1','dg')` esetben a `any(x in segs ...)` mindkét slotot a d VAGY g állapotához köti; ez nem oldja fel a d/g különbséget, és akár túl szigorú közös feltételt is adhat. Ezt külön, explicit bizonytalansági szabályként kell kezelni.
4. **Rotáció pontszámának bizonytalansága**: a `score()` csak jutalmazza a SLOT_ALWAYS egyezéseket és a sötét slotokat, nem bünteti a nem egyező állandó mintákat. Ki kell írni az összes rotáció pontszámát és a legjobb/második legjobb közti különbséget; döntetlen vagy kis margó esetén a kanonikus slot-sorrend nem tekinthető rögzítettnek.
5. **Periódus- és slotbecslés ugyanazon adatokon**: a P, határ `o` és rotáció ugyanabból a felvételből kerül optimalizálásra. A fájlnév szerinti ellenőrzés így nem független validáció, ha a slot-táblát és szabályokat is ugyanezen 27 címkézett felvételből tanulták. Külön tanító/ellenőrző felvétel vagy leave-one-recording-out validáció szükséges.
6. **Fájlnév-ellenőrzés**: a `truth_from_name()` szóközzel kitöltött kétjegyű formát ad az egyjegyű értékekhez, majd a `tr[i]` karaktereket számjegyhelyeknek tekinti. Egyjegyű vagy negatív/eltérő fájlnévformátum esetén a D1/D2/D3 indexelés hibás lehet. A címkét számjegy-tuple-ként kell parse-olni, és a `fmt`-tel konzisztensen ellenőrizni.
7. **„Minden slot egy LED” állítás**: a slotmodell jelenleg jó hipotézis, de csak akkor bizonyított, ha az egyes slotok függetlenül változnak a kijelzett szegmenssel, és a többvezetékes maszkok/állandó szegmensek nem magyarázzák alternatív módon a jelet. A „Hi-Z/LOW nem szükséges” csak a digitális dekódolásra igazolható, ha a sötét slot valóban 0 maszk; az elektromos meghajtás módjára nem ad választ.

**Javasolt következő lépés:** ne új mérés legyen, hanem kódjavítás és reprodukálható validáció: frame-index fázisorigóhoz igazítása, rotációs margó kiírása, minden slot ON/OFF maszkstatisztikája, majd leave-one-capture-out teszt a 27 felvételen. Külön listázni kell azokat a fájlokat, ahol a valós kijelzett érték nem szerepel a dekóder jelöltjei között, és azokat is, ahol több jelölt marad.

**Státusz:** a 32 slotos modell erős, tesztelendő dekóderjelölt; a jelenlegi kód alapján még nem igazolt teljes kijelződekóder.


## 2026-12-03 – GitHub hozzáférés teljesebb ellenőrzése

A felhasználó jelzése után a rendelkezésre álló GitHub-integrációval ellenőriztem a repó branch-listáját, és a kódban rákerestem a 32-slotos modell kulcsazonosítóira (`SLOT_SEG`, `SLOT_ALWAYS`, `32-slot`). A hozzáférés működik, de a branch-keresés csak az `analysis/phase-diff-diagnostics` ágat találta; a keresések nem találták meg a 32 slotos forrást vagy annak tábláit. A korábbi válaszban túl hamar kértem a forrás beküldését: előbb ezt az átfogóbb repóellenőrzést kellett volna elvégeznem. A jelenleg elérhető fájlok alapján még nem lehet a hiányzó 32-slot algoritmust ténylegesen javítani vagy validálni.


## 32-slot hipotézis – független ellenőrzés (2026-12-03)

A repó elérhető fájljai és a címkézett capture-ek alapján külön ellenőrzést végeztem a 32 egyenlő slotos megközelítésre. A 32-slot dekóder forrását a vizsgált repófájlok között nem találtam; ezért az itt szereplő teszt saját, egyszerű fázishajtogatás, nem a felhasználó által készített dekóder reprodukciója.

### Adatforrás és módszer

- Az analysis/v3-capture-series ág README-je 25 címkézett felvételt sorol fel; négy V3 capture 25 µs mintaközzel készült.
- A már meglévő dekóder periodusbecslését követő autokorreláció/fázis-illesztési eljárással 50 µs-os capture-ekből külön periodust becsültem.
- 32 rekeszre hajtogatásnál a rekeszenkénti leggyakoribb 7 bites maszkot használtam; a fázisorigót rekeszes stabilitás alapján kerestem, majd a capture-eket körkörös sloteltolással illesztettem.
- Ez kísérleti validáció, nem a 32-slot algoritmus teljes reprodukciója: az egyedi slot-határok, rotációs pontozás és a 27 felvételes tanító/validáló felosztás nem állt rendelkezésre.

### Eredmények

| Capture | Becslés (µs) | 80-bin fázisstabilitás | 32-bin modalitás |
|---|---:|---:|---:|
| 21.4 | 4011.8 | 88.4% | 91.0% |
| 21.8 | 4011.4 | 88.3% | 91.3% |
| 21.9 | 4011.0 | 87.1% | 89.4% |
| 22.1 | 4011.8 | 88.2% | 91.1% |
| 22.4 | 4010.9 | 87.7% | 91.4% |

A 21.4 és 21.8 felvétel 32-slot profilja körkörös illesztés után 98.2% bitmintázat-hasonlóságot adott. Ez azonos hőmérsékletű ismétlésként jó egyezés, és alátámasztja, hogy a 32 rekeszes periodikus összetevő valóban jelen van.

A 19.7 és 19.9 °C-os, 25 µs-os capture-ek rögzített 4011.5 µs periódussal hajtogatva 97.8% bitmintázat-hasonlóságot adtak; négy slotban változott a modalitás. A két érték közti különbség csak a tizedesjegy, ezért ez a változás lokalizált, kijelzett számjegyhez köthető jelölt.

### Ami még nem állt össze

A 21.8 és 21.9 °C közti, ismert 8 -> 9 tizedesjegy-változásnál a független, egyenlő 32-bin hajtogatás csak 77.2%-os hasonlóságot adott, és 24/32 slot modalitása eltért. Ez ellentmondásos az ismert 80-bin profilok magas, fázisillesztett egyezésével. Valószínű, hogy a 32-bin egyszerűsítés / fázishatár-választás nem reprodukálja még a finomabb profil illesztését; nem szabad ezt teljes dekóderként elfogadni.

A vizsgálat nem adta meg a 32 slot fizikai LED-neveit, és nem dekódolta megbízhatóan a három számjegy összes szegmensét. Nem állítom, hogy a teljes kijelződekódolás sikerült. A biztos eredmény jelenleg a kb. 4.011 ms-os, ~249 Hz-es scan-ciklus és a hőmérséklet-változással korreláló, ismétlődő fázisstruktúra; a fizikai szegmens-hozzárendelés további algoritmikus validációt igényel.


## Korábbi 32-slot összehasonlítás javítása – 2026-12-03

A korábbi jegyzetben szereplő 21.8 -> 21.9 °C közti 77.2%-os hasonlóság **hibás összehasonlítási eredmény volt**, visszavonandó. Az akkori saját kód a móduszmaszkokat egyenlő súllyal hasonlította, és nem alkalmazta a repó `stc1000_decoder.py` konfidenciasúlyozott `compare_profiles()` logikáját. A fázisorigó és a rotáció kezelése sem volt azonos a meglévő dekóderrel.

A méréseket újraszámoltam a repó dekóderének módszerével: capture-enként saját scan-periódus becslés, 80 fázisrekeszes móduszprofil, rekeszenkénti konfidencia, majd körkörös, konfidenciasúlyozott bit-hasonlóság. Ugyanezt a módszert 32, 40, 80, 160 és 320 rekeszre is lefuttattam.

### Kritikus ellenőrzés: 21.8 -> 21.9 °C

- Becsült periódus: 4011.4 µs -> 4011.0 µs.
- 80 rekesz: 99.606% bit-hasonlóság, 97.241% pontos maszkegyezés, 52 rekesz körkörös eltolás.
- A 80 rekeszes móduszprofilban mindössze két rekesz változik:
  - 68 -> 40: `0x08` -> `0x00`, konfidencia 0.97
  - 69 -> 41: `0x08` -> `0x00`, konfidencia 0.94
- A XOR mindkét esetben `0x08`, tehát a különbség kizárólag CH4-et érinti.
- 32 rekeszre összevonva: 99.55% hasonlóság, 96.9% pontos maszkegyezés.

Ez erős, lokalizált jel: a 21.8 -> 21.9 változás ebben a mérési párban két szomszédos fázisrekeszben megjelenő CH4-aktivitás eltűnése. Ez még nem mondja meg, hogy a CH4 melyik fizikai LED-szegmenshez tartozik, de az előző, tévesen alacsonynak mért hasonlóság helyett most konzisztens, reprodukálható eredmény van.

### Több felbontású keresztellenőrzés

A 21.4 °C-os referencia és a többi felvétel közti, konfidenciasúlyozott bit-hasonlóság:

| Pár | 32 rekesz | 40 rekesz | 80 rekesz | 160 rekesz | 320 rekesz |
|---|---:|---:|---:|---:|---:|
| 21.4 / 21.8 | 98.26% | 92.92% | 98.28% | 97.68% | 98.10% |
| 21.4 / 21.9 | 98.72% | 93.34% | 98.68% | 97.94% | 98.54% |
| 21.4 / 22.1 | 96.57% | 92.71% | 96.94% | 96.90% | 96.80% |
| 21.4 / 22.4 | 98.10% | 92.68% | 97.91% | 97.84% | 97.62% |

A 40 rekeszes felbontás ezeknél a pároknál érezhetően gyengébb, míg a 32/80/160/320 rekeszes összevetések hasonló eredményt adnak. Ez azt jelzi, hogy a fázisprofil lényegi szerkezete nem a 80 rekesz véletlen műterméke; a pontos rekeszszám és a rekeszhatár azonban továbbra is befolyásolja a móduszok egyezését.

### Következő dekódolási lépés

A legjobb következő lépés nem új GPIO-pár teszt, hanem a szomszédos kijelzett értékek (`21.4`–`21.9`, majd `22.0`–`22.4`) azonos módszerű összevetése és a különbségek CH-bit / fázisrekesz szerinti táblázása. A 21.8 -> 21.9 pár már megmutatta, hogy egy tizedesjegy-változás egyetlen CH-bit két szomszédos fázisrekeszére szűkülhet. A következő cél a változó csatorna-fázisok stabil csoportjainak hozzárendelése a három számjegy adott szegmenséhez, a teljes háromjegyű karakterképet egyszerre kezelve.


## Szomszédos 21.x °C capture-ek csatornaszintű különbségei (2026-12-03)

A 21.3–21.9 °C közötti hét capture egymás utáni párjait a 80-bin, konfidenciasúlyozott profil-összehasonlítással vizsgáltam. A periódusbecslések 4010.7–4011.8 µs közöttiek.

| Pár | Bit-hasonlóság | Pontos maszkegyezés | Eltérő móduszrekesz | CH1..CH7 eltérő rekeszek száma |
|---|---:|---:|---:|---|
| 21.3 -> 21.4 | 95.274% | 85.51% | 14 | 4 / 6 / 7 / 6 / 0 / 8 / 4 |
| 21.4 -> 21.5 | 97.156% | 90.56% | 10 | 2 / 4 / 5 / 2 / 0 / 6 / 4 |
| 21.5 -> 21.6 | 97.635% | 92.23% | 9 | 2 / 4 / 3 / 4 / 0 / 5 / 3 |
| 21.6 -> 21.7 | 97.296% | 84.30% | 13 | 0 / 0 / 0 / 7 / 0 / 6 / 3 |
| 21.7 -> 21.8 | 97.313% | 84.42% | 13 | 0 / 0 / 0 / 7 / 0 / 6 / 3 |
| 21.8 -> 21.9 | 99.606% | 97.24% | 2 | 0 / 0 / 0 / 2 / 0 / 0 / 0 |

A CH5 bit egyetlen szomszédos párban sem változott a hét vizsgált felvétel között. A 21.6 -> 21.7 és 21.7 -> 21.8 átmenetek változásai kizárólag CH4, CH6 és CH7 biteket érintenek. A 21.8 -> 21.9 átmenet pedig kizárólag CH4-et, két szomszédos fázisrekeszben.

Ez a mintázat alátámasztja, hogy a számjegy változása nem egyszerűen egy teljes kijelző-frame globális megváltozása: a különbség kevés, fázisban lokalizált csatornamintára szűkül. A CH-csatorna és a fizikai szegmens közötti megfeleltetés azonban ebből önmagában még nem állapítható meg; a három karakter egyidejű, közös szegmensmodelljébe kell beilleszteni.
