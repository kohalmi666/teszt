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

A 180 lépéses, öt aktív GPIO-s teszt firmware-e elkészült, de ennek mérési eredménye még nincs.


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
