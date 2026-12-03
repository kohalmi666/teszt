# STC1000 kijelzo – visszafejtesi jegyzetek

## Jelenlegi allapot

A jelenlegi `main` gyökérkönyvtárában két teljes hosszúságú 25 µs-os mérés található: `stc1000_capture_35_6.csv` és `stc1000_capture_35_6_v2.csv`. A korábbi minták egy része a main történetében megmaradt, de a jelenlegi faállapotból eltávolításra került. A felhasználó által megadott `a2e28c2` commit a main történetének része; az ottani két 35,4 °C-os ON/BLINK CSV-t külön történeti kontrollpárként elemeztük, de ezek már nem részei a jelenlegi gyökérkönyvtárnak.

A `stc1000_decoder.py` fázisalapú jelanalizáló és referencia-illesztő prototípus. Fontos: ez még nem teljes számjegydekóder. A legközelebbi ismert hullámformát keresi meg; a hasonlósági százalékból önmagában nem szabad új hőmérséklet-értéket állítani. A Cool LED-hez kapcsolódó `0x22` mintázat jelenleg korrelációs jelölt, nem igazolt fizikai LED-hozzárendelés.

## A dumpok formatuma

- A korábbi rögzítések 24 576 mintát, 50 µs-os medián mintaközt és kb. 1 228 750 µs-os időtartamot használnak.
- A V3 rögzítővel készült felvételek 49 152 mintát, 25 µs-os medián mintaközt és ugyancsak kb. 1 228 776 µs-os időtartamot használnak.
- Az oszlopok: Sample, Time_us, CH1 ... CH7.
- A CH1 a 7 bites allapotmaszk 0. bitje.
- A CH5 mind a jelenleg vizsgált 25 felvételben végig 0; ebből nem következik, hogy a fizikai vezeték nincs bekötve.

## Ismetlodo ciklus

A mintak autokorrelacioja es a ciklusfazis szerinti hajtogatas alapjan kozos, kb. 4,011 ms-os periodikus komponens latszik. Az alabbi stabilitas a 80 fazisrekeszben mert leggyakoribb allapotok atlagos aranya.

| Fajl | Periodus (us) | Frekvencia (Hz) | Atlagos fazisstabilitas |
|---|---:|---:|---:|
| 10.0 | 4011.7 | 249.27 | 88.1% |
| 20.9 | 4011.6 | 249.28 | 84.8% |
| 21.3 | 4011.3 | 249.30 | 88.0% |
| 21.4 | 4011.8 | 249.26 | 88.4% |
| 21.8 | 4011.4 | 249.29 | 88.3% |
| 21.9 | 4011.0 | 249.31 | 87.1% |
| 22.0 | 4011.7 | 249.27 | 86.9% |
| 22.1 | 4011.8 | 249.26 | 88.2% |
| 22.2 | 4010.7 | 249.33 | 86.3% |
| 22.4 | 4010.9 | 249.32 | 87.7% |
| 35.4 | 4011.7 | 249.27 | 88.5% |

A felvetelek faziskezdete elterhet. Ezert a referencia-illesztes korbeforgatott faziseltolast is enged. A kesobb felkerult 21.4-es felvetel is illeszkedik a kozos mintahoz: 4 011,8 us periodust es 88,4%-os fazisprofil-stabilitast ad. A legkozelebbi teljes hullamforma a 21.9-es referencia (98,7%-os bitmintazat-hasonlosag, faziseltolas utan); ez hasonlosagi eredmeny, nem onallo homerseklet-dekodolasi bizonyitek.

## Gyakori allapotmaszkok

- `0x2F`: CH1, CH2, CH3, CH4 es CH6 magas.
- `0x40`: CH7 magas.
- `0x20`: CH6 magas.
- `0x08`: CH4 magas.
- `0x04`: CH3 magas.
- `0x60`: CH6 es CH7 magas.
- `0x22`: CH2 es CH6 magas.
- `0x03`: CH1 es CH2 magas.

Az allapotok idoben rendezett sorozata fontosabb, mint az egyes allapotok puszta elofordulasszama.

## Automatikus ellenorzes

A `.github/workflows/validate-stc1000.yml` GitHub Actions feladat Python 3.11 alatt sikeresen leforditotta a programot es lefuttatta az alabbi paros vizsgalatokat. A teljes futas eredmenye: sikeres.

| Par | Bitmintazat-hasonlosag | Pontos allapot-egyezes | Eltero fazisrekeszek |
|---|---:|---:|---:|
| 21.4 / 21.9 | 98,7% | 94,0% | 5 / 80 |
| 21.8 / 21.9 | 99,6% | 97,2% | 2 / 80 |
| 22.1 / 22.4 | 99,1% | 93,4% | 5 / 80 |

A futas naploja: https://github.com/kohalmi666/teszt/actions/runs/46680476130

## Ujabb fazisprofil-kulonbsegek

A legjobb fazisillesztes utan nehany, azonos egesz homersekletu felvetel kozott csak keves, jol lokalizalhato fazisrekesz valtozik:

- **21.8 -> 21.9:** a fazisprofilok 97,2%-os sulyozott pontos allapot-egyezest mutatnak. Ket szomszedos fazisrekeszben a `0x08` allapot `0x00`-ra valt; ezeknek a rekeszeknek a konfidenciaja 97% es 94%. Ez egyetlen kijelzoelem valtozasaval osszeegyeztetheto.
- **22.1 -> 22.4:** az egyezes 93,4%. Ot egymast koveto fazisrekeszben `0x00` helyett `0x08` jelenik meg, magas (73-99%) faziskonfidencia mellett.
- **21.4:** az uj meres 98,7%-os bitmintazat-hasonlosaggal illeszkedik a 21.9-es referenciahoz; a sulyozott pontos allapot-egyezes 94,0%.

A `0x08` maszk CH4 magas szintet jelent, a tobbi mert vonal alacsony. Mivel a `21.8/21.9` es `22.1/22.4` parok csak a tizedesjegyben kulonboznek, a `0x08` valtozasa **jo jelolt egy, a tizedesjegy kijelzeseben reszt vevo LED/szegmens meghajtasara**. A fizikai szegmenst es a polaritast meg nem lehet megnevezni; a GPIO-iranyok/Hi-Z hianya miatt ez egyelore korrelacio, nem bizonyitott LED-par.

A direkt paros vizsgalat parancsa:

```bash
python stc1000_decoder.py stc1000_capture_21_8.csv --compare stc1000_capture_21_9.csv --no-match
```

A 21.x es 22.x felvetelekben a tizedesjegy szerint parositott osszehasonlitasoknal a fazisra illesztett, sulyozott 7 bites hullamforma-tavolsag es a szabvanyos 7-szegmenses szamjegyek LED-Hamming-tavolsaga kozott kb. 0,61 Pearson-korrelacio adodik (12 par alapjan). Ez mersekelt pozitiv kapcsolat: osszhangban van azzal, hogy a kijelzett szamjegy szegmensmintazata megjelenik az IO-jelekben, de a kis mintaszam es a fazisprofilok valtozasa miatt ez meg nem dekoderbizonyitek.

## Charlieplex hipotézis

Het vezetek elmeleti kapacitasa 7 x 6 = 42 iranyitott LED-kapcsolat. Ha a CH5 tenylegesen nem vesz reszt, a hat aktiv vonal elmeleti kapacitasa 6 x 5 = 30.

Ez osszeegyeztetheto a kijelzon becsult LED-elemszammal, de a jelenlegi CSV-kbol a Charlieplexeles nem bizonyithato. A fajlok csak a logikai szinteket tartalmazzak, a GPIO-iranyt es a nagyimpedancias (Hi-Z) allapotot nem. Charlieplexnel ez lenyeges: egy bemenetkent hagyott lab felhuzas vagy lebeges miatt mas merheto szintet adhat, mint az aktiv kimenet.

## A prototipus hasznalata

Python 3.10 vagy ujabb szukseges; kulso csomag nem kell.

Az alapmeres elemzese es a tobbi kalibracios fajllal valo osszehasonlitasa:

```bash
python stc1000_decoder.py stc1000_capture_22_2.csv
```

Uj, meg cimkezetlen felvetel osszehasonlitasa:

```bash
python stc1000_decoder.py uj_felvetel.csv --calibration-dir .
```

Csak a nyers jel elemzese:

```bash
python stc1000_decoder.py uj_felvetel.csv --no-match
```

A fajlnevekben szereplo homerseklet referenciaertek. A prototipus meg nem dekodolja kulon a kijelzo szamjegyeit, csak fazisra illesztett hullamforma-hasonlosagot szamol.

## Kovetkezo szukseges meresek

1. Azonos homersekleten legalabb 3 kulon felvetel (peldaul 22.2), hogy a meresi zaj es a faziseltolas hatasa merheto legyen.
2. A hianyzo tizedesjegyekhez 22.5, 22.6 es 22.7 mintak, lehetoseg szerint tobbszor is.
3. Ha lehetseges, a het MCU-lab iranyanak rogzitese: kimenet magas, kimenet alacsony, bemenet/Hi-Z.
4. A fazisprofilokbol a LED-parok es a fizikai kijelzoszegmensek feltérképezese. Ezutan keszitheto kulon szamjegyeket felismero dekoder.


## Ismételhetőségi vizsgálat: tíz új 21,4 °C-os felvétel

A `Downloads.zip` archívum 11 érvényes CSV-fájlt tartalmaz. A tíz számozott mérés a `stc1000_capture (1).csv`–`stc1000_capture (10).csv` fájlnévvel szerepel; az archívumban van még egy külön `stc1000_capture_0_0.csv` is. A célzott 21,4 °C-os ismételhetőségi elemzés csak a tíz számozott felvételt számolja, és ezeket a korábbi `stc1000_capture_21_4.csv` referenciához is hasonlítja.

Mind a tíz felvétel 24 576 mintát tartalmaz, 50 µs-os mintaközzel és 1 228 750 µs felvételi idővel. A becsült kijelzőciklus:

- átlag: **4 011,82 µs** (kb. 249,26 Hz);
- populációs szórás: **0,29 µs**;
- tartomány: **4 011,30–4 012,10 µs**.

A tíz felvétel között 45 páronkénti összehasonlítás készült:

| Mutató | Eredmény |
|---|---:|
| Fázisprofil-hasonlóság mediánja | 100,00% |
| Fázisprofil-hasonlóság átlaga | 98,65% |
| Fázisprofil-hasonlóság minimuma | 97,06% |
| Pontos állapategyezés mediánja | 100,00% |
| Pontos állapategyezés átlaga | 95,21% |
| Pontos állapategyezés minimuma | 89,58% |

### Két ismétlődő fázisprofil-csoport

A körkörös fáziseltolásra illesztett 80 rekeszes profilok két pontos csoportot alkotnak:

1. **A referencia-profil csoportja (7 felvétel):** `(1)`, `(4)`, `(5)`, `(6)`, `(8)`, `(9)`, `(10)`. Ezek a felvételek a 21,4 °C-os referencia 80 fázisrekeszének állapotmintázatával 100%-osan egyeznek.
2. **Második stabil profilcsoport (3 felvétel):** `(2)`, `(3)`, `(7)`. Ez a három felvétel egymással 100%-osan egyezik a fáziseltolás figyelembevételével, de a 21,4 °C-os referencia-profilhoz képest 10/80 fázisrekeszben eltér.

A három második csoportba tartozó felvétel referenciahasonlósága 97,10–97,17%, pontos állapategyezése 89,73–89,96%. Az eltérések mind a hat aktív vonalat érintik (CH1, CH2, CH3, CH4, CH6, CH7); a CH5 mind a tíz mérésben végig alacsony. Ez **nem véletlenszerű, egyetlen csatornára korlátozódó eltérés**, hanem egy második, ismétlődő fázisprofil. A fizikai oka a CSV-kből önmagában még nem állapítható meg: lehet más kijelzőállapot, vezérlési állapot vagy mérési körülmény, de ezt nem szabad bizonyíték nélkül LED-szegmenshez rendelni.

A korábbi 21,4 °C-os referencia és a tíz új felvétel összevetése:

- hasonlóság mediánja: **100,00%**, átlaga: **99,14%**;
- 7/10 felvétel profilja pontosan megegyezik a referenciával;
- a másik 3 felvétel profilja egymással egyezik, de a referenciától eltér.

### Csatorna-kitöltési tényezők a tíz felvételben

| Csatorna | Magas szint átlaga | Populációs szórás |
|---|---:|---:|
| CH1 | 15,684% | 0,108% |
| CH2 | 20,925% | 0,131% |
| CH3 | 19,811% | 0,163% |
| CH4 | 20,270% | 0,066% |
| CH5 | 0,000% | 0,000% |
| CH6 | 21,520% | 0,145% |
| CH7 | 5,769% | 0,047% |

A kitöltési tényezők stabilitása jó, a fázisprofilok mégis két csoportot mutatnak. Ez arra utal, hogy a puszta átlagos csatornaaktivitás nem elég a kijelzőállapot felismeréséhez: a csatornák **időbeli, fázishelyes mintázatát** is meg kell őrizni.

### Reprodukálható parancs

```bash
python stc1000_repeatability.py Downloads.zip \
  --include-substring "stc1000_capture (" \
  --reference stc1000_capture_21_4.csv
```

A `stc1000_repeatability.py` a ZIP-et közvetlenül olvassa, nem bontja ki a CSV-ket a repóba. A jelentés ismételhetőségi és referenciaprofil-összehasonlítást ad; **nem dekódol hőmérsékletet és nem azonosít fizikai LED-szegmenst**.


## Új mérés az ESP32-C3 GPTimeres rögzítővel: 15,8 °C

A `stc1000_capture_15_8.csv` fájl az új ESP32-C3 rögzítőből származik. A mérés 24 576 mintát tartalmaz, az első és utolsó időbélyeg közötti idő 1 228 750 µs. A medián mintaköz 50 µs, a becsült kijelzőciklus **4 011,8 µs (249,265 Hz)**, a 80 fázisrekeszre számított átlagos módusz-stabilitás 89,73%.

### Időbélyegek és mintavételi jitter

A 24 575 szomszédos időbélyeg-különbség eloszlása:

| Mért mintaköz | Darab |
|---:|---:|
| 43–46 µs összesen | 20 |
| 47 µs | 582 |
| 48 µs | 46 |
| 49 µs | 192 |
| 50 µs | 22 895 |
| 51 µs | 196 |
| 52 µs | 40 |
| 53 µs | 583 |
| 54–57 µs összesen | 21 |

A mintaköz minimuma 43 µs, maximuma 57 µs. Összesen 1 680 intervallum nem pontosan 50 µs; ugyanakkor csak 10 esik az 50 ± 5 µs tartományon kívül. A 47 és 53 µs-os értékek nagyjából szimmetrikusak, ezért ez a minta inkább néhány mikroszekundumos ISR-időzítési ingadozással egyeztethető össze, nem tartós mintavételi frekvenciahibával.

Fontos különbség: a GPTimer riasztása hardveresen periodikus, de a GPIO-regiszter olvasása a callbackben történik. Az eltárolt `Time_us` az ISR-ben mért időpontot jelzi, tehát a jitter a tényleges GPIO-olvasás időzítését is befolyásolhatja. Az időbélyeg nem teszi utólag egyenletessé a mintavételt.

### Csatornaaktivitás

| Csatorna | Magas szint aránya |
|---|---:|
| CH1 | 12,736% |
| CH2 | 17,896% |
| CH3 | 13,900% |
| CH4 | 20,203% |
| CH5 | 0,000% |
| CH6 | 24,361% |
| CH7 | 5,806% |

### Kalibrációs összehasonlítás

A jelenlegi 80 rekeszes, fáziseltolást megengedő referenciaillesztésben a legközelebbi felvétel a **10,0 °C-os** referencia: a bitmintázat-hasonlóság kb. **98,6%**, a pontos állapategyezés kb. **90,3%**. A következő legközelebbi referenciák már érezhetően gyengébbek (35,4 °C: kb. 93,8%; 20,9 °C: kb. 92,5%).

Ez kizárólag hullámforma-hasonlóság. **Nem jelenti azt, hogy a kijelző 10,0 °C-ot mutat**, és nem bizonyítja, hogy a 15,8 °C-os címke hibás. A csatorna-kitöltések közül CH1, CH2 és CH7 közel állnak a 10,0 °C-os referenciához, CH3, CH4 és CH6 viszont eltér; ezért a dekódoláshoz a fázishelyes, teljes állapotsorozatot kell vizsgálni, nem csak a kitöltési tényezőket.

A reprodukálható elemzés:

```bash
python stc1000_decoder.py stc1000_capture_15_8.csv
python stc1000_decoder.py stc1000_capture_15_8.csv --compare stc1000_capture_10_0.csv --no-match
```



## A kijelző nem csak hőmérsékletet jelez

A keresés során talált STC-1000 használati útmutatók alapján a klasszikus, három számjegyes LED-es változatnál legalább három külön információréteget kell szétválasztani:

| Kijelzőelem / állapot | Jelentés |
|---|---|
| Normál számkijelzés | Az NTC-érzékelő által mért aktuális hőmérséklet |
| `Cool` jelző | Hűtőrelé működik; villogásnál kompresszorvédelmi késleltetés |
| `Heat` jelző | Fűtőrelé működik |
| `Set` jelző | Paraméterbeállítási mód |
| Rövid `▲` gombnyomás | F1, beállított célhőmérséklet megjelenítése (jellemzően kb. 2 másodpercig) |
| Rövid `▼` gombnyomás | F2, hiszterézis / visszakapcsolási különbség megjelenítése (jellemzően kb. 2 másodpercig) |
| `S` gomb kb. 3 másodpercig | Paramétermenü: F1, F2, F3, F4; a `Set` jelző világít |
| `EE` | NTC-érzékelő szakadás vagy rövidzár |
| `HH` | Méréstartomány feletti hőmérséklet |
| `E1` / `Er` | Memória-/mentési vagy önteszt-hiba; a pontos kód firmware-változattól függhet |

A gyártói Haswill kézikönyv a három paneljelzőt külön állapotként írja le: a `Cool` világít, ha a hűtés működik, villoghat a kompresszor késleltetése alatt; a `Heat` a fűtést jelzi; a `Set` a beállítási módot. Ugyanez a kézikönyv írja le az F1–F4 paramétermenüt, az `EE` érzékelőhibát és a `HH` tartományhibát. A különböző gyártók és firmware-verziók hibakódjai eltérhetnek.

Források:
- [Haswill: User Manual of STC-1000 Thermostat, 4–6. fejezet](https://storage.googleapis.com/aquarays/f8769d73-user-manual-stc-1000.pdf)
- [Hestore: STC-1000 Operation Instruction](https://www.hestore.hu/prod_getfile.php?id=11997)
- [Magyar nyelvű STC-1000 használati útmutató](https://www.scribd.com/document/715069938/STC-1000-Termosztat-Hasznalati-utmutato)

**Következmény a visszafejtésre:** a hétcsatornás CSV nem tekinthető pusztán hőmérséklet-szegmensmintának. A fizikai kijelzőn legalább a számjegyeket, a mínuszjelet/tizedespontot, a °C jelzést és a Cool/Heat/Set állapotjelzőket külön kell azonosítani. Emellett a normál mérési képernyő, a gyors F1/F2 lekérdezés, a paramétermód és a hibaképernyő külön logikai képernyőállapot.

A jelenlegi hétbites mintákból még nem tudjuk megmondani, melyik CH-vonal melyik fizikai szegmenst vagy visszajelző LED-et kapcsolja. Ehhez időben szinkronizált, jól látható előlapfotó és ugyanabban az állapotban rögzített CSV szükséges. A panelváltozatok között lehetnek eltérések, ezért a felhasználó konkrét készülékének előlapja és firmware-e az irányadó.

## 15,8 °C és 10,0 °C: mely csatornák változnak?

A dekóder 80 fázisrekeszes profilját külön-külön becsült ciklusidővel illesztve a 15,8 °C-os felvétel legközelebbi referenciája továbbra is a 10,0 °C-os fájl:

- ciklusidő: 4 011,8 µs a 15,8 °C-os felvételben és 4 011,7 µs a 10,0 °C-os referenciában;
- fázisprofil-eltolás: 68/80 rekesz;
- súlyozott bitmintázat-hasonlóság: **98,61%**;
- súlyozott pontos állapategyezés: **90,30%**;
- a móduszos fázisprofil 8/80 rekeszben tér el az illesztés után.

A nyolc eltérő rekesz nem szóródik szét az összes vezetéken, hanem három csatornára koncentrálódik:

| Illesztett fázisrekesz | 15,8 °C | 10,0 °C | Eltérés |
|---:|---:|---:|---|
| 45–46 | 0x00 | 0x04 | CH3 aktív a 10,0 °C-os referenciában |
| 57–59 | 0x20 | 0x00 | CH6 aktív a 15,8 °C-os felvételben |
| 77–79 | 0x08 | 0x00 | CH4 aktív a 15,8 °C-os felvételben |

A csatorna-kitöltési tényezők különbsége is ugyanebbe az irányba mutat: CH3 **−3,104 százalékpont**, CH4 **+2,869 százalékpont**, CH6 **+2,873 százalékpont** a 10,0 °C-os referenciához képest. A többi négy csatorna kitöltése közel azonos.

Ez a koncentrált változás összeegyeztethető azzal, hogy a két eltérő számsor más szegmenskombinációt igényel. De mivel a Cool/Heat/Set LED-ek is ugyanannak a multiplexelt kijelzőnek a részei lehetnek, a három csatornát még nem nevezhetjük konkrét számjegy-szegmensnek. A képernyőfotó és az üzemállapot egyidejű rögzítése nélkül a számjegy- és státuszjelzés hatását nem lehet teljes bizonyossággal szétválasztani.

## Következő mérési protokoll

A következő felvételeknél azonos hőmérsékleten és azonos működési állapotban legalább három ismétlés szükséges. A CSV mellé minden felvételhez érdemes megadni:

1. a kijelzőn látható teljes értéket és a °C jelzést;
2. a Cool és Heat lámpa állapotát (ki/be/villog), valamint a Set lámpa állapotát;
3. normál képernyő, F1/F2 gyors lekérdezés vagy F1–F4 paramétermód volt-e;
4. a fotó készítésének időpontját vagy a felvétel sorszámát, hogy a kép és a CSV párosítható legyen.

Első körben a normál mérési képernyőt, a Cool aktív, a Heat aktív és a kompresszorkésleltetés-villogás állapotát kell külön-külön rögzíteni. A paramétermód F1–F4 képernyői külön mérési sorozatot kapjanak. Hibát szándékosan előidézni nem szükséges; az `EE`/`HH` kódok értelmezéséhez a kézikönyv és egy biztonságos, dokumentált képernyőfotó elegendő.


## Újabb ESP32-C3 felvételek: 19,5 és 19,7 °C

A repóba utólag bekerült két új felvétel: `stc1000_capture_19_5.csv` és `stc1000_capture_19_7.csv`. Mindkettő 24 576 mintát tartalmaz, és a mérés első és utolsó időbélyege közötti idő 1 228 750 µs.

| Mutató | 19,5 °C | 19,7 °C |
|---|---:|---:|
| Becsült kijelzőciklus | 4 012,1 µs | 4 012,6 µs |
| Frekvencia | 249,246 Hz | 249,215 Hz |
| 80 rekeszes módusz-stabilitás | 89,82% | 90,15% |
| Mintaköz minimuma | 43 µs | 39 µs |
| Mintaköz mediánja | 50 µs | 50 µs |
| Mintaköz maximuma | 57 µs | 62 µs |
| Nem pontosan 50 µs-os intervallumok | 794 | 725 |
| 45–55 µs tartományon kívüli intervallumok | 13 | 14 |

A mintavétel mediánja mindkét esetben 50 µs. A rögzítő által eltárolt időbélyegek néhány ritka szélső eltérést is mutatnak; a 19,7 °C-os felvételnél a megfigyelt tartomány szélesebb (39–62 µs). Ezt a dekódernek továbbra is időbélyeg-alapon kell kezelnie, nem szabad minden mintát mesterségesen egyenletes 50 µs-os rácsra visszaírni.

### 19,5 °C és 19,7 °C közvetlen összehasonlítása

A külön-külön becsült ciklusidővel készített, 80 rekeszes fázisprofilok a 0. eltolással illeszthetők:

- súlyozott bitmintázat-hasonlóság: **95,45%**;
- súlyozott pontos állapategyezés: **82,16%**;
- eltérő móduszos fázisrekeszek: **16/80**.

A csatornánkénti magas szintű kitöltés:

| Csatorna | 19,5 °C | 19,7 °C | Változás |
|---|---:|---:|---:|
| CH1 | 12,756% | 12,634% | −0,122 százalékpont |
| CH2 | 18,005% | 17,790% | −0,215 százalékpont |
| CH3 | 16,866% | 16,878% | +0,012 százalékpont |
| CH4 | 17,306% | 11,605% | **−5,701 százalékpont** |
| CH5 | 0,000% | 0,000% | 0 |
| CH6 | 24,361% | 18,840% | **−5,521 százalékpont** |
| CH7 | 5,782% | 2,897% | **−2,885 százalékpont** |

A fő kitöltésváltozás CH4, CH6 és CH7 vonalon jelentkezik. A stabil, magas biztonságú fázisrekeszek között a 19,5 °C-os mintában a CH6+CH7 együtt aktív a 51–53. rekesz körül, a CH4 pedig az 56–60. rekesz körül; ezek a részek a 19,7 °C-os felvételben jórészt eltűnnek.

Ez két, egymással versengő magyarázatot hagy nyitva:

1. a 19,5 → 19,7 változás miatt a kijelzett tizedesjegy más LED-szegmenseket igényel;
2. a mérés közben a Cool/Heat/Set állapot vagy más működési feltétel is megváltozott, és ennek jelzője ugyanazon a multiplexelt vezetékhálózaton jelenik meg.

A CSV önmagában nem választja szét a két magyarázatot. A közel azonos hőmérsékletértékek közötti különbség miatt ez most az egyik legfontosabb páros mérés, de a kijelző állapotáról készült fotó vagy kézzel feljegyzett Cool/Heat/Set állapot nélkül nem szabad a változó CH4/CH6/CH7 vonalakat kizárólag a tizedesjegyhez rendelni.

### Hasonlóság a régebbi referenciákhoz

A 19,5 °C-os felvétel legközelebbi profilja a 15,8 °C-os fájl (97,14% bitmintázat-hasonlóság; 89,58% pontos állapategyezés). Utána a 10,0 °C-os referencia következik (96,13%; 83,97%).

A 19,7 °C-os felvétel legközelebbi profilja a 10,0 °C-os referencia (97,49%; 85,19%), majd a 15,8 °C-os fájl (97,04%; 82,04%). A 19,5 és 19,7 °C-os felvétel egymáshoz képest 95,45%-os bitmintázat-hasonlóságú.

Ezek nem hőmérséklet-dekódolási eredmények. A nagy bitmintázat-hasonlóság azt mutatja, hogy a multiplexelési szerkezet közös, de a pontos állapategyezés jóval kisebb; a kijelző állapotát és a számjegyeket külön kell dekódolni.



## A fázisprofil és a teljes állapoteloszlás nem ugyanaz

A 80 rekeszes móduszprofil csak az egyes fázisrekeszek leggyakoribb 7 bites állapotát veti össze. Ez hasznos a stabil digitális mintázat megkereséséhez, de figyelmen kívül hagyja, hogy az adott rekeszben a többi állapot milyen gyakran fordult elő. A többállapotú viselkedés vizsgálatára a diagnosztikai eszköz a teljes 128 lehetséges maszk fázisonkénti eloszlását is összehasonlítja, súlyozott teljes variációs távolsággal (TVD). A 100% azonos eloszlást, a kisebb százalék nagyobb eloszláskülönbséget jelent.

### 15,8 °C és 10,0 °C

| Fázisrekesz | Módusz bit-hasonlóság | Pontos módusz-egyezés | Teljes eloszlás-hasonlóság |
|---:|---:|---:|---:|
| 40 | 98,72% | 91,06% | 86,76% |
| 80 | 98,61% | 90,30% | 86,18% |
| 160 | 98,68% | 90,75% | 85,53% |
| 320 | 98,32% | 89,76% | 84,99% |

A módusz bit-hasonlóság nagyon magas, de a teljes eloszlás minden vizsgált felbontásnál csak 85–87% körül van. Ez azt jelenti, hogy a két felvétel domináns szegmensmintázata közel áll egymáshoz, de a rekeszekben megfigyelt teljes állapoteloszlás nem azonos.

### 19,5 °C és 19,7 °C

| Fázisrekesz | Módusz bit-hasonlóság | Pontos módusz-egyezés | Teljes eloszlás-hasonlóság |
|---:|---:|---:|---:|
| 40 | 94,87% | 78,84% | 77,65% |
| 80 | 95,45% | 82,16% | 76,02% |
| 160 | 97,62% | 87,71% | 86,68% |
| 320 | 97,84% | 87,93% | 86,18% |

Itt a rekeszszám megválasztása erősebben befolyásolja az eredményt. A 40/80 rekeszes felbontás egyes átmeneti tartományokat összevon; 160/320 rekesznél jobban elkülönülnek a fázisrészek, de rekeszenként kevesebb minta jut (átlagosan 154, illetve 77 minta). Ezért a finomabb felbontás sem automatikusan jobb: a módusz- és teljes-eloszlás-pontszámot a rekeszszámmal és az átlagos rekeszenkénti mintaszámmal együtt kell megadni.

**Gyakorlati szabály:** az összehasonlítás elsődleges, egységes mutatója maradjon a 80 rekeszes profil, de minden új páros mérésnél mellette kell közölni a teljes állapoteloszlást és a 40/80/160/320 felbontású érzékenységi táblát. Egyetlen hasonlósági százalék alapján nem szabad hőmérsékletet vagy fizikai LED-szegmenst azonosítani.

Reprodukálható parancsok:

```bash
python stc1000_profile_diagnostics.py --compare stc1000_capture_15_8.csv stc1000_capture_10_0.csv
python stc1000_profile_diagnostics.py --compare stc1000_capture_19_5.csv stc1000_capture_19_7.csv
```


## Korrekció: a 21,4 °C-os ismétlések nem bizonyítanak két külön kijelzőállapotot

A korábbi „két pontos csoport” megállapítás kizárólag a 80 rekeszes, fázisonkénti leggyakoribb (módusz) állapotot hasonlította össze. Ebből önmagában túl erős lenne két külön fizikai kijelzőállapotra következtetni. A mélyebb diagnosztika most minden körkörös fáziseltolást megvizsgál, a teljes 128 lehetséges 7 bites maszk fázisonkénti eloszlását is összehasonlítja, és 40/80/160/320 rekeszes felbontásban megismétli az illesztést.

### Nyers ismétlések azonossága

- A (2) és (3) felvétel 24 576 elemű, hétcsatornás maszksorozata bájtról bájtra azonos. A maszksorozat SHA-256 ujjlenyomatának első 16 hexadecimális karaktere mindkettőnél: `f3b2b787f37775e6`. Ezek ezért nem tekinthetők két független jelalak-megfigyelésnek.
- A (7) felvétel maszksorozata eltér (ujjlenyomat-prefix: `0c2ce84395337d48`), de a 80 rekeszes móduszprofilja a (2)-vel egy körkörös eltolás után pontosan egyezik.

### A 21,4 °C-os referenciával való egyezés felbontás szerint

| Felvétel | Rekesz | Módusz bit-hasonlóság | Pontos módusz-egyezés | Teljes eloszlás hasonlósága |
|---|---:|---:|---:|---:|
| (2) és azonos (3) | 40 | 95,331% | 92,381% | 83,891% |
| (2) és azonos (3) | 80 | 97,102% | 89,729% | 88,069% |
| (2) és azonos (3) | 160 | 99,081% | 97,498% | 93,557% |
| (2) és azonos (3) | 320 | 99,858% | 99,691% | 92,695% |
| (7) | 40 | 97,837% | 93,124% | 88,974% |
| (7) | 80 | 97,168% | 89,957% | 86,890% |
| (7) | 160 | 99,277% | 98,298% | 95,053% |
| (7) | 320 | 99,857% | 99,680% | 92,917% |

A „teljes eloszlás hasonlósága” a 128 lehetséges maszk fázisonkénti empirikus eloszlásainak súlyozott teljes variációs távolságából számolt komplementer: 100% × (1 − TVD). Ez nem ugyanaz a mutató, mint a leggyakoribb maszkok bitenkénti hasonlósága. A táblázat azt mutatja, hogy a 80 rekeszes móduszprofilban látszó 10/80 eltérés nagy része a nagyobb rekeszszámnál eltűnik: 320 rekesznél már csak 2/320 móduszrekesz tér el mindkét alternatív felvételnél. Ugyanakkor a teljes eloszlások 320 rekesznél is körülbelül 92,7%-os egyezést adnak, tehát a minták időbeli eloszlása nem teljesen azonos.

A különbség oka nem dönthető el ebből az adathalmazból. Lehetséges magyarázat a fázishajtogatás és a véges mintavétel érzékenysége, a scan-periódus becslésének eltérése, illetve valódi időbeli jelingadozás. A legjobb körkörös illesztés mindegyik vizsgált összehasonlításban egyértelmű volt; a 80 rekeszes eltérés tehát nem több egyformán jó fáziseltolás közötti választás eredménye. A nagyobb felbontású módusz-egyezés **nem bizonyítja**, hogy a fizikai kijelzőállapot teljesen azonos, csak azt, hogy a domináns fázisállapot-sorrend nagyon közel áll egymáshoz.

A külön `stc1000_capture_0_0.csv` ZIP-tag ettől is lényegesen eltér: a 21,4 °C-os referenciához 59,029%-os teljes eloszlás-hasonlóságot adott. Ezt külön mérésként kell kezelni; a fájlnév önmagában nem igazolja a tényleges kijelzett hőmérsékletet.

A jelenlegi következtetés: a (2) és (3) maszksorozata azonos, a (7) ugyanazt a domináns 80/320 rekeszes ciklusmintát adja, de eloszlásszinten maradnak eltérések. A három felvételt ezért nem szabad bizonyíték nélkül „másik hőmérsékletként” vagy külön fizikai LED-szegmensmintaként címkézni.


## Új 19,4–20,0 °C-os felvételek és a 25 µs-os mintavétel

A repó újabb mérései közé bekerült a 19,4 °C-os 50 µs-os felvétel, valamint három rövidebb, 25 µs-os mintaközre készült felvétel: 19,7 °C, 19,9 °C és 20,0 °C. Ezekkel ellenőrizhető, hogy az 50 µs-os mérésből ismert jelalak 25 µs-os mintavételnél is visszatér-e.

### Mintavételi és ciklusidő-adatok

| Fájl | Minták | Medián mintaköz | Megfigyelt tartomány | Időtartam | Scan-ciklus |
|---|---:|---:|---:|---:|---:|
| 19,4 °C | 24 576 | 50 µs | 43–58 µs | 1 228 755 µs | 4 012,7 µs |
| 19,5 °C | 24 576 | 50 µs | 43–57 µs | 1 228 750 µs | 4 012,1 µs |
| 19,7 °C (50 µs) | 24 576 | 50 µs | 39–62 µs | 1 228 750 µs | 4 012,6 µs |
| 19,7 °C (25 µs) | 12 288 | 25 µs | 18–31 µs | 307 175 µs | 4 012,0 µs |
| 19,9 °C (25 µs) | 12 288 | 25 µs | 18–33 µs | 307 175 µs | 4 012,5 µs |
| 20,0 °C (25 µs) | 12 288 | 25 µs | 18–32 µs | 307 175 µs | 4 012,3 µs |

A scan-ciklus mindegyik felvételben kb. 4,012 ms (249,2 Hz). A 25 µs-os felvételek 12 288 mintája a 50 µs-os felvételek 24 576 mintájának csak a fele, és az időtartamuk is negyedakkora: kb. 0,307 s az 1,229 s helyett. Ezért a 25 µs-os mérés kétszeres időbeli mintavételi felbontást ad, de kevesebb kijelzőciklust fed le (kb. 76-ot a kb. 306 helyett).

A 19,4 °C-os fájlban feltűnően nagyobb a timestamp-jitter: a 24 575 mintaközből 3 380 nem pontosan 50 µs, ebből 1 130 darab 45 µs és 1 144 darab 55 µs. A többi 50 µs-os felvételnél ez jóval ritkább. Ez rögzítő-időzítési sajátosság, nem a kijelzett jelalak bizonyított változása. A 25 µs-os fájloknál a medián mintaköz pontosan 25 µs; a 19,9 °C-os fájlban az időbélyegek ingadozása nagyobb, mint a 19,7 és 20,0 °C-os 25 µs-os felvételben.

### Keresztellenőrzés azonos hőmérséklet-címkénél

A 19,7 °C-os hőmérséklethez két külön mintavételi beállításból is van felvétel:

- a 80 rekeszes móduszprofil bit-hasonlósága: **98,16%**;
- pontos móduszállapot-egyezés: **95,33%**;
- teljes 128 állapotú fáziseloszlás hasonlósága: **88,36%**.

Ez jó bizonyíték arra, hogy a 25 µs-os rögzítő a 50 µs-os felvétel domináns mintázatát reprodukálja. A teljes állapoteloszlás még nem teljesen azonos, ami részben a rövidebb mérési időből és a ritkább fázisrekeszekből adódhat.

### Közel azonos hőmérsékletű felvételek

| Pár | Módusz bit-hasonlóság | Pontos módusz-egyezés | Teljes eloszlás |
|---|---:|---:|---:|
| 19,4 / 19,5 °C | 98,69% | 94,07% | 92,31% |
| 19,5 / 19,9 °C (25 µs) | 98,90% | 97,20% | 91,19% |
| 19,7 °C (50 / 25 µs) | 98,16% | 95,33% | 88,36% |
| 19,7 / 19,9 °C (25 µs) | 96,86% | 85,32% | 83,18% |
| 19,9 / 20,0 °C (mindkettő 25 µs) | 91,09% | 71,10% | 68,15% |

A 19,5 °C-os 50 µs-os és a 19,9 °C-os 25 µs-os felvétel közel áll egymáshoz: csatorna-kitöltési tényezőik különbsége minden csatornán 0,6 százalékpont alatti. Ezzel szemben a 19,7 °C-os és 19,9 °C-os 25 µs-os profil érdemben eltér, és a 19,9 → 20,0 °C átmenetnél az összes aktív csatorna aktivitása megváltozik. Ez utóbbi összhangban van azzal, hogy a kijelzőn nem csak a tizedesjegy, hanem az egész számjegyek is változnak.

**Értelmezési hipotézis, nem bizonyított megfejtés:** a 19,5/19,9 pár közel azonos profilja, a 19,7 felvétel külön mintázata és a 19,9/20,0 nagyobb eltérése összeegyeztethető a számjegyek hétszegmenses mintázatának változásával. Ugyanakkor a Cool/Heat/Set állapotjelzők is ugyanabban a multiplexelt kijelzőmezőben lehetnek, ezért a reléállapot hatását fénykép vagy külön állapotnapló nélkül továbbra sem lehet kizárni. A következő fizikai megfejtéshez ezeknek a jelzőknek a mérés pillanatában látható állapotát kell a CSV-hez párosítani.

### Reprodukálható parancsok

```bash
python stc1000_decoder.py stc1000_capture_19_4.csv
python stc1000_profile_diagnostics.py --compare stc1000_capture_19_5.csv stc1000_capture_19_9_25us.csv
python stc1000_profile_diagnostics.py --compare stc1000_capture_19_7_25us.csv stc1000_capture_20_0_25us.csv
python stc1000_profile_diagnostics.py --compare stc1000_capture_19_7.csv stc1000_capture_19_7_25us.csv
```


### Többfelbontású ellenőrzés az új 25 µs-os felvételekkel

A 80 fázisrekeszes alapmutató mellett a móduszprofil és a teljes 128 állapotú eloszlás 40/80/160/320 rekeszes összehasonlítását is elvégeztem. A következő táblázat a teljes eloszlások hasonlóságát mutatja:

| Összehasonlítás | 40 rekesz | 80 rekesz | 160 rekesz | 320 rekesz |
|---|---:|---:|---:|---:|
| 19,5 / 19,9 °C (25 µs) | 76,96% | 91,19% | 89,81% | 91,52% |
| 19,7 °C (50 / 25 µs) | 90,22% | 88,36% | 95,22% | 93,35% |
| 19,7 / 19,9 °C (25 µs) | 68,60% | 83,18% | 81,93% | 81,82% |
| 19,9 / 20,0 °C (25 µs) | 64,01% | 68,15% | 68,75% | 71,17% |

A 19,7 °C-os azonos címkéjű 50/25 µs mérés 160 rekesznél 99,70% módusz bit-hasonlóságot és 99,02% pontos móduszállapot-egyezést ad; a teljes eloszlás hasonlósága 95,22%. Ez a mintavételi módok közötti jó reprodukálhatóság legerősebb bizonyítéka a jelenlegi adatok között.

A 19,5/19,9 °C-os pár 80–320 rekesznél stabilan nagyon hasonló (a módusz bit-hasonlóság 98,90–99,45%, a pontos állapategyezés 97,20–98,70%). A 19,7/19,9 pár viszont minden felbontásnál kevésbé hasonló. A 19,9/20,0 pár teljes eloszlásának hasonlósága minden vizsgált felbontásban csak 64–71%, és a módusz bit-hasonlóság is 91–93% körül marad. Ez jól elkülöníti a 20,0 °C-os profilt a 19,9 °C-ostól.

A 25 µs-os mérés rövidsége miatt a 320 rekeszes profil átlagosan csak 38 mintát tartalmaz rekeszenként; ezért a 320-as eredményt érzékenységi ellenőrzésként, nem elsődleges pontszámként kell értelmezni. A 80 és 160 rekesz közötti egyezés a 19,7 °C-os azonos mérési értékű párnál különösen informatív.

### Fontos pontosítás az STC-1000 jelzőiről és riasztásairól

A klasszikus Elitech STC-1000 dokumentációja három tényleges paneljelzőt nevez meg: **Cool**, **Heat** és **Set**. A Cool folyamatos fénye a hűtőkimenetet, villogása a kompresszorvédelmi késleltetést jelzi; a Heat a fűtőkimenetet, a Set a beállítási módot jelzi. A hiba-/riasztási funkciók külön képernyőállapotként jelenhetnek meg (pl. `EE`, `HH`, egyes változatokban `Er`), és hangjelzést is adhatnak. A termékoldalakon látható Alarm/Sensor/Delay piktogramok jellemzően funkciómagyarázó ikonok, nem feltétlenül további, külön fizikai kijelző-LED-ek. A pontos kódtábla és menüviselkedés készülékváltozattól és firmware-től függhet.

A magyar nyelvű Elitech kézikönyv a három paneljelzőt, az F1 célhőmérséklet/F2 különbség gyors lekérdezést, az F1–F4 paramétermenüt, valamint az EE/HH hibaképernyőket írja le: https://www.szivattyualkatresz.hu/custom/celsiustrade/image/data/Leirasok/H%C5%91m%C3%A9rs%C3%A9klet_p%C3%A1ra/STC-1000%20Termoszt%C3%A1t%20Haszn%C3%A1lati%20%C3%BAtmutat%C3%B3.pdf. Az Elitech UK termékoldala szintén külön nevezi meg a hőmérsékletmérést/-kijelzést, a sensor fault alarmot, az over-temperature alarmot és a compressor protection delay funkciót: https://elitech.uk.com/products/stc-1000.

Ez alapján a további dekódernek legalább három réteget kell külön kezelnie: (1) numerikus kijelzés és tizedespont/°C, (2) Cool/Heat/Set jelzőállapot, (3) külön hibakód- és paramétermód-képernyők.


## V3 rögzítővel készült teljes hosszúságú 25 µs-os mérések

A repóban négy teljes hosszúságú V3 felvétel található: 22,4 °C, 22,5 °C, 22,7 °C és 23,3 °C címkével. Mindegyik 49 152 mintát tartalmaz, a teljes mérési ablak kb. 1 228 776 µs. A becsült kijelzőciklusuk 4 011,1–4 011,6 µs (kb. 249,28–249,31 Hz). Ezek a mérések a korábbi 50 µs-os, 24 576 mintás, kb. 1,229 másodperces sorozattal közel azonos ideig tartanak, de kétszeres időbeli felbontásúak.

### 23,3 °C V3 rögzítés részletei

| Mutató | Érték |
|---|---:|
| Mintaszám | 49 152 |
| Időtartam | 1 228 775 µs |
| Mintaköz mediánja | 25 µs |
| Mintaköz tartománya | 14–37 µs |
| Nem medián 25 µs-os intervallumok | 1 948 / 49 151 |
| A 20–30 µs tartományon kívüli intervallumok | 27 |
| Becsült scan-ciklus | 4 011,6 µs |
| Becsült frissítési frekvencia | 249,277 Hz |
| 80 rekeszes módusz-stabilitás | 88,92% |

A 23,3 °C-os V3 felvétel csatorna-kitöltési tényezői:

| Csatorna | Magas szint aránya |
|---|---:|
| CH1 | 18,675% |
| CH2 | 23,881% |
| CH3 | 22,699% |
| CH4 | 20,221% |
| CH5 | 0,000% |
| CH6 | 27,287% |
| CH7 | 8,677% |

A mintaközök túlnyomó többsége 25 µs. A ritka 14–37 µs közötti szélső értékeket a tényleges időbélyegek megőrzik. A GPTimer hardveres riasztása periodikus, de a GPIO-leolvasás és az időbélyegzés szoftveres ISR-ben történik, ezért a mentett időpont a callback késését is tartalmazhatja. A 23,3 °C-os fájlban a 49 151 intervallumból 27 esik a 20–30 µs tartományon kívül; ez kb. 0,055%. A 22,5 °C-os V3 felvételben feltűnőbb a 18 és 32 µs-os intervallumok száma (1 109, illetve 1 131), ezért azt az ismétlődő fázisprofil mellett külön időzítési ellenőrzéssel kell kezelni.

### A V3 sorozat egymás közötti összehasonlítása

| Pár | Bitmintázat-hasonlóság | Pontos módusz-egyezés | Teljes eloszlás hasonlósága |
|---|---:|---:|---:|
| 22,4 / 22,5 °C | 96,10% | 85,90% | 82,33% |
| 22,4 / 22,7 °C | 98,32% | 88,25% | 85,17% |
| 22,5 / 22,7 °C | 95,06% | 79,96% | 74,58% |
| 22,5 / 23,3 °C | **99,14%** | **93,97%** | **92,73%** |
| 22,7 / 23,3 °C | 95,06% | 80,68% | 75,49% |

A 22,5 és 23,3 °C-os felvétel domináns fázisprofilja különösen közel áll egymáshoz. A legjobb 80 rekeszes illesztés után öt fázisrekeszben térnek el a móduszmaszkok: három rekeszben CH6, két rekeszben CH4 változik. Ez összeegyeztethető azzal, hogy a számjegyek egyes szegmensmeghajtásai változnak, de a fizikai szegmenst vagy a Cool/Heat/Set jelzőt ezekből a CSV-kből még nem lehet azonosítani.

### Keresztellenőrzés: azonos 22,4 °C-os címke két rögzítővel

A korábbi 50 µs-os stc1000_capture_22_4.csv és a V3 25 µs-os stc1000_capture_22_4_v3.csv összevetése:

| Rekesz | Módusz bit-hasonlóság | Pontos módusz-egyezés | Teljes eloszlás hasonlósága |
|---:|---:|---:|---:|
| 40 | 100,000% | 100,000% | 90,387% |
| 80 | 100,000% | 100,000% | 89,760% |
| 160 | 100,000% | 100,000% | 87,469% |
| 320 | 99,846% | 99,552% | 95,554% |

Ez erős keresztellenőrzés: a két külön mintavételi mód a domináns fázisprofilban 80/160 rekesznél tökéletesen egyezik, és 320 rekesznél is csak négy móduszrekesz tér el. A teljes állapoteloszlás kevésbé egyezik, részben a különböző mintavételi felbontás és az egyes rekeszek eltérő mintaszáma miatt. A V3 adatsor tehát a régi felvételekhez kapcsolható.

### A 23,3 °C-os felvétel korábbi referenciái

| Referencia | Bitmintázat-hasonlóság | Pontos egyezés | Teljes eloszlás |
|---|---:|---:|---:|
| 20,9 °C | 98,737% | 91,161% | 84,761% |
| 22,2 °C | 98,686% | 92,856% | 86,994% |
| 21,3 °C | 98,262% | 90,667% | **87,396%** |
| 22,0 °C | 98,184% | 87,288% | 84,318% |
| 20,0 °C (25 µs) | 97,754% | 84,277% | 82,858% |

A rangsorok nem ugyanazt jelentik: a 20,9 °C-os referencia adja a legmagasabb módusz bit-hasonlóságot, a 22,2 °C-os a legmagasabb pontos módusz-egyezést a felsoroltak közül, a 21,3 °C-os pedig a legmagasabb teljes fáziseloszlás-hasonlóságot. Egyik sem dekódolja a 23,3 °C-os kijelzőértéket; ezek csak közeli hullámforma-referenciák.

### Csatorna-kitöltés a V3 sorozatban

| Címke | CH1 | CH2 | CH3 | CH4 | CH5 | CH6 | CH7 |
|---|---:|---:|---:|---:|---:|---:|---:|
| 22,4 °C | 18,571 | 23,851 | 19,779 | 23,112 | 0 | 21,564 | 5,784 |
| 22,5 °C | 18,579 | 23,853 | 22,624 | 23,045 | 0 | 24,382 | 8,681 |
| 22,7 °C | 18,701 | 23,932 | 22,729 | 17,391 | 0 | 18,974 | 5,756 |
| 23,3 °C | 18,675 | 23,881 | 22,699 | 20,221 | 0 | 27,287 | 8,677 |

A CH1 és CH2 közel állandó, a CH5 végig nulla. A CH3, CH4, CH6 és CH7 viszont a sorozatban több lépcsőben változik. Ez a viselkedés összhangban van az időmultiplexelt számjegyek és állapotjelzők kombinációjával, de a csatornák fizikai szerepe továbbra sem rendelhető hozzá egyetlen konkrét számjegyhez vagy jelzőfényhez pusztán a kitöltési tényező alapján.

### Reprodukálható elemzés

```bash
python stc1000_capture_report.py stc1000_capture_23_3_v3recorder.csv
python stc1000_capture_report.py stc1000_capture_22_4_v3.csv
```

A riport minden más CSV-fájllal összehasonlítja a célmérést, külön rangsorolva a móduszprofilt és a teljes állapoteloszlást, majd a legközelebbi és azonos címkéjű referenciáknál 40/80/160/320 fázisrekeszes érzékenységi elemzést készít.

**Kutatási következtetés:** a 22,4 °C-os azonos címkéjű keresztellenőrzés igazolja, hogy a V3 rögzítő összevethető a régi rendszerrel. A 22,5/23,3 °C-os kiugróan nagy egyezés és a 22,7 °C-os eltérő profil azt mutatja, hogy a változás nem írható le egyszerűen a hőmérséklet monoton függvényeként. A következő lépés a szinkronizált előlapfotó és a Cool/Heat/Set állapotnapló párosítása a V3 mérésekkel.


A 22,5 / 23,3 °C-os V3 pár 160 és 320 rekeszes összehasonlítása is ugyanazt a két változó csatornát emeli ki. 320 rekesznél a módusz bit-hasonlóság 99,126%, a pontos állapategyezés 93,884%, a teljes eloszlás hasonlósága 91,660%; a 20 eltérő móduszrekeszben kizárólag CH4 és CH6 változik (10-10 rekeszben). A 80 rekeszes profil ugyanezt mutatja kisebb felbontásban: három fázisrekeszben CH6, két rekeszben CH4 tér el, magas konfidenciával. Ez erősebb jelölt egy kis számjegy-/állapotjelző-különbségre, mint egy globális jelszint-eltolódás, de az előlapfotó hiánya miatt a konkrét fizikai LED-funkció továbbra sem azonosítható.

Fontos, hogy a V3 sorozat címkéi között a profilhasonlóság nem monoton: a 22,5 / 23,3 pár sokkal közelebb áll egymáshoz, mint a 22,5 / 22,7 pár. Ezért a címkézett hőmérséklet önmagában nem magyarázza meg a hét vezeték teljes mintázatát. A kijelzett számjegyek mellett az üzemállapot (Cool/Heat), a kompresszorkésleltetés és a Set mód is lehetséges magyarázó változó.


## ESP32-C3 kijelző-GPIO tesztfirmware

A 2026-12-02-i tesztfirmware a `esp32c3_stc1000_display_test/esp32c3_stc1000_display_test.ino` útvonalon található.

- Célhardver: ESP32-C3 SuperMini, Arduino-ESP32 core 3.x.
- Kijelzővezetékek sorrendje: CH1..CH7 = GPIO {6, 7, 0, 1, 10, 20, 21}.
- Nincs Serial/UART debug vagy soros port inicializálás.
- Bootkor minden kijelző-GPIO lebegő bemenet (Hi-Z), belső felhúzás/lehúzás nélkül.
- A webes AP felület egyenként teszteli a 42 irányított GPIO-párt. Egyszerre csak egy forrás HIGH és egy nyelő LOW; a többi öt vonal Hi-Z.
- Impulzus: 100 µs minden 4000 µs-os periódusban (2,5% névleges kitöltés).
- A teszt kézzel indítható és azonnal leállítható; leállításkor mind a hét GPIO Hi-Z.
- Fontos: a VCC/GND felé mért megaohmos ellenállás önmagában nem bizonyítja a LED-ek soros áramkorlátozását. A kijelzővonalakat az eredeti vezérlő kimeneteiről elektromosan le kell választani / garantáltan Hi-Z állapotba kell hozni, különben kimeneti ütközés lehetséges.
- Ez diagnosztikai GPIO-párteszt, nem végleges szegmens-hozzárendelés és nem hőmérséklet-dekóder.


## Eredeti LED mapper – valódi GPIO-meghajtás (2026-12-02)

Az eredeti `esp32c3_led_mapper/esp32c3_led_mapper.ino` firmware át lett alakítva tényleges elektromos LED-pártesztre; nem készült külön tesztprogram a mapper helyett.

- GPIO-sorrend: CH1..CH7 = `{6, 7, 0, 1, 10, 20, 21}`.
- A 42 lépés a hét vonal összes irányított, önmagát kizáró párját járja be (7 × 6).
- Az adott lépés forrásvezetéke HIGH, nyelővezetéke LOW; a maradék öt GPIO bemenet/Hi-Z.
- Meghajtás: 1 ms bekapcsolás / 10 ms periódus (10% kitöltés).
- A böngészős Előző/Következő léptetés a megfelelő GPIO-párt ténylegesen aktiválja.
- Külön GPIO STOP gomb és `/api/stop` végpont állítja le a meghajtást; ilyenkor mind a hét vonal Hi-Z.
- Induláskor mind a hét vonal Hi-Z; a firmware nem inicializál soros portot és nem végez soros kommunikációt.
- Wi-Fi AP: SSID `STC1000-LED-Mapper`, jelszó `stc1000test`, kezelőfelület `http://192.168.4.1`.
- A mapper kézi LED-jelölései és JSON/CSV exportja megmaradtak.

**Hardveres óvintézkedés:** az eredeti STC vezérlő kimeneteit a teszt idejére le kell választani a hét kijelzővonalról, vagy garantáltan nagyimpedanciás állapotba kell hozni. A VCC/GND felé mért nagy ellenállás önmagában nem igazolja az áramkorlátozó ellenállás meglétét. Első bekapcsoláskor ellenőrizd az áramfelvételt és a melegedést. A firmware forrása GitHubra frissítve; fizikai hardvertesztről még nincs visszajelzés.

## Wi-Fi kliensmód visszaállítása (2026-12-02)

Az eredeti mapper korábbi Wi-Fi viselkedése visszakerült a GPIO-meghajtás megtartásával:

- Elsődlegesen Wi-Fi kliens (STA) módot próbál használni.
- A hálózati adatok a firmware elején állíthatók be: `WIFI_SSID` és `WIFI_PASSWORD`. A `YOUR_WIFI_SSID` alapértelmezett helyőrző esetén a kliensmód próbálkozás kimarad.
- Beállított hálózat esetén legfeljebb 12 másodpercig vár a csatlakozásra.
- Sikertelen csatlakozás vagy üres/helyőrző SSID esetén automatikusan saját hozzáférési pontot indít: `STC1000-LED-Mapper`, jelszó: `stc1000test`.
- Kliensmódban a kezelőfelület az otthoni router által kiosztott ESP32-C3 IP-címén érhető el; AP tartalék módban a cím `http://192.168.4.1`.
- A `/health` végpont jelzi, hogy STA vagy AP módban fut.
- A visszaállítás nem hozott vissza soros portot: nincs Serial/UART használat. A GPIO-kiosztás, 42 irányított pár, 1 ms / 10 ms impulzus, Hi-Z és STOP működés változatlan.

A firmware forrását frissítés után visszaolvastam; a STA, AP fallback, GPIO és soros-port-mentességi ellenőrzések megfeleltek. Arduino IDE fordítás és fizikai próba továbbra sincs igazolva.

## LED mapper – első fizikai azonosítások és hiányzó előlap-elemek (2026-12-02)

A felhasználó feltöltötte a mapper első mérési exportját a repó gyökerébe: `stc1000-led-map.csv`. A CSV a `5918652cb05c6cba3a4d70649cf57d716d8d7e03` commitban jelent meg.

- A CSV 42 tesztlépést tartalmaz; 20 lépésben van legalább egy kiválasztott elem.
- A jelenlegi illusztrációból azonosított címkék: `COOL`, `D1_a`–`D1_g`, `D1_dp`, `D2_a`, `D2_b`, `D2_d`, `D2_f`, `D2_g`, `D2_dp`, `D3_d`, `D3_e`, `D3_f`, `D3_dp`.
- A `D3_dp` több tesztlépésnél is szerepel; az eredeti lépésenkénti CSV-adatot változtatás nélkül kell megőrizni, amíg az ismétlődés oka nincs tisztázva.
- A felhasználó jelezte, hogy az előlap illusztrációja nem teljes: külön elemként kell felvenni a mínuszjelet, a Celsius-jelölés fokkarikáját és `C` betűjét, valamint a `C` előtti külön kis pontot; további, a fotón látható pontok/jelzők is hiányozhatnak.
- Következő módosítás: a mapper SVG-jének és a kattintható elemlistának bővítése úgy, hogy minden fizikai LED önálló `data-key` azonosítót kapjon. A meglévő mentések/exportok kompatibilitását meg kell őrizni; a CSV-ben már szereplő kulcsokat nem szabad átnevezni vagy elveszíteni.
- A kijelzőfotó nem volt elérhető a feldolgozható beszélgetési mellékletek között ebben a körben; a pontos geometriai elrendezéshez a fotót újra fel kell tölteni. Addig az SVG végleges átrajzolása nem történt meg.


## Fotó átadása chat-feltöltési korlát esetén (2026-12-02)

A felhasználó jelezte, hogy a chat ideiglenes feltöltési korlátja miatt a kijelzőfotót egyelőre nem tudja közvetlenül csatolni. Javasolt kerülőút: a fotó feltöltése a kohalmi666/teszt GitHub-repóba, lehetőleg eredeti felbontású PNG vagy JPG formátumban (például az images/ könyvtárba), majd a fájl útvonalának vagy commit linkjének elküldése. Alternatíva a bejelentkezés nélkül elérhető közvetlen kép-URL. PDF vagy base64 átalakítás nem szükséges. A kép megérkezéséig az előlap SVG-geometriáját nem szabad találgatás alapján véglegesíteni.


A felhasználó 2026-12-02-én a repó gyökerébe commitolta a kijelzőfotót: `20261202_073903.jpg` (GitHub blob: https://github.com/kohalmi666/teszt/blob/main/20261202_073903.jpg). A fájl létezését és letölthető base64 tartalmát a GitHub eszköz visszaigazolta, de a jelenlegi képfeldolgozó csatorna a nagy (kb. 2,3 MB-os) JPEG-et nem tudta képként megnyitni. Következő próbálkozás: kisebb, tömörített másolat feltöltése (JPEG, kb. 1200–1600 px hosszabbik oldal, 80–85% minőség), vagy PNG helyett JPG. Az eredeti fájlt meg kell őrizni.


## COOL LED ON/BLINK kontrollpárok – 2026-12-01/02

### Forrás és ágviszony

Az elemzés kizárólag a main ág állapotára és annak Git-előzményeire támaszkodik. Az elemzés induló main HEAD-je: 4f0ac694dbb90e8b9604d590e95cfd2b5e5a9247. A felhasználó által megadott a2e28c27fb3d6a687f4b2beaea4183ef046f38e1 (a2e28c2) commit a main történetének őse; a GitHub összehasonlítás szerint a jelenlegi main 52 commit-tal előrébb van, eltérés/visszafordulás nélkül. A benne szereplő két CSV-t ebből a main-történeti commitból olvastuk ki. Ezeket a fájlokat a későbbi main-commitok eltávolították a jelenlegi gyökérkönyvtárból.

Történeti fájlok:
- stc1000_capture (10).csv — blob SHA: 7b81e25f5afad1a568e1585e4cb44c9b732fa40c
- stc1000_capture (15).csv — blob SHA: 87397229c62c0fb351ccc20ee56f5357976c4166

A jelenlegi main-fában megmaradt összehasonlító pár:
- stc1000_capture_35_6.csv — blob SHA: 525d86fb5e5889f3669c9660d1e5ea978612af4b
- stc1000_capture_35_6_v2.csv — blob SHA: f06c8d9d7d2579330fcec14e025ec02665e8c1b4

### 35,4 °C-os pár – a2e28c2

A két CSV metaadata:
- mindkettő: kijelzett érték 35,4 °C; üzemmód COOL; HEAT_LED=OFF; SET_LED=OFF; kompresszor UNKNOWN; setpoint és környezeti hőmérséklet nincs megadva; megjegyzés üres; névleges mintaköz 25 µs; timestamp overflow 0;
- (10).csv: COOL_LED=ON, UTC 2026-12-01T20:24:39.957Z;
- (15).csv: COOL_LED=BLINK, UTC 2026-12-01T20:23:11.767Z.

A metaadatokban a COOL_LED mellett csak a felvételi időpont és a jitter-statisztikák változnak (min/max intervallum, tolerancián kívüli intervallumok száma). A metadata mezők a fájlokon belül minden adatsorban állandók.

| Mutató | COOL ON – (10) | COOL BLINK – (15) |
|---|---:|---:|
| Minták | 49 152 | 49 152 |
| Időtartam | 1 228 775 µs | 1 228 772 µs |
| Medián mintaköz | 25 µs | 25 µs |
| Mintaköz minimuma–maximuma | 17–32 µs | 12–37 µs |
| Mediánnal pontosan egyező intervallum | 44 684 / 49 151 | 47 043 / 49 151 |
| Mediántól több mint 5 µs eltérés | 30 | 33 |
| Becsült scan-periódus | 4 010,6 µs | 4 011,4 µs |
| Becsült scan-frekvencia | 249,339 Hz | 249,290 Hz |
| 80 rekeszes móduszstabilitás | 89,90% | 88,09% |
| Egyedi 7 bites maszkok száma | 28 | 28 |

Csatorna-kitöltés (%):

| Csatorna | COOL ON | COOL BLINK |
|---|---:|---:|
| CH1 | 15,7898 | 15,7979 |
| CH2 | 21,0286 | 19,3420 |
| CH3 | 13,9872 | 14,0218 |
| CH4 | 20,2433 | 20,2555 |
| CH5 | 0,0000 | 0,0000 |
| CH6 | 24,4344 | 22,7519 |
| CH7 | 8,6385 | 8,6202 |

### 0x22 jelölt impulzusai

A stc1000_status_led_decoder.py jelenlegi main-verziójával egyező szabályt alkalmaztuk: az egymás melletti pontos 0x22 minták egy impulzusnak számítanak; legalább négy esemény kell; a hosszú szünet küszöbe max(40 ms, medián eseményköz × 10).

- COOL ON: 307 esemény, medián impulzusszélesség 100 µs, medián kezdőpont-köz 4 000 µs, 3 996–4 050 µs tartomány; hosszú szünet nincs.
- COOL BLINK: 133 esemény, medián impulzusszélesség 100 µs; a normál kezdőpont-közök 3 999–4 026 µs, emellett két hosszú szünet: 252 750 és 252 700 µs. A rögzítésben három impulzuscsoport látszik: 62, 63 és 8 esemény.

A teljes felvételben a pontos 0x22 maszk 1 446 mintában (ON, 2,942%) és 627 mintában (BLINK, 1,276%) szerepel. Ez a maszk CH1 bit0-sorrend mellett CH2+CH6 magas állapotát jelenti; nem bizonyítja, hogy ezek közvetlenül a fizikai COOL LED lábai.

### Fázisprofil- és teljes eloszlás-összehasonlítás

A legjobb 80 rekeszes körkörös móduszprofil-illesztés:
- bitmintázat-hasonlóság: 97,272%;
- pontos dominánsállapot-egyezés: 90,483%;
- eltolás: 53/80 rekesz;
- eltérő domináns rekesz: 10/80.

Az eltérő móduszok (ON → BLINK, az illesztés után):
- 2: 0x00 → 0x08
- 7: 0x08 → 0x00
- 13 és 14: 0x22 → 0x00
- 27: 0x02 → 0x00
- 47: 0x40 → 0x2F
- 52: 0x08 → 0x00
- 57: 0x20 → 0x03
- 62: 0x00 → 0x20
- 67: 0x20 → 0x04

A teljes, fázisonkénti 128 állapotú eloszlás legjobb hasonlósága 83,971% (súlyozott TVD=0,160287; eltolás 52/80). Ez külön mutató a domináns állapotok hasonlóságától.

| Rekesz | Módusz bit-hasonlóság | Pontos móduszegyezés | Teljes 128 állapotú eloszlás |
|---:|---:|---:|---:|
| 40 | 98,168% | 90,888% | 86,611% |
| 80 | 97,272% | 90,483% | 83,971% |
| 160 | 99,477% | 98,170% | 92,923% |
| 320 | 99,421% | 97,973% | 92,101% |

A 160/320 rekeszes eredmény jobb, de az eltolás arányosan kb. fél ciklusrekesznyi marad (105/160, illetve 210/320). A felbontásfüggés miatt a 80 rekeszes eltérő móduszokat nem szabad önmagukban külön fizikai LED-eknek tekinteni.

### 35,6 °C-os kontrollpár – jelenlegi main

A jelenlegi main-fában lévő pár metaadata szerint mindkét felvétel 35,6 °C, COOL mód, HEAT/SET OFF; a COOL_LED ON, illetve BLINK. Mindkét fájl 49 152 mintás, 1 228 775 µs hosszú, 25 µs medián mintaközű.

| Mutató | COOL ON | COOL BLINK |
|---|---:|---:|
| Mintaköz minimuma–maximuma | 13–39 µs | 13–37 µs |
| Mediántól több mint 5 µs eltérés | 45 | 25 |
| Becsült scan-periódus | 4 014,6 µs | 4 013,5 µs |
| Becsült scan-frekvencia | 249,091 Hz | 249,159 Hz |
| 80 rekeszes móduszstabilitás | 89,48% | 88,67% |
| Egyedi maszkok száma | 30 | 31 |
| Pontos 0x22 impulzusesemény | 306 | 172 |
| Medián impulzusszélesség | 100 µs | 100 µs |
| Hosszú 0x22 szünet | nincs | 256 875 és 252 850 µs |

A 80 rekeszes profil itt 99,728% bit-hasonlóságot és 99,049% pontos móduszegyezést ad, 0 eltolással. Egyetlen domináns móduszrekesz tér el: a 48. rekeszben 0x22 → 0x00. A teljes 128 állapotú eloszlás hasonlósága 88,950% (TVD=0,110497).

| Rekesz | Módusz bit-hasonlóság | Pontos móduszegyezés | Teljes 128 állapotú eloszlás |
|---:|---:|---:|---:|
| 40 | 100,000% | 100,000% | 90,433% |
| 80 | 99,728% | 99,049% | 88,950% |
| 160 | 99,902% | 99,656% | 91,242% |
| 320 | 99,736% | 99,159% | 95,018% |

A 35,6-os pár tisztább kontroll: a domináns móduszprofil egyetlen fázisrekeszben változik, és ott pontosan a 0x22 jelölt tűnik el BLINK állapotban. A teljes eloszlás különbsége itt is nagyobb, mert a villogási szünetek alatt a korábban ismétlődő impulzusok hiányoznak.

### Fotók párosítása és következtetés

A a2e28c2 commitban található 20261201_142130.jpg és 20261201_144612.jpg képek kijelzett értéke a fotón 21,1, illetve 21,4; nem egyeznek a két CSV 35,4 °C metaadatával. A képfájl-nevek 14:21 és 14:46 időpontot jeleznek, míg a CSV-k UTC-idői 20:23Z és 20:24Z (magyar téli idő szerint 21:23 és 21:24). Ezeket ezért nem tekintjük a két CSV szinkron fotóinak.

A jelenlegi main 20261202_073903.jpg képe a 35,6-os CSV-k 06:19–06:20 magyar helyi idejéhez képest későbbi (07:39), és a képen egy számjegyszegmens látszik világítani, nem egyértelmű COOL állapotjelző. Ez sem szinkron bizonyíték.

**Következtetés:** mindkét mérési párban a 0x22 rövid impulzussorozat szorosan együtt jár a COOL_LED ON/BLINK metaadattal: ON alatt kb. 4 ms-onként folyamatosan ismétlődik, BLINK alatt kb. 253–257 ms-os szünetek szakítják meg. A 35,6-os pár ezt a kapcsolatot különösen tisztán mutatja. Ez erős jelölt a COOL állapotjelzés meghajtási mintájára, de a fizikai LED-hozzárendelés nem bizonyított, mert a rögzítő csak logikai szinteket tárol, GPIO-irányt és Hi-Z állapotot nem. A 35,4-es pár 10 eltérő móduszrekesze miatt nem állítható, hogy annak teljes hullámforma-különbsége kizárólag a Cool LED villogásából ered.

A hullámforma-hasonlóság nem hőmérséklet-dekódolás. A CH2/CH6 maszkot nem szabad fizikai LED-ként vagy konkrét szegmensként megnevezni addig, amíg külön elektromos/optikai azonosítás nem történik.


## Main ág audit – 2026-12-03

A friss main HEAD az audit kezdetén `d7cc5e6713b044fc255c5e7a05294e0b318be72e` volt. Az előző ellenőrzési pont (`cc60f41535520d650761594090aafd0c5a5cd0cf`) óta új mapper-annotációk kerültek be, de új nyers recorder-capture nem. A jelenlegi main gyökérben lévő két teljes waveform továbbra is a 35,6-os ON/BLINK pár; a korábbi `a2e28c2` 35,4-es fájljai csak main-történeti commitból olvashatók.

### Új annotációs adatok (nem waveform-capture)

- `docs/measurements/2026-12-02_pair_scan_30.csv` és `pair_scan_42.csv`: a 42-es fájl 42 irányított párhoz 32 címkézett és 10 explicit `none` sort rögzít. A 30-as páros scan külön annotáció, nem új független waveform.
- `docs/measurements/2026-12-02_triple_scan_60.csv`: 60 sor, 54 pozitív címke, 6 explicit `none`.
- `docs/measurements/2026-12-02_four_gpio_210.csv`: 210 sor, 204 nem üres és 6 üres rekord.
- `docs/measurements/2026-12-02_five_gpio_180.csv`: 180 sor, 178 nem üres és 2 üres rekord.
- `measurements/2026-12-02_targeted_pair_isolation_30.csv`: 30 lépéses célzott annotáció.

A 4/5 GPIO scan CSV-k üres mezői nem explicit negatív megfigyelések. Az annotációk nem tartalmaznak a recorder CSV-hez hasonló Sample/Time_us/CH1–CH7 idősorokat, így rájuk nem alkalmazható a 25 µs-os mintaköz-, jitter-, scan-periódus-, 128 állapotú eloszlás- vagy 40/80/160/320 fázisrekeszes waveform-összehasonlítás. Ezekre csak az annotációs teljesség és a címkék következetessége vizsgálható.

A main-en tárolt részletes jelentés a 42-pár és a célzott CH3/CH4/CH5 megfigyelések között érdemi ellentmondásokat jelez. A korábbi 42-pár címkéket történeti annotációként kell megőrizni; az új optikai címkéket sem szabad automatikusan egy-egy GPIO-párhoz tartozó végleges LED-kapcsolatként elfogadni. A `KNOWN_PAIRS` változatlan marad.

### D3 részleges fázisdekódolás – forráskorlát

A main-en hozzáadott `docs/STC1000_LED_REVERSE_ENGINEERING_2026-12-02.md` kb. 4,011–4,015 ms-os ciklust és D3 e/f/g fázisablakokra vonatkozó, 12 felvételes egyezést dokumentál. A dokumentum a 12 felvétel közül 11-et az `analysis/phase-diff-diagnostics` ágról nevez meg; ezek a nyers fájlok nincsenek a jelenlegi main tree-ben. A mostani ellenőrzés kizárólag main forrásfájlokat használt, ezért az említett 11 bemeneten a számításokat nem futtattam újra. A D3 részdekódolás a main dokumentációban rögzített eredmény, de a teljes adatállomány main-ból történő reprodukálhatósága jelenleg hiányzik. A 35,6-os main-pár önmagában nem elegendő a D3 szegmensfázisok teljes bizonyításához.

### Cool LED kontroll

Nem került be új, az ON/BLINK állapothoz párosított waveform vagy szinkron előlapfotó. A 35,6-os main-pár korábban dokumentált 0x22 jelölte és a 35,4-es történeti pár továbbra is csak korrelációs bizonyíték. Fizikai LED-hozzárendelés, illetve kizárólag Cool LED-re visszavezethető teljes eltérés továbbra sem állítható.
