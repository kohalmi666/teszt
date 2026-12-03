# STC1000 kijelzo – visszafejtesi jegyzetek

## Jelenlegi allapot

A repoban levo 11 CSV-felvetel sikeresen beolvashato. A `stc1000_decoder.py` fazisalapu jelanalizalo es referencia-illeszto prototipus.

Fontos: ez meg nem teljes szamjegdekoder. A legkozelebbi ismert hullamformat keresi meg; a hasonlosagi szazalekbol onmagaban nem szabad uj homerseklet-erteket allitani.

## A dumpok formatuma

- Mindegyik vizsgalt fajl 24 576 meresi sort tartalmaz.
- A median mintakoz 50 us, a felvetel hossza kb. 1 228 750 us.
- Az oszlopok: Sample, Time_us, CH1 ... CH7.
- A CH1 a 7 bites allapotmaszk 0. bitje.
- A CH5 mind a 11 felvetelben vegig 0; ebbol nem kovetkezik, hogy a fizikai vezetek nincs bekotve.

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

A `stc1000_pairwise.py` most mar reproducibilisen kiszamolja a tizedesjegy szabvanyos 7-szegmenses Hamming-tavolsagat es a fazisra illesztett, konfidenciasulyozott vezetek-Hamming-tavolsagot minden azonos egesz homersekletu parra. A 12 jelenlegi parra a ket mennyiseg kozotti Pearson-korrelacio **r = 0,614**. Ez mersekelt pozitiv kapcsolat: osszhangban van azzal, hogy a kijelzett szamjegy szegmensmintazata megjelenik az IO-jelekben, de a kis mintaszam es a fazisprofilok valtozasa miatt ez meg nem dekoderbizonyitek. A program a reszletes tavolsagokat a CSV `seven_segment_hamming` es `weighted_wire_hamming` oszlopaiban adja meg; a Pearson-osszefoglalot a standard error streamre irja, hogy a CSV tiszta maradjon.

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


## Csatornaszintu differenciaelemzes es regresszios tesztek

A fázisprofil-összehasonlító mostantól a teljes 7 bites hasonlóság mellett csatornánként is jelzi, melyik CH-vonal tér el. Az eltérések összesítése a két fázisrekesz konfidenciájának minimumával súlyozott; ez segít elkülöníteni a stabil, ismétlődő eltérést a bizonytalan rekeszek zajától. A szomszédos eltéréseket körkörösen csoportosítja, ezért a ciklus 79->0 határán átnyúló impulzus is egyetlen csoportként jelenik meg.

A jelenlegi felvételek ismételt, automatikus periódusbecslésével:

| Pár | Bitmintázat-hasonlóság | Pontos állapot-egyezés | Stabilan eltérő vonal |
|---|---:|---:|---|
| 21.8 / 21.9 | 99,6% | 97,2% | CH4, 2 fázisrekesz |
| 22.1 / 22.4 | 99,1% | 93,4% | CH4, 5 fázisrekesz |

A két párban a stabilan változó maszk a `0x08`, vagyis a CH4 bit. Ez erősíti azt a hipotézist, hogy a CH4 részt vesz a tizedesjegy megjelenítésében. **A fizikai LED-szegmens továbbra sem azonosítható bizonyítottan**: a felvételek nem tartalmazzák a GPIO-kimeneti irányt és a Hi-Z állapotot, ezért a CH4 és a konkrét szegmens közötti kapcsolatot még külön méréssel kell igazolni.

A tesztek futtatása:

```bash
python -m unittest discover -s tests -v
```

A tesztek ellenőrzik a körbeforduló fáziscsoportokat, a fáziseltolás-invariáns összehasonlítást, a CSV bit-sorrendjét és a hibás bemenetek kezelését.


## A címkézett felvételek teljes páronkénti összehasonlítása

A `stc1000_pairwise.py` minden kalibrációs profilt egyszer számol ki, majd alapértelmezésben minden olyan párt összevet, amelynek a fájlnév szerinti egész Celsius-értéke azonos. Ez csökkenti a kiválasztott összehasonlításoktól való függést. A `--all` kapcsoló az eltérő egész hőmérsékletű párokat is bekapcsolja. A program CSV-t ír ki, benne a hullámforma-hasonlósággal, pontos állapategyezéssel, eltérő fázisrekeszek számával és a konfidenciasúlyozott csatornakülönbségekkel.

A jelenlegi 21.x és 22.x felvételek automatikusan számolt, azonos egész hőmérsékletű összehasonlításai:

| Pár | Hasonlóság | Pontos egyezés | Eltérő rekeszek | Eltérő csatornák |
|---|---:|---:|---:|---|
| 21.3 / 21.4 | 95,27% | 85,51% | 14 | CH1, CH2, CH3, CH4, CH6, CH7 |
| 21.3 / 21.8 | 95,85% | 82,29% | 16 | CH1, CH2, CH3, CH4, CH6, CH7 |
| 21.3 / 21.9 | 96,22% | 84,92% | 14 | CH1, CH2, CH3, CH4, CH6, CH7 |
| 21.4 / 21.8 | 98,28% | 91,20% | 7 | CH3, CH4, CH6, CH7 |
| 21.4 / 21.9 | 98,68% | 94,05% | 5 | CH3, CH6, CH7 |
| 21.8 / 21.9 | 99,61% | 97,24% | 2 | CH4 |
| 22.0 / 22.1 | 95,35% | 80,78% | 18 | CH1, CH2, CH3, CH4, CH6, CH7 |
| 22.0 / 22.2 | 98,74% | 93,25% | 6 | CH1, CH2, CH3, CH4, CH6 |
| 22.0 / 22.4 | 94,58% | 79,27% | 20 | CH1, CH2, CH3, CH4, CH6, CH7 |
| 22.1 / 22.2 | 95,17% | 80,52% | 19 | CH1, CH2, CH3, CH4, CH6, CH7 |
| 22.1 / 22.4 | 99,06% | 93,41% | 5 | CH4 |
| 22.2 / 22.4 | 95,45% | 81,90% | 18 | CH1, CH2, CH3, CH4, CH6, CH7 |

A vizsgált 12 párból **két párban kizárólag a CH4 tér el**: 21.8/21.9 és 22.1/22.4. Ez érdekes, ismétlődő jel, de önmagában még nem bizonyítja, hogy a CH4 egy meghatározott szegmenst vezérel. A 22.0/22.2 párban is a CH4 a domináns eltérés, de ott több másik csatornán is kis súlyú eltérés mérhető. A 21.4/21.9 párban a CH4 nem változik; ott a CH3, CH6 és CH7 hordozza a mért különbséget. Ezért a korábbi CH4-hipotézist csak a fenti két párra szabad szűkíteni, nem általánosítani minden tizedesjegy-változásra.

A csatornaarány a két fázisrekesz-konfidencia minimumával súlyozott: azt mutatja, hogy az összehasonlítás teljes súlyozott fázisán belül az adott csatorna milyen arányban tér el. Ez nem LED-aktivitási idő vagy kitöltési tényező.


## A tizedesjegy 7-szegmenses távolságának automatikus riportja

A páronkénti riport a fájlnév tizedesjegyét egy szabványos 7-szegmenses mintatábla szerint hasonlítja össze. Csak azonos egész Celsius-értékű párok kapnak ilyen szegmenstávolságot; az eltérő egész értékű pároknál ezek a CSV-mezők üresek. A `weighted_wire_hamming` az egyes CH-vonalak konfidenciasúlyozott különbségarányainak összege, vagyis egy fázisrekeszben megváltozott vezetékbitek súlyozott átlagos száma.

A 12 elérhető 21.x/22.x párból számolt Pearson-érték r=0,614. A minta kicsi, a párok egymástól nem függetlenek, és a standard 7-szegmenses minta csak összehasonlító hipotézis: a tényleges kijelzőpanel és a vezetékek fizikai bekötése még nincs igazolva. Az eredmény ezért kutatási irányt ad, nem hőmérséklet-dekóder validációt.


## Leave-one-out validáció: a legközelebbi referencia nem dekóder

A `stc1000_validate.py` minden címkézett felvételt egyenként kivesz a referenciakészletből, majd megkeresi a hozzá legjobban hasonlító, másik felvételt. A program CSV-riportot és összefoglalót készít:

```bash
python stc1000_validate.py --calibration-dir .
```

A jelenlegi 11 címkézett fájlra kapott eredmények:

| Kihagyott mérés | Legközelebbi referencia | Hasonlóság | Referenciacímke távolsága |
|---|---|---:|---:|
| 10.0 | 20.9 | 92,85% | 10,9 °C |
| 20.9 | 21.3 | 97,96% | 0,4 °C |
| 21.3 | 20.9 | 97,96% | 0,4 °C |
| 21.4 | 21.9 | 98,68% | 0,5 °C |
| 21.8 | 21.9 | 99,61% | 0,1 °C |
| 21.9 | 21.8 | 99,61% | 0,1 °C |
| 22.0 | 22.2 | 98,74% | 0,2 °C |
| 22.1 | 22.4 | 99,06% | 0,3 °C |
| 22.2 | 22.0 | 98,74% | 0,2 °C |
| 22.4 | 22.1 | 99,06% | 0,3 °C |
| 35.4 | 22.4 | 96,29% | 13,0 °C |

Az azonos egész Celsius-értékű legközelebbi referencia 7/11 esetben egyezik. A fájlnév szerinti pontos tizedesérték egyik esetben sem egyezik, mert minden hőmérséklethez csak egyetlen referenciafelvétel áll rendelkezésre; a kihagyott címke így nem szerepelhet a megmaradó referenciák között. A legközelebbi referenciacímke távolságának mediánja 0,3 °C, átlaga 2,4 °C; ez **nem becsült hőmérsékleti hiba**, csak a legközelebbi rendelkezésre álló referencia címkéjétől való távolság.

A legfontosabb tanulság: a magas hullámforma-hasonlóság önmagában nem jelent megbízható hőmérséklet-felismerést. A 10,0 °C-os felvétel 92,85%-ban hasonlít a 20,9 °C-os referenciára, a 35,4 °C-os pedig 96,29%-ban a 22,4 °C-osra. Ezért a jelenlegi algoritmusnak nem szabad a legközelebbi referencia hőmérsékletét dekódolt értékként kiadnia.

A továbblépéshez legalább több, külön felvétel kell ugyanarról a hőmérsékletről (ismételhetőség és zajbecslés), a jelenlegi tartomány hiányzó tizedeseihez új címkézett minták, továbbá GPIO-irány/Hi-Z mérés. Ezek nélkül a folyamatos hőmérséklet-dekóder nem validálható.


## Teljes homerseklet-tartomany kereszt-osszehasonlitasa (11 felvetel, 55 par)

A 11 CSV mindegyiket ujra beolvastam, es mind az 55 parra elvegeztem a 80 fazisrekeszes, faziseltolast megengedo osszehasonlitast. A profiloknal a dokumentalt, felvetelenkent becsult periodusokat hasznaltam. A csatornakulonbseg a fazisrekesz-konfidenciak minimumaval sulyozott; a CH-szazalek nem LED-kitoltési tenyezo.

**Fo megfigyelesek:**

- A CH5 mind a 11 felvetelben vegig LOW, tehat a jelenlegi digitalis mintakban nem hordoz valtozo informaciot. Ez tovabbra sem bizonyitja, hogy a fizikai CH5 vezetek nincs bekotve vagy soha nem lehet aktiv.
- A CH1, CH2, CH3, CH4, CH6 es CH7 mindegyike hordoz fazisprofil-kulonbseget a homerseklet-cimkek kozotti osszehasonlitasokban. A CH5 kivetelen kivul tehat nem egyetlen vezetek valtozik a homerseklettel.
- A 10.0 C-os felvetel es a 20.9-22.4 C kozotti felvetelek kozott a hasonlosag meg mindig kb. 89.4-92.9%. A 35.4 C-os felvetel a 22.4 C-oshoz 96.29%-ban, a 22.1 C-oshoz 95.34%-ban hasonlit. Ez azt mutatja, hogy a kozos, kb. 4.011 ms-os kijelzociklus dominans, es a teljes hullamforma-hasonlosag nem egyedi homerseklet-azonosito.
- A tavoli homersekletek kozotti elteresek tobb csatornan es sok fazisrekeszben oszlanak el. Peldaul 10.0/21.4 esetben mind a hat nem-CH5 csatorna elter; 35.4/22.4 esetben szinten mind a hat csatorna merhetoen elter.
- Az azonos egesz homersekletu, tizedesjegyben kulonbozo paroknal ket nagyon tiszta eset van: 21.8/21.9 es 22.1/22.4. Ezeknel a CH4 az egyetlen szignifikansan valtozo csatorna a fazisillesztes utan (a korabbi, pontos automatikus riport rendre 2 es 5 fazisrekeszt talalt). Ez eros jel arra, hogy a CH4 valamilyen, a tizedesjeggyel osszefuggo kijelzesi elemhez kapcsolodik, de nem bizonyitja, hogy onmagaban a CH4 egy fizikai szegmenst jelent.

Nehany kereszt-homersekleti eredmeny:

| Par | Fazisra illesztett hasonlosag | Pontos allapot-egyezes | Eltero fazisrekeszek |
|---|---:|---:|---:|
| 10.0 / 20.9 | 92.85% | 76.8% | 20 |
| 10.0 / 21.4 | 89.44% | 61.5% | 32 |
| 10.0 / 22.4 | 89.56% | 60.6% | 33 |
| 35.4 / 21.4 | 94.99% | 79.1% | 17 |
| 35.4 / 22.1 | 95.34% | 78.5% | 17 |
| 35.4 / 22.4 | 96.29% | 85.2% | 12 |

**Kovetkeztetes:** a meresek egy kozos, periodikus meghajtasi mintat mutatnak, amelyre a kijelzett ertekek kisebb-nagyobb fazis- es csatornamodositasokat raknak. A teljes bitmaszkot egyben kell ertelmezni; az egyedi CH-vezetekekhez rendelt szegmensmodell jelenleg tul korai. A CH4-es lokalis kulonbsegek ertekes nyomok, de a tobbi homerseklet-par azt mutatja, hogy a kijelzes valtozasai altalaban tobb csatornat erintenek.

**A kovetkezo meres javasolt sorrendje:**

1. Ugyanazon homersekletrol (peldaul 22.2 C) legalabb harom kulon felvetel, hogy a zajt es a meresi szorasokat el tudjuk valasztani a valodi kijelzesi valtozastol.
2. Ha a firmware vagy a logikai analizator lehetove teszi, a het vonalhoz a GPIO-iranyt is rogziteni kell: OUTPUT-HIGH, OUTPUT-LOW vagy INPUT/Hi-Z. Enelkul a logikai LOW nem kulonbozteti meg az aktiv nyelest a nagyimpedancias allapottol.
3. Ezutan erdemes a 21.8/21.9 par fazisablakaiban a CH4-hez tartozo fizikai LED-et celzottan megfigyelni, de csak a teljes harom karakteres kijelzokep figyelembevetelevel.
4. A CH5-ot ne zarjuk ki veglegesen a meghajtasbol: jelenleg csak azt tudjuk, hogy a 11 felvetelben a mintavett logikai szintje vegig 0.

A fenti 55 paros ujraszamolas diagnosztikai ellenorzes; a meglevo dekoder kodjat nem valtoztatja meg, es nem tekintheto uj, validalt homerseklet-dekodernek.


## Megjegyzes a GPIO-irany/Hi-Z merhetosegerol

A GPIO-iranyregiszterek es a Hi-Z allapotok az eredeti kontrollerbol kozvetlenul nem erhetoek el a jelenlegi meresi elrendezessel. A logikai analizator CH1-CH7 felveteleibol a LOW szint nem kulonbozteti meg az aktiv OUTPUT-LOW meghajtast a nagyimpedancias INPUT/Hi-Z allapottol. Ezert a GPIO-irany rögziteset nem tekintjuk a felhasznalotol elvarhato kovetkezo meresnek, es nem epitjuk ra a tovabbi elemzest.

A tovabblepes a rendelkezesre allo, kizárólag logikai szintu adatokkal tortenik:
1. Azonos kijelzett ertekrol tobb ismetelt felvetel keszitese a meresi zaj es az idozitesi szoras becslesere.
2. A teljes CH1-CH7 allapotvektorok idorendi/fazis szerinti elemzese, nem izolalt bitek szegmenshez rendelesekent.
3. A vezetekparok es a kijelzokep korrelaciojanak tesztelese a mar meglevo paros LED-meresekkel.
4. A CH5 vegig LOW eredmenyet csak megfigyeleskent kezeljuk; ebbol nem kovetkeztetunk a fizikai bekotes hianyara vagy a Hi-Z allapotara.

A Hi-Z/OUTPUT-LOW megkulonboztetesehez kulon elektromos meresi modszer vagy az eredeti MCU belso allapotahoz valo hozzaferes kellene; ilyen hozzaferest a jelenlegi projekt nem feltetelez.


## A 20 ismert iranyitott LED-par es a 11 eredeti hullamforma osszekapcsolasa (2026-12-02)

A repozitorium `main` agan megtalalhato a korabbi 30 lepeses parscan, a 20 parbol osszeallitott `KNOWN_PAIRS` modell (`stc1000_phase_pair_model.py`) es a reszletes meresi jegyzet. Ezeket osszevetettem az `analysis/phase-diff-diagnostics` agon levo mind a 11 eredeti hullamforma-CSV-vel. A parmodell a kovetkezo GPIO-sorrendet hasznalja: CH1..CH7 = GPIO {6, 7, 0, 1, 10, 20, 21}; a 20 ismert par a CH5/GPIO10 nelkuli hat vezetek kozotti iranyitott HIGH->LOW parokat tartalmazza.

### A 20 par alapjan az eredeti hullamformakban visszatero maszkok

A 11 CSV mindegyike 24 576 mintas. A korabban becsult, fajlonkenti kb. 4,011 ms-os periodussal 80 fazisrekeszre hajtottam oket. Minden rekeszben a leggyakoribb teljes 7 bites maszkot vettem, majd a 20 parmodellbol kiszamoltam az adott maszkhoz tartozo felteteles LED-jelolt halmazt.

A hullamformakban visszatero, jol felismerheto maszkcsaladok es a 20 parmodell szerinti jeloltjeik:

| Maszk | HIGH vonalak | A 20 parmodell altal jelolt elemek |
|---|---|---|
| 0x02 | CH2 | AUX1, D1_dp, D2_d, unit_degree |
| 0x03 | CH1, CH2 | D1_dp, D2_d, unit_degree |
| 0x04 | CH3 | AUX3, D1_e, D2_b, D2_dp |
| 0x08 | CH4 | D1_b, D2_a, D3_e, D3_f |
| 0x20 | CH6 | D1_a, D2_f, D2_g |
| 0x22 | CH2, CH6 | AUX1, D1_a, D1_dp, D2_f, D2_g, unit_degree |
| 0x2F | CH1, CH2, CH3, CH4, CH6 | D1_a, D1_b, D1_e |
| 0x40 | CH7 | D1_c, D1_f, D1_g, D3_d |
| 0x60 | CH6, CH7 | D1_c, D1_g, D2_f, D2_g, D3_d |

A 0x00 maszkhoz a 20 ismert par egyike sem ad jeloltet. Ez nem bizonyitja, hogy ilyenkor fizikailag minden LED sotet: a modell csak a jelenleg ismert 20 parra korlatozodik.

### Mit mutat ez a 11 felvetelrol?

- Mind a 11 felvetelben visszaternek ugyanazok a fo maszkcsaladok, es a hozzajuk tartozo parmodell-jelolt halmazok szerkezete azonos. A kulonbseg elsosorban az, hogy a ciklus mely fazisrekeszeiben, milyen sorrendben es mennyi ideig jelennek meg.
- A 0x2F maszk tobb felvetelben is visszater, es a modell szerint egyszerre D1_a, D1_b es D1_e jelolt. Ez jo pelda arra, hogy egy eredeti kontroller-maszk egyszerre tobb iranyitott LED-utat is engedelyezhet; nem egyetlen LED-nek felel meg.
- A 0x40, 0x08, 0x04 es 0x20 maszkok szinten tobb felvetelben megjelennek. A parmodell ezekhez rendre mas-mas, tobb elembol allo jelolthalmazt rendel.
- A 0x02 es 0x22 maszkok a kettes GPIO7-hez kotott AUX1/unit_degree/D1_dp/D2_d elemeket, illetve a GPIO20-hoz tartozo D1_a/D2_f/D2_g elemeket kombinaciojukban jelolik. Ez megmutatja, hogy a teljes kijelzokepet fazisonkent, a teljes maszk alapjan kell ertelmezni.

### Fontos korrekcio a CH4-es tizedesjegy-hipotezishez

A korabbi fazisprofil-osszehasonlitasban a 21.8/21.9 es a 22.1/22.4 paroknal a CH4 volt az egyetlen stabilan eltero bit; a kulonbseg a 0x08 es 0x00 allapot kozotti atmenetkent jelent meg. A 20 parmodell szerint a 0x08 maszkhoz **D1_b, D2_a, D3_e es D3_f** tartozik felteteles jeloltkent, nem egyetlen tizedespont. Ezert a CH4-et nem szabad onmagaban a tizedespont fizikai meghajtojanak nevezni. A CH4-es elteres egy vagy tobb, a fenti negy jelolt kozul valo elem valtozasaval lehet osszhangban, de a jelenlegi logikai CSV nem mondja meg, hogy ezek kozul melyik vilagitott tenylegesen.

Ez a korrekcio lenyeges: a korabbi „CH4 valoszinuleg a tizedesjegy” kovetkeztetes tul eros volt. A helyes allitas az, hogy a CH4 bit valtozasa ket, tizedesjegyben eltero felvetelparban reprodukalhatoan megjelenik; a 20 par alapjan ennek tobb fizikai LED-jeloltje is van.

### Ertelmezesi korlat

A parmodell a logikai HIGH biteket forrasnak, a LOW biteket nyelonek tekinti. A CSV azonban nem tartalmazza a GPIO-iranyt, ezert egy LOW vonal lehet aktiv OUTPUT-LOW vagy Hi-Z is. A modell kimenete igy felteteles LED-jeloltlista, nem optikai meres es nem bizonyitott egyideju fenylista. A parmodell 20 ismert kapcsolata sem teljes: a hat scan-vonal 30 lehetseges iranyitott parjabol 10 meg nincs felterkepezve.

### Reprodukálhato forrasok a repoban

- A 20 par modellje: `main:stc1000_phase_pair_model.py`.
- A 30 lepeses parscan nyers eredmenye: `main:docs/measurements/2026-12-02_pair_scan_30.csv`.
- A 42 lepeses parscan: `main:docs/measurements/2026-12-02_pair_scan_42.csv`.
- A teljesebb LED-visszafejtesi jegyzet: `main:docs/STC1000_LED_REVERSE_ENGINEERING_2026-12-02.md`.
- Az osszevetett 11 hullamforma: az aktualis `analysis/phase-diff-diagnostics` agon levo `stc1000_capture_*.csv` fajlok.

A kovetkezo elemzesi lepes nem ujabb GPIO-elmelet vagy hardveres meres: a fazisprofilok kozotti konkret elteresekhez kell hozzarendelni a 20 parmodell jeloltjeit, es ellenorizni, hogy a teljes harom karakteres kijelzokepre vonatkozo valtozasok konzisztensek-e. A modell jeloltjeit nem szabad valos LED-allapotkent kezelni, amig nincs optikai/fizikai megerosites.


## A 21.8/21.9 es 22.1/22.4 faziskulonbsegek LED-par jeloltjeinek konkret vizsgalata (2026-12-02)

A ket azonos egesz homersekletu felvetelpar mind a negy CSV-jet ujra feldolgoztam. A fajlonkenti korabban becsult periodusokkal (21.8: 4011.4 us; 21.9: 4011.0 us; 22.1: 4011.8 us; 22.4: 4010.9 us) 80 fazisrekeszre hajtottam a mintakat. A ket profil kozotti legjobb korbeforgatott illesztest a teljes 7 bites maszk konfidenciasulyozott Hamming-tavolsaga alapjan valasztottam ki. Ezutan minden eltero fazisrekesz teljes maszkjat visszaforditottam a 20 ismert iranyitott LED-par modelljere.

### Eredmeny

| Felvetelpar | Legjobb faziseltolas | Elteto rekeszek | Elteto bit | Fazisprofil-hasonlosag |
|---|---:|---:|---|---:|
| 21.8 / 21.9 | 52 / 80 rekesz | 2 | csak CH4 | 99,61% |
| 22.1 / 22.4 | 48 / 80 rekesz | 5 | csak CH4 | 99,06% |

A 21.8/21.9 parban a 21.8-as profil 68-69. fazisrekeszeben stabilan `0x08` szerepel (konfidencia 0,99 es 0,98), mig az illesztett 21.9-es rekeszekben `0x00` (0,97 es 0,94). A 22.1/22.4 parban a 66-70. fazisrekeszben a 22.1-es oldalon `0x00`, a 22.4-es oldalon `0x08` szerepel. Az 5 eltero rekesz konfidenciaja a 22.4-es oldalon 0,73; 0,99; 0,79; 0,99; 0,96.

### A fizikai LED-par modell mit mond a CH4-rol?

A `0x08` teljes vezetekmaszkban csak CH4 HIGH, a tobbi csatorna LOW. A 20 ismert iranyitott par ezt a maszkot az alabbi negy fizikai LED-nevvel hozza kapcsolatba:

- `D1_b` – elso karakter b szegmense;
- `D2_a` – masodik karakter a szegmense;
- `D3_e` es `D3_f` – harmadik karakter e es f szegmense.

Ez a negy elem a korabbi fizikai parscanbol szarmazo modell szerinti jelolthalmaz, nem bizonyitott egyideju fenylista. A ket felvetelparban a teljes 7 bites allapotvektor egyetlen bitje, a CH4 valtozik, ezert a jelenlegi adatok **nem valasztjak szet ezt a negy jeloltet**. A CH4-es elteres tehat nem nevezheto egyszeruen egyetlen tizedespontnak vagy egyetlen karakter szegmensenek.

A `0x00` maszkhoz nincs ismert par-jelolt, de ezt nem szabad ugy ertelmezni, hogy a kijelzo biztosan sotet: a logikai LOW nem mondja meg, hogy az adott MCU-lab aktiv LOW kimenet vagy Hi-Z, es a 20 paros tabla sem teljes.

### A teljes kijelzokep szempontjabol

A fazisprofilokban az eltero ket, illetve ot rekeszen kivul a teljes 7 bites maszkok egyeznek az illesztes utan. A szomszedos rekeszekben ugyanazok a maszkcsaladok jelennek meg mindket felvetelben, peldaul `0x60` (D1_c/D1_g/D2_f/D2_g/D3_d jeloltek), majd a CH4-es `0x08` szakasz, illetve mas fazisokban `0x2F` (D1_a/D1_b/D1_e jeloltek), `0x40` (D1_c/D1_f/D1_g/D3_d jeloltek), `0x04` (AUX3/D1_e/D2_b/D2_dp jeloltek) es `0x20` (D1_a/D2_f/D2_g jeloltek). Vagyis nem egy-egy karakter izolalt bitjet vizsgaltam: minden fazisban a teljes CH1..CH7 vektort hasonlitottam, es a jelolt LED-eket ehhez a teljes maszkhoz rendeltem.

A 20 paros modell azonban tobb LED-jeloltet rendelhet egy maszkhoz, es a LOW/Hi-Z ketertelmu. Ezert a maszkok sorozata meg nem allitja elo bizonyosan a harom karakter optikai kepet. A legszigorubb kovetkeztetes: a tizedesjegyben eltero felvetelparokban egy rovid, stabil CH4-es fazisablak jelenik meg vagy tunik el; a korabbi fizikai parscan szerint ez az ablak a `D1_b`, `D2_a`, `D3_e`, `D3_f` jeloltek valamelyikehez vagy ezek multiplexelt kombinaciojahoz kotheto.

### Kovetkeztetes es kovetkezo elemzesi irany

A ket par egymastol fuggetlenul ugyanazt a CH4-es mintat adja, ami erosebb bizonyitek, mint egyetlen felvetelpar. Ugyanakkor a CH4 -> konkret fizikai LED megfeleltetes tovabbra sem egyertelmu. A kovetkezo hasznos, mar adatbol elvegezheto lepes a 20 paros modell teljes idobeli sorozatanak vizsgalata: a CH4-es fazisablak elotti es utani maszkvaltasok sorrendjet kell osszevetni a harom karakter ismert szegmenskombinacioival, es megnezni, hogy a negy jelolt kozul melyik marad konzisztens mindket parban. Nem kerunk GPIO-irany/Hi-Z merest, mert az a jelenlegi lehallgatasbol nem hozzaferheto.


## A négy CH4-hez köthető LED-jelölt célzott szétválasztása

A célzott vizsgálat a 21.8/21.9 és 22.1/22.4 felvételpárokban kizárólag a CH4-et, valamint a korábbi fizikai párscan négy CH4-forrású jelöltjét vizsgálta: **D1_b, D2_a, D3_e, D3_f**. A teljes háromjegyű kijelzést vettem figyelembe, nem különálló karaktereket hibáztató szabályt.

### A fizikai párscan szerinti négy jelölt

A hat scan GPIO sorrendje CH1..CH7 = GPIO {6, 7, 0, 1, 10, 20, 21}; CH5/GPIO10 fix LOW volt. A 30-as két-GPIO-s mérésben a négy releváns irányított pár:

| Fizikai LED-jelölt | HIGH → LOW GPIO | CH-megfelelés |
|---|---|---|
| D3_e | GPIO1 → GPIO7 | CH4 → CH2 |
| D3_f | GPIO1 → GPIO0 | CH4 → CH3 |
| D2_a | GPIO1 → GPIO20 | CH4 → CH6 |
| D1_b | GPIO1 → GPIO21 | CH4 → CH7 |

Tehát a négy jelölt közös pontja a CH4 mint HIGH/forrás vonal; a lehetséges visszavezető (LOW/nyelő) vonal különbözik. A 30-as párscanban ezek a LED-ek különálló, egyedi eredményként szerepelnek. A 42-es párscan CSV-jében is előfordul mind a négy LED-címke, de az itt használt, részletes irányított pin-hozzárendelést a 30-as teszt sorrendje és firmware-je támasztja alá.

### A számjegyek tényleges szegmenskülönbsége

Szabványos 7-szegmenses jelöléssel (a=felül, b=jobb felső, c=jobb alsó, d=alul, e=bal alsó, f=bal felső, g=középső):

| Felvételpár | D1 | D2 | D3 | A változó számjegy szegmenskülönbsége |
|---|---|---|---|---|
| 21.8 → 21.9 | 2 → 2 | 1 → 1 | 8 → 9 | csak **e** változik (az e kialszik) |
| 22.1 → 22.4 | 2 → 2 | 2 → 2 | 1 → 4 | **f és g** bekapcsol |

Ebből a négy jelölt rangsora:

- **D3_e: nagyon erős egyezés a 21.8/21.9 párra.** A harmadik számjegy 8→9 változásának pontosan az e szegmens az egyetlen különbsége. D1_b és D2_a nem illeszkedik, mert az első két számjegy nem változik. D3_f sem illeszkedik ehhez a párhoz, mert a 8 és 9 f szegmense egyaránt világít.
- **D3_f: jó egyezés a 22.1/22.4 pár egyik változó szegmensére.** A harmadik számjegy 1→4 váltásakor az f és a g is bekapcsol; D3_f tehát az egyik ténylegesen változó szegmens. D3_e nem illeszkedik, mert az e egyik számjegyben sem világít. D1_b és D2_a itt sem illeszkedik, mert D1 és D2 változatlanul 2.
- **D1_b és D2_a: a két célzott pár egyikét sem magyarázza** a szokásos számjegy-szegmens logika szerint.
- A 22.1/22.4 párban a **D3_g** is szükséges lenne a teljes 1→4 szegmensváltozás leírásához. D3_g nem szerepel egyedi találatként a 30-as párscanban, és a 42-es scan CSV-jében sem látszik D3_g címke. Ez hiányzó fizikai pár vagy mérési/megfigyelési korlát lehet; nem szabad a g változását figyelmen kívül hagyni.

### A nyers hullámformák ellenőrzése

A négy CSV újra beolvasásával, a korábban meghatározott periódusokkal (21.8: 4011.4 µs; 21.9: 4011.0 µs; 22.1: 4011.8 µs; 22.4: 4010.9 µs), 80 fázisrekeszre hajtogatva és körbeforgatott fázisillesztést keresve:

| Pár | Legjobb körbeforgatás | Eltérő fázisrekesz | Eltérő bit |
|---|---:|---:|---|
| 21.8 / 21.9 | 52 / 80 | 2 | kizárólag CH4 |
| 22.1 / 22.4 | 48 / 80 | 5 | kizárólag CH4 |

A 21.8/21.9 párban a 68–69. fázisrekeszben a 21.8-as profil stabilan 0x08, a hozzá illesztett 21.9-es profil 0x00. A két rekesz konfidenciája 0.97 és 0.94. A 22.1/22.4 párban az illesztett 66–70. rekeszekben a 22.1-es profil 0x00, a 22.4-es 0x08; a konfidenciák rendre 0.73, 0.99, 0.79, 0.96 és 0.96. A különbség mindkét esetben kizárólag a CH4 biten van.

### Következtetés – mit választottunk szét, és mit nem?

A kijelzett számjegyek logikai mintázata alapján a négy jelölt közül:
1. **21.8/21.9 esetén D3_e a megfelelő szegmensjelölt.**
2. **22.1/22.4 esetén D3_f a megfelelő jelölt a két változó szegmens közül az egyikre; a másik a D3_g.**
3. **D1_b és D2_a egyik célzott eltérést sem magyarázza.**

Ez erős, két egymástól független kijelzettérték-változással alátámasztott logikai szűkítés. Ugyanakkor nem bizonyítja, hogy a CH4 egyetlen, kizárólagos fizikai LED-et hajt. A párscan alapján a CH4 (GPIO1) több különböző visszavezető vonallal is adhatott egyedi LED-találatot: CH2→D3_e, CH3→D3_f, CH6→D2_a, CH7→D1_b. A hullámformák csak a hét logikai szintet rögzítik, nem azt, hogy az alacsony szintű vonal OUTPUT LOW vagy Hi-Z volt-e. Emiatt a 0x08 állapotból nem lehet megállapítani, hogy a négy lehetséges áramút közül az adott pillanatban melyik zárult ténylegesen.

A legjobb jelenlegi modell tehát: **a CH4 egy közös meghajtó/forrásvonal, amelynek az adott időrésben érvényes LED-kapcsolata a többi vonal kimeneti irányától vagy multiplexelési állapotától függhet.** A 21.8/21.9 CH4-változása D3_e-vel, a 22.1/22.4 CH4-változása D3_f-fel egyezik; a D3_g további, külön magyarázandó eltérés. Ez a modell összhangban van a háromkarakteres teljes kijelzőkép együttes vizsgálatának követelményével, de a GPIO-irány/Hi-Z információ hiánya miatt még nem tekinthető végleges elektromos dekódolásnak.

A következő elemzési cél nem újabb általános GPIO-hipotézis, hanem a D3_f-hez tartozó GPIO1→GPIO0 és a D3_e-hez tartozó GPIO1→GPIO7 fizikai pár időbeli szerepének elkülönítése a már meglévő teljes maszk-sorozatokban, különös tekintettel a CH2, CH3, CH6 és CH7 alacsony szintű szakaszaira.


## CH4-jelölt visszavezető vonalak időbeli összevetése (CH2, CH3, CH6, CH7)

A 21.8, 21.9, 22.1 és 22.4 felvételek teljes, 24 576 mintás sorozatát ismét feldolgoztam. A vizsgálat nem csak a fázisrekesz modalitását nézte: a CH4=HIGH mintákban külön megszámoltam, hogy a négy lehetséges visszavezető vonal (CH2, CH3, CH6, CH7) éppen LOW vagy HIGH logikai szinten volt-e. Ez kizárólag logikai szint-átfedés; a GPIO kimeneti iránya továbbra sem ismert.

### 1. Általános CH4=HIGH átfedés

| Felvétel | CH4=HIGH minták | CH2 LOW | CH3 LOW | CH6 LOW | CH7 LOW |
|---|---:|---:|---:|---:|---:|
| 21.8 | 5667 | 38.8% | 40.5% | 38.6% | 100.0% |
| 21.9 | 4925 | 30.1% | 32.6% | 29.6% | 100.0% |
| 22.1 | 4268 | 19.5% | 22.3% | 19.0% | 100.0% |
| 22.4 | 5678 | 39.7% | 41.9% | 39.5% | 100.0% |

A CH7 a négy felvételben a CH4=HIGH minták gyakorlatilag mindegyikében LOW (21.8 és 22.1 alatt egy-egy kivételes minta volt). Ezért a CH4→CH7 / D1_b út logikai szinten szinte mindig lehetségesnek látszik, de éppen emiatt a CH7 nem ad jó megkülönböztető jelet. A CH2, CH3 és CH6 sokkal gyakrabban vált HIGH-ra, tehát ezek a vonalak a CH4 teljes aktív idejének nagyobb részében nem lehetnek LOW visszavezetők. Ez azonban csak összesített arány; nem azonos a konkrét szegmens-ablak elektromos útjának azonosításával.

### 2. A számjegyváltást hordozó fázisablak

A már illesztett fázisrekeszekben a CH4-eltérés pontos helyein megvizsgáltam mind a négy jelölt visszavezető vonal HIGH-arányát:

**21.8 / 21.9**, a 21.8-as profil 68–69. rekesze és a 21.9-es profil megfelelő 40–41. rekesze:
- A 21.8-as oldalon a két rekesz domináns maszkja 0x08; a 21.9-es oldalon 0x00.
- Mindkét rekeszben CH2, CH3, CH6 és CH7 HIGH-aránya 0 körüli (a néhány százalékos eltérés csak kisebbségi mintákból adódik).
- Közvetlenül előtte, a 65–67. rekeszekben a 0x60 (CH6+CH7 HIGH) dominál, miközben CH2 és CH3 LOW marad. A 68. rekeszre a CH6 és CH7 is LOW-ra vált, és megjelenik a CH4=HIGH / 0x08 állapot.

**22.1 / 22.4**, a 22.1-es profil 66–70. rekesze és a 22.4-es profil megfelelő 34–38. rekesze:
- A 22.1-es oldalon ezekben a rekeszekben jellemzően 0x00, a 22.4-es oldalon 0x08 a domináns maszk.
- A CH2, CH3, CH6 és CH7 mindkét oldalon végig közel 0 HIGH-arányú; a releváns rekeszekben tehát mind a négy jelölt visszavezető vonal LOW szintű a CH4-változás környezetében.
- A 22.4-es oldalon a CH4=HIGH / 0x08 állapot stabilan megjelenik, a 22.1-es oldalon ugyanezekben a fázisrekeszekben a 0x00 dominál.

### 3. Mit szűkít ez a négy jelöltön?

A teljes időbeli vizsgálat megerősíti, hogy a 21.8/21.9 és 22.1/22.4 közötti különbség valóban a CH4 bit rövid fázisablakának megjelenése/eltűnése. A négy lehetséges visszavezető vonal közül azonban **egyik sem választható ki pusztán a logikai szintekből a kritikus ablakban**, mert CH2, CH3, CH6 és CH7 ott mind LOW.

Az összesített aktivitás alapján:
- CH2 és CH3 nem különíthető el egymástól a kritikus ablakban; mindkettő LOW. A kijelzett számjegyek alapján D3_e a 21.8→21.9 változásra, D3_f pedig a 22.1→22.4 változás egyik szegmensére illeszkedik.
- CH6 a kritikus ablakban szintén LOW, így a D2_a út logikai szinten nem zárható ki, bár a kijelzett karakterek változása nem támasztja alá.
- CH7 szinte mindig LOW, amikor CH4 HIGH; ezért a D1_b út sem zárható ki logikai szint alapján, de a kijelzett karakterek változásával egyik vizsgált pár sem magyarázza.
- A 22.1→22.4 váltásban a D3_f mellett a D3_g változását is meg kell magyarázni; a D3_g fizikai párja továbbra sincs azonosítva.

**Szigorú következtetés:** a hullámformák a négy jelölt közül nem adnak további elektromos szétválasztást. A kijelzett számjegyek szegmenslogikája továbbra is D3_e-t teszi a 21.8/21.9 pár legjobb magyarázatává, és D3_f-et a 22.1/22.4 pár egyik változó szegmensévé. De a kritikus CH4-ablakban mind a négy jelölt visszavezető vonala LOW, ezért a logikai analizátor adataiból nem dönthető el, melyik vonal volt ténylegesen OUTPUT LOW, és melyik Hi-Z. Nem állítok ennél erősebb fizikai megfeleltetést.

A meglévő adatokból a következő hasznos ellenőrzés a CH4-ablak és a már ismert pair-scan LED-címkék teljes fázissorrendjének összevetése lehet, de a négy visszavezető közötti végleges elektromos döntéshez a hét logikai csatornánál több információ kellene; ilyen GPIO-irány/Hi-Z mérésre nem alapozunk.


## A fizikai párscan és a teljes háromjegyű kijelzőkép közös újraértékelése

A fizikai LED-pártesztet és a több-GPIO-s megfigyeléseket most a tényleges, három karakterből álló hőmérséklet-kijelzések célhalmazával vetettem össze. A kijelző firmware SVG-elrendezése megerősíti a pozíciókat: D1 az első nagy számjegy, D2 a második nagy számjegy, D3 a jobb oldali kisebb tizedesjegy. A vizsgált célképek tehát 21.8→D1=2,D2=1,D3=8; 21.9→2,1,9; 22.1→2,2,1; 22.4→2,2,4.

### Módszer

A szabványos hét szegmens mintákat használtam (a,b,c,d,e,f,g), de a három pozíció szegmenseit egyetlen közös halmazba vontam össze. A célhalmazt a fizikai pártesztben látott LED-címkékkel vetettem össze. A 30-as párteszt 28 egyedi, egyetlen LED-et megnevező sort és két none eredményt tartalmaz; ez a legtisztább páronkénti adat. A 42-es tesztet, a 60-as hármas, a 210-es négyes és a 180-as ötös tesztet külön ellenőrző forrásként használtam. A több-GPIO-s mérési eredményeket nem tekintettem az egyedi párok egyszerű uniójának, mert ezt a korábbi elemzés már cáfolta.

### A négy tényleges kijelzőkép lefedettsége a 30-as párteszt szerint

| Kijelzett érték | Kívánt LED-szegmensek | A 30-as pártesztből hiányzó szegmensek | Lefedettség |
|---|---:|---|---:|
| 21.8 | 14 | D1_d, D2_c, D3_a, D3_g | 10/14 |
| 21.9 | 13 | D1_d, D2_c, D3_a, D3_g | 9/13 |
| 22.1 | 12 | D1_d | 11/12 |
| 22.4 | 14 | D1_d, D3_g | 12/14 |

Ez a teljes kijelzőkép alapján fontos korrekció: **a 21.8, 21.9, 22.1 és 22.4 egyikét sem tudjuk a jelenlegi 30-as pártesztből teljes egészében előállítani.** A legközelebb a 22.1 áll, amelynél egyetlen szegmens hiányzik a mért pártérképből: D1_d, vagyis az első nagy számjegy alsó vízszintes szegmense.

A részletes hiányok jelentése:
- 21.8 és 21.9: az első számjegy D1_d, a középső számjegy D2_c és a kis jobb oldali karakter D3_a/D3_g hiányzik.
- 22.1: csak D1_d hiányzik.
- 22.4: D1_d és D3_g hiányzik.

### Keresztellenőrzés a többi fizikai méréssel

A különböző mérési sorozatokban előforduló, célképhez tartozó LED-címkék teljes uniója:

| Mérési sorozat | 21.8 lefedés | 21.9 lefedés | 22.1 lefedés | 22.4 lefedés |
|---|---:|---:|---:|---:|
| 30-as párteszt | 10/14 | 9/13 | 11/12 | 12/14 |
| 42-es párteszt | 10/14 | 9/13 | 10/12 | 11/14 |
| 60-as hármas teszt | 8/14 | 7/13 | 9/12 | 10/14 |
| 210-es négyes teszt | 10/14 | 9/13 | 10/12 | 11/14 |
| 180-as ötös teszt | 8/14 | 7/13 | 8/12 | 9/14 |

A négy célkép szempontjából a legfontosabb közös hiányok:
- **D1_d egyik mérési sorozatban sem jelent meg.** Ez nem csak a 30-as párteszt hiányossága.
- **D2_c egyik mérési sorozatban sem jelent meg.**
- **D3_a és D3_g egyik mérési sorozatban sem jelent meg.**
- A D2_e viszont mérési módtól függően változik: a 30-as és a 60-as tesztben megjelent, a 42-es, 210-es és 180-as sorozatban nem. Ezért a D2_e fizikai pár-hozzárendelése továbbra is bizonytalan.
- D1_f a 30-as pártesztben nem szerepelt, de a 42-es és több több-GPIO-s mérésben megjelent; ezt külön bizonytalanságként kell kezelni.

A több-GPIO-s mérésekben több célképhez tartozó szegmens ugyan megjelent különböző lépésekben, de egyetlen mérési lépés sem adta ki egyik teljes célhalmazt sem. A 210-es és 180-as mérések sok esetben AUX-elemeket vagy a célkarakterhez nem tartozó szegmenseket is bekapcsoltak. Ezek a kombinációk tehát nem tekinthetők tiszta, teljes számjegy-kirajzolási megoldásnak.

### Mit jelent ez a korábbi 121/721 eredményre?

A korábbi globális halmazvizsgálatban a 121 és 721 jelent meg teljesen lefedhető háromjegyű mintaként a 30-as párteszt alapján. Ez matematikailag helyes a 30-as mérésben ismert szegmenskészletre, de nem a jelenleg dekódolandó hőmérséklet-kijelzésekre vonatkozó eredmény. A tényleges STC1000 értékek 21.8, 21.9, 22.1 és 22.4; ezeknél a 30-as páros mérés hiányos. A 121/721 ezért nem bizonyítja, hogy a termosztát valós kijelzett értékeit már ki tudjuk rajzolni.

### A CH4-es négy LED-jelölt új értelmezése a teljes képpel

A korábbi szegmenslogikai megfeleltetés továbbra is áll:
- 21.8→21.9 esetén a harmadik számjegy 8→9 változása csak D3_e-t kívánja megváltoztatni.
- 22.1→22.4 esetén a harmadik számjegy 1→4 változása D3_f és D3_g bekapcsolását kívánja meg.

A teljes fizikai térkép azonban azt mutatja, hogy D3_g egyik korábbi fizikai scanben sem lett egyértelműen azonosítva. Ezért a CH4-es fázisablak D3_e/D3_f megfeleltetése továbbra is **szegmenslogikai korreláció**, nem teljes háromjegyű elektromos dekódolás. A D3_g hiánya miatt a 22.1→22.4 átmenet teljes szegmensváltozását a jelenlegi fizikai pármodell nem tudja lefedni.

### Következtetés és a következő célzott lépés

A teljes háromkarakteres újraértékelés legfontosabb eredménye nem egy új, már kirajzolható számjegy, hanem a hiányzó fizikai szegmensek azonosítása. A következő célzott vizsgálatot ezért **D1_d, D2_c, D3_a és D3_g** köré kell szervezni; a D2_e-t is újra kell ellenőrizni a 30-as/60-as és 42-es/210-es/180-as tesztek közötti ellentmondás miatt.

Nem érdemes újra általános kombinációs szkennelést indítani. A meglévő adatok alapján a következő mérésnek ezekre a konkrét, hiányzó LED-címkékre kell fókuszálnia, és minden eredményt a teljes háromjegyű kijelzőképpel együtt kell rögzíteni. A korábbi mérések korlátozása továbbra is érvényes: az eredeti STC1000 hét jelvezetéke a legtöbb fizikai teszt alatt csatlakoztatva maradt, ezért a pártérkép feltételes.


## D1_d célzott vizsgálata – 2026-12-02

A 22,1-es teljes kijelzéshez szükséges D1 szegmenskészlet: D1_a, D1_b, D1_d, D1_e, D1_g; a korábbi tiszta párscan címkéi közül csak a D1_d hiányzik. Ezért a következő visszafejtési cél a D1_d, de a hiányzó címke nem tekinthető bizonyítéknak arra, hogy a LED nem kapcsolt be: a felhasználó jelezte, hogy a korábbi méréseknél a halvány elemeket nem mindig jegyezte fel.

### A két párscan lefedettsége

A hat scan GPIO sorrendje a célzott firmware-ben: GPIO {6, 7, 0, 1, 20, 21} = CH1, CH2, CH3, CH4, CH6, CH7. A 30 lépéses célzott párfirmware a hat vonal mind a 30 irányított párját lefedi; GPIO10/CH5 fix LOW és kimarad a párokból. Ez a mérés tehát nem vizsgálhatott olyan D1_d meghajtást, amelynek egyik oldala CH5/GPIO10.

A hétvonalas 42-pár firmware sorrendje: GPIO {6, 7, 0, 1, 10, 20, 21} = CH1..CH7. A firmware 7×6 irányított párt vizsgál; az adott forrás HIGH, a nyelő LOW, a többi öt vonal Hi-Z. A 42-es CSV lépéseinek megfeleltetése:
- 4, 10, 16, 22: a nyelő GPIO10/CH5, rendre a forrás GPIO6, GPIO7, GPIO0, GPIO1.
- 25–30: a forrás GPIO10/CH5, a nyelő rendre GPIO6, GPIO7, GPIO0, GPIO1, GPIO20, GPIO21.

A 42-es párscanben a CH5-öt érintő első három nyelő-pár eredménye none, a 22. lépés (GPIO1/CH4 HIGH → GPIO10/CH5 LOW) a frissebb pair_scan_42.csv szerint multiple. A GPIO10 forrású 25–30. lépések mind none címkével szerepelnek. A régebbi gyökérbeli stc1000-led-map.csv ugyanennek a 22. lépésnek üres eredményt rögzít. Ez eltérő megfigyelési menet/annotáció, ezért a 22. lépést nem szabad bizonyított D1_d-ként átnevezni; viszont ez az egyetlen CH5-ös irány, amelynél a frissebb CSV több LED együttes felvillanását rögzíti.

### Jelenlegi legjobb jelölt

A célzott ismétlő mérés első számú jelöltje:

**GPIO1 / CH4 HIGH → GPIO10 / CH5 LOW** (a hétvonalas 42-pár firmware-ben 22. lépés).

Indok: a 30-pár mérés a CH5-öt teljesen kihagyta; a 42-pár mérésben a GPIO10 forrású irányok mind üresek, míg a CH4→CH5 irány a frissebb CSV-ben többes felvillanást adott. Ez csak prioritási jelölt, nem D1_d-azonosítás. A többi CH5-öt érintő irányt is újra kell ellenőrizni, mert a régi mérésnél a halvány LED-ek feljegyzése nem volt következetes.

### Következő mérés – szűkített terv

Ne ismételjük meg a teljes 30/42 általános scan-t első lépésként. A következő fizikai vizsgálat a 12 CH5-öt érintő irányított párra koncentráljon:
1. GPIO6, GPIO7, GPIO0, GPIO1, GPIO20, GPIO21 → GPIO10 (CH5 nyelő).
2. GPIO10 (CH5 forrás) → GPIO6, GPIO7, GPIO0, GPIO1, GPIO20, GPIO21.

A legelső ismétlendő lépés a GPIO1→GPIO10 pár. Minden párnál az egész háromjegyű kijelzőképet kell figyelni, nem csak a D1 szegmenst; a halványan világító részeket is külön fel kell jegyezni. A lépéseket rövid, azonos impulzusokkal és azonos megfigyelési körülmények között érdemes többször megismételni, a kijelzőről készített fotóval vagy videóval dokumentálva.

Elektromos feltétel: a 42-pár firmware dokumentációja szerint minden tesztvonalnak a pár kivételével Hi-Z-nak kell lennie, de a mérés előtt az eredeti STC1000 vezérlő kimeneteit a hét kijelzővezetékről le kell választani, vagy garantáltan nagyimpedanciássá kell tenni. A korábbi mérési dokumentáció kifejezetten rögzíti, hogy a 210-es négyes teszt alatt az eredeti vezérlő vonalai csatlakoztatva maradtak; az ilyen mérés nem tekinthető a panel önálló, tiszta mátrixmérésének.

**Következtetés:** a meglévő adatok nem adják meg a D1_d pontos GPIO-párját. A CH4→CH5 pár a legerősebb konkrét ismétlési jelölt, mert a frissebb 42-es CSV itt többes felvillanást rögzít, de a D1_d csak akkor rendelhető hozzá, ha az ismételt, teljes kijelzőképes megfigyelés egyértelműen azonosítja.


## A 42-páros tesztfirmware használata – kezelőfelület pontosítása

A firmware forrásfájlja a repó `main` ágán található: `esp32c3_stc1000_display_test/esp32c3_stc1000_display_test.ino`. GitHub-fájloldal: https://github.com/kohalmi666/teszt/blob/main/esp32c3_stc1000_display_test/esp32c3_stc1000_display_test.ino

A CH4→CH5 párt nem a forráskódban kell kiválasztani. A firmware feltöltése után az ESP32-C3 saját Wi-Fi hozzáférési pontot indít `STC-1000-Display-Test` néven; a jelszó `stc1000test`. Telefonról vagy számítógépről erre a Wi-Fi-re csatlakozva a böngészőben a `http://192.168.4.1` címet kell megnyitni. A weboldalon a Forrás listában `CH4 · GPIO1`, a Nyelő listában `CH5 · GPIO10` választandó, majd a `Kiválasztott pár indítása` gombbal indul a mérés. A `AZONNALI LEÁLLÍTÁS` gomb leállítja a meghajtást.

A firmware a 7 vezeték mind a 42 irányított párját képes kézzel kiválasztva tesztelni; nem futtatja automatikusan végig a teljes sort. A CH4→CH5 az előre kiválasztott első vizsgálati pár, nem automatikusan elinduló lépés. Feltöltés előtt ellenőrizni kell a megfelelő ESP32-C3 boardot és portot az Arduino IDE-ben. A mérés csak az eredeti vezérlő kijelzővezetékektől való elektromos leválasztása vagy igazolt Hi-Z állapota mellett végezhető biztonságosan.


## Firmware kezelőfelület – hálózati mód korrekciója

A `esp32c3_stc1000_display_test` első változata SoftAP módot használt. Ez eltér a projekt korábbi, elvárt használatától. A következő firmware-verziót Wi-Fi kliens (STA) módban kell elkészíteni, a projekt meglévő Wi-Fi konfigurációját (`p.c`) felhasználva. Nem indíthat saját AP-t, és nem kérheti a felhasználótól külön Wi-Fi hálózatra csatlakozást. A mérési funkció és a kiválasztandó CH4/GPIO1 → CH5/GPIO10 pár változatlan.


## 42-páros firmware – Wi-Fi kliens (CL/STA) mód, AP nélkül

A felhasználó pontosította, hogy a projektben már meglévő `p.c` fájl tartalmazza a hálózat nevét és jelszavát; ezt kell felhasználni. A 42-páros tesztfirmware ezért nem deklarál külön SSID-t/jelszót, hanem `#include "p.c"` útján a `WIFI_SSID` és `WIFI_PASSWORD` változókat olvassa.

A firmware frissítve a `main` ágon:
- kizárólag `WiFi.mode(WIFI_STA)` kliensmódot használ;
- nem tartalmaz `WIFI_AP` vagy `softAP` indítást és nincs AP-visszaesés;
- 20 másodpercig próbál csatlakozni a `p.c`-ben megadott hálózathoz;
- sikertelen csatlakozáskor soros monitoron hibát jelez, Wi-Fi-t kikapcsol, a hét kijelzővonalat Hi-Z állapotban hagyja, és nem indít webkiszolgálót;
- sikeres csatlakozáskor 115200 baud sebességű soros monitoron kiírja az IP-címet; a kezelőfelület ezen a címen érhető el a helyi hálózatról.

**Fontos a fordításhoz:** a `p.c` fájlnak az Arduino sketch könyvtárában, az `.ino` fájl mellett kell lennie, és a benne deklarált változóneveknek `WIFI_SSID` és `WIFI_PASSWORD`-nek kell lenniük. A `p.c` tartalmát a firmware nem módosítja. A firmware fájl:
https://github.com/kohalmi666/teszt/blob/main/esp32c3_stc1000_display_test/esp32c3_stc1000_display_test.ino

Firmware commit: `6e23c3f855ae9841adedc3a8bd368b9fa2c46698`.


## Projektkötöttség – a Serial használata tilos

A felhasználó külön jelezte, hogy ebben a projektben **nem szabad Serial kommunikációt használni**. Ezt minden további firmware-módosításnál kötelező betartani:
- ne kerüljön a kódba `Serial.begin()`, `Serial.print()`, `Serial.println()` vagy más Serial-alapú naplózás;
- hibajelzést és állapotinformációt a meglévő kezelőfelületen / más, a projekthez illő módon kell megoldani;
- a Wi-Fi IP-címét sem Serial monitoron kell közölni. A CL/STA hálózati mód maradjon, AP módot nem szabad indítani.

A legutóbbi 42-páros firmware-változatban bevezetett Serial-sorok ezért nem tekinthetők elfogadható megoldásnak; a felhasználó ezeket a saját példányában már kikommentelte. Ezt a korlátozást a következő kódmódosításoknál alapértelmezett projektkövetelményként kell kezelni.


## CH4→CH5 célzott próba – nincs látható LED-fény (2026-12-02)

A felhasználó a webes kezelőfelületen a **CH4 / GPIO1 forrás (HIGH) → CH5 / GPIO10 nyelő (LOW)** irányt választotta. A visszajelzett állapot:

- `timer_ready=true`
- `drive_enabled=true`
- `source=CH4 GPIO1`
- `sink=CH5 GPIO10`
- `pulse_width_us=100`
- `frame_period_us=4000`
- `duty_percent=2.5`
- `pulse_count=18144`
- `all_other_lines=Hi-Z`
- A felhasználó megfigyelése: **nem világít semmi**.

A 18 144 impulzus 4 ms-os periódussal kb. 72,6 másodpercnyi folyamatos tesztnek felel meg. A státusz azt igazolja, hogy a firmware engedélyezett állapotban futtatja az időzített meghajtási ciklust; önmagában nem igazolja a GPIO-k fizikai feszültségszintjét vagy a panelen átfolyó LED-áramot.

A korábbi 42-es mérésben a CH4→CH5 irány frissebb CSV-bejegyzése `multiple` volt, a régebbi feljegyzésben viszont üres eredmény szerepelt. Ezért a mostani sötét kijelző alapján a CH5 szerepe nem zárható ki, és a pár nem rendelhető hozzá LED-hez.

### Következő izolált ellenőrzés

Elsőként ugyanazzal a 100 µs / 4000 µs időzítéssel a **fordított irányt** kell kipróbálni:

**CH5 / GPIO10 forrás (HIGH) → CH4 / GPIO1 nyelő (LOW).**

A két próba között csak a forrás és a nyelő cserélődjön; így a polaritás hatása külön vizsgálható. Ha ez sem ad látható fényt, a következő lépés előtt a GPIO1 és GPIO10 tényleges HIGH/LOW feszültségét kell megmérni a panelhez képest, illetve ellenőrizni a közös GND-t és a vezetékazonosítást. A 100 µs-os impulzus láthatósága is lehet korlátozó tényező, de az impulzusszélességet ne növeljük addig, amíg az áramkorlátozás és az eredeti vezérlőtől való elektromos leválasztás nincs igazolva.

### Firmware-korlátozás ellenőrzése

A esp32c3_stc1000_display_test.ino fájlból eltávolítottam az összes Serial-alapú naplózást. A Wi-Fi mód továbbra is kizárólag kliens (STA/CL); AP mód nincs. A p.c include és a benne használt hálózati változók változatlanok.


## CH4→CH5 ismételt mérés – halvány D1_g (2026-12-02)

A felhasználó a 42-páros tesztfirmware-rel ismét a **CH4 / GPIO1 HIGH → CH5 / GPIO10 LOW** irányt vizsgálta. A webes státusz:

- `timer_ready=true`
- `drive_enabled=true`
- `source=CH4 GPIO1`
- `sink=CH5 GPIO10`
- `pulse_width_us=100`
- `frame_period_us=4000`
- `duty_percent=2.5`
- `pulse_count=18144`
- `all_other_lines=Hi-Z`

A felhasználó most azt figyelte meg, hogy **halványan világít az első nagy számjegy középső vízszintes LED-szegmense**. A pozíció/szegmens alapján ez **D1_g**.

Ez a közvetlen fizikai megfigyelés azt jelenti, hogy a CH4→CH5 irány legalább egy LED-et ténylegesen meghajt a megadott időzítés mellett. A korábbi 42-páros CSV-ben szereplő `multiple` és a régebbi üres annotáció nem írja le megfelelően a halvány fényt; a felhasználó korábbi jelzése szerint a halvány LED-ek a korábbi mérések során nem mindig kerültek feljegyzésre.

**Bizonyossági megjegyzés:** a D1_g az észlelt fizikai hely alapján azonosított szegmens. Ez még nem bizonyítja, hogy a CH4→CH5 kizárólag D1_g-t kapcsol, illetve hogy más kijelzőállapotban nincs további LED ugyanazon a párkapcsolaton.

**Következő mérési javaslat:** ugyanazt a CH4→CH5 párt változatlan beállítással ismételd meg, és a teljes háromjegyű kijelzőt figyeld, különösen a halvány LED-eket. Ne változtass egyszerre a polaritáson és az impulzusidőn; a mostani D1_g megfigyelést rögzítsük stabilan, mielőtt új elektromos beállítást próbálunk.


## CH4→CH5 ismételt próba – teljesen sötét kijelző (2026-12-02)

A korábbi, egyszeri „halvány D1_g” megfigyelés után a felhasználó változatlan CH4 / GPIO1 HIGH → CH5 / GPIO10 LOW beállítással újra mérte a párt. Az új visszajelzés: **a kijelző teljesen sötét**.

Ezért a korábbi halvány D1_g észlelés jelenleg nem reprodukálható. A CH4→CH5 párt nem tekintjük bizonyított D1_g-meghajtásnak, és nem rendeljük hozzá megbízhatóan egyetlen LED-hez sem. A régebbi CSV „multiple” annotációja és a változóan észlelt halvány fények mellett a pár eredménye **bizonytalan / nem reprodukálható**.

Következő lépésként ne változzon egyszerre több meghajtási paraméter. A sötét ismétlés rögzítése után a párt csak kontrollált, egyváltozós vizsgálatban érdemes tovább tesztelni; a GPIO-k és az eredeti vezérlő közötti elektromos biztonsági feltételek maradjanak érvényben.


## CH5→CH4 ismételt próba – reprodukálható halvány D1_g (2026-12-02)

A felhasználó pontosította a polaritás szerinti eredményt: **CH5 / GPIO10 HIGH → CH4 / GPIO1 LOW irányban a kijelző első nagy számjegyének középső vízszintes LED-szegmense (D1_g) halványan, de megbízhatóan világít**.

Ez eltér a fordított **CH4→CH5** iránytól, amelynél a felhasználó teljesen sötét kijelzőt jelzett. A két irány eredményét külön kell kezelni; nem felcserélhetőek.

### Jelenlegi megbízható megfigyelés
- Forrás: CH5 / GPIO10, HIGH
- Nyelő: CH4 / GPIO1, LOW
- Más vonalak: Hi-Z (a firmware státusza szerint)
- Megfigyelt elem: D1_g
- Fényerő: halvány, de ismételhető/megbízható a felhasználó visszajelzése szerint

**Következtetés:** CH5/GPIO10 részt vesz a kijelző meghajtásában; nem zárható ki és nem kezelhető automatikusan fix, kihagyható vonalként. A CH5→CH4 pár D1_g-hez rendelt, reprodukálható fizikai megfigyelés, de ez még nem bizonyítja, hogy az adott pár minden kijelzőállapotban kizárólag D1_g-t kapcsol.


## CH5→CH3 célzott próba – halvány D1_c (2026-12-02)

A felhasználó újabb fizikai megfigyelése a 42-páros tesztfirmware-rel:

- Forrás: **CH5 / GPIO10 HIGH**
- Nyelő: **CH3 / GPIO0 LOW**
- Megfigyelés: az első nagy számjegy jobb alsó függőleges szegmense halványan világít.
- Szegmensjelölés: **D1_c** (a korábban használt hét-szegmenses elnevezés szerint).

Ez a CH5-öt érintő második fizikai pár, amelyhez a felhasználó kijelzőelemet társított: a korábban rögzített CH5→CH4 irányban halvány D1_g volt megfigyelhető, most CH5→CH3 irányban halvány D1_c. Mindkét megfigyelés halvány fényre vonatkozik.

**Következtetés:** a CH5/GPIO10 nem tekinthető kihagyható vagy biztosan fix LOW vonalnak; a fizikai tesztben aktív forrásként LED-szegmenst tud meghajtani. A jelenlegi megfigyelések nem bizonyítják, hogy az egyes párok minden körülmény között kizárólag a megnevezett szegmenst kapcsolják. A további jegyzőkönyvezésben a halvány felvillanásokat is rögzíteni kell, és az eredményeket a teljes háromjegyű kijelzőkép alapján kell értékelni.


## Következő mérési terv – CH5 forrású halvány szegmensek célzott térképezése (2026-12-02)

A CH5/GPIO10 HIGH → másik GPIO LOW irányban eddig két halvány, felhasználó által megfigyelt szegmens szerepel:
- CH5→CH4: D1_g
- CH5→CH3: D1_c

### Következő lépések

1. A meghajtási paramétereket egyelőre ne változtassuk: 100 us impulzusszélesség, 4000 us periódus, 2,5% duty, a kiválasztott pár kivételével minden vonal Hi-Z.
2. Teszteljük végig a CH5 forrásirány fennmaradó nyelőit: CH5→CH1, CH5→CH2, CH5→CH6 és CH5→CH7. A CH5→CH3 és CH5→CH4 eredményeket már rögzítettük.
3. Minden párt legalább háromszor, azonos körülmények között ellenőrizzünk. Jegyezzük fel a teljes háromjegyű kijelzőképet, a halványan felvillanó elemeket és azt is, ha teljesen sötét.
4. Csak a CH5-forrású hat irány felmérése után vizsgáljuk a fordított polaritásokat (CH1/CH2/CH3/CH4/CH6/CH7 HIGH → CH5 LOW). Így a forrás/nyelő szerep hatása elkülöníthető.
5. A következő mérési körben ne növeljük az impulzusidőt, és ne változtassunk egyszerre több paramétert. Az eredményeket ne kizárólag egyetlen szegmens alapján, hanem a teljes kijelzőképpel együtt értékeljük.

A jelenlegi két halvány megfigyelés még nem ad teljes LED-mátrixot, de indokolja a CH5 körüli célzott vizsgálatot. A halvány fény lehet valódi LED-áram, de a pontos elektromos ok és az adott pár kizárólagos szegmens-hozzárendelése még nincs igazolva.


## CH5 forrású irányok teljes ellenőrzése – 2026-12-02

A felhasználó a CH5/GPIO10 HIGH forrású irányokat azonos beállításokkal ellenőrizte. Az eredmények:

| Forrás → nyelő | Megfigyelés |
|---|---|
| CH5 → CH1 | teljesen sötét kijelző |
| CH5 → CH2 | teljesen sötét kijelző |
| CH5 → CH3 | halvány D1_c (első nagy számjegy jobb alsó függőleges szegmense) |
| CH5 → CH4 | halvány D1_g (első nagy számjegy középső vízszintes szegmense) |
| CH5 → CH6 | teljesen sötét kijelző |
| CH5 → CH7 | teljesen sötét kijelző |

A tesztek az előző mérési körben használt beállításokkal történtek; az ismert firmware-paraméterek: 100 us impulzusszélesség, 4000 us periódus, 2,5% duty, a többi vonal Hi-Z.

**Következtetés:** a CH5 forrású irányok közül a CH3 és CH4 nyelő ad halvány fényt, míg a CH1, CH2, CH6 és CH7 nyelővel a kijelző sötét. Ez a CH5-höz tartozó fizikai kapcsolatok szűkebb körét jelöli ki. A két pozitív megfigyelés D1_c és D1_g szegmenshez társul, de a halvány fény oka, a párkapcsolatok kizárólagossága és az eredeti vezérlő esetleges elektromos hatása még nincs tisztázva.

**Következő mérési kör:** a fordított polaritás vizsgálata: CH1, CH2, CH3, CH4, CH6, CH7 HIGH → CH5 LOW. Azonos impulzusbeállításokkal, minden más vonalat Hi-Z állapotban tartva. Különösen fontos a CH3→CH5 és CH4→CH5 eredmény, mert ezek választják el a polaritásfüggő viselkedést a CH5 forrású eredménytől. A teszt közben a teljes kijelzőképet és a halvány elemeket is rögzíteni kell.


## CH5 felé irányuló fordított polaritású tesztek – 2026-12-02

A felhasználó ellenőrizte az összes releváns fordított irányt: CH1, CH2, CH3, CH4, CH6 és CH7 HIGH → CH5 LOW. **Egyik irányban sem világított a kijelző.**

Ez a CH5 forrású vizsgálattal együtt:
- CH5 → CH1: sötét
- CH5 → CH2: sötét
- CH5 → CH3: halvány D1_c
- CH5 → CH4: halvány D1_g
- CH5 → CH6: sötét
- CH5 → CH7: sötét
- CH1/CH2/CH3/CH4/CH6/CH7 → CH5: mind sötét

**Értelmezés:** az eddigi fizikai tesztben a két halvány jelenség csak a CH5 HIGH → CH3/CH4 LOW polaritásnál jelentkezett. A fordított irányok teljes sötétsége alátámasztja, hogy a megfigyelt fény polaritásfüggő. Ez azonban önmagában nem bizonyítja, hogy CH5 klasszikus közös anód vagy katód, és nem azonosítja a teljes kijelző meghajtási topológiáját.

**Következő lépés:** ne indítsunk újabb teljes kombinációs keresést, és egyelőre ne változtassunk impulzusparamétereket. A két pozitív esetet (CH5→CH3 és CH5→CH4) kell kontrolláltan megismételni, azonos 100 us / 4000 us beállításokkal, legalább három alkalommal, közben a teljes kijelzőt és a halvány fény erősségét rögzítve. Ha reprodukálhatóak, külön mérjük meg a CH5→CH3 és CH5→CH4 vonalpár feszültségét/áramát vagy ellenőrizzük a tényleges kimeneti állapotokat, mielőtt nagyobb kitöltési tényezővel kísérleteznénk. Az eredeti kontroller legyen leválasztva vagy bizonyítottan Hi-Z állapotban a teszt alatt.


## CH5→CH3 és CH5→CH4 reprodukálhatósági ellenőrzése – 2026-12-02

A felhasználó mindkét korábban pozitív, halvány fényt adó CH5-forrású irányt három-három alkalommal megismételte. **Mind a hat ismétlés pozitív volt**:

| Forrás → nyelő | Ismétlések | Eredmény |
|---|---:|---|
| CH5 / GPIO10 HIGH → CH3 / GPIO0 LOW | 3/3 | halvány, de látható D1_c |
| CH5 / GPIO10 HIGH → CH4 / GPIO1 LOW | 3/3 | halvány, de látható D1_g |

A korábban mért fordított irányok (CH3→CH5 és CH4→CH5) sötétek voltak; a CH5 forrású többi irány (CH5→CH1, CH2, CH6, CH7) szintén teljesen sötét volt.

**Frissített következtetés:** a CH5→CH3 / D1_c és CH5→CH4 / D1_g megfigyelés reprodukálható, nem egyszeri felvillanás. A két jelenség a vizsgált polaritásban jelentkezik, a fordított polaritásban nem. Ez megerősíti, hogy CH5/GPIO10 aktív forrásként részt vesz a kijelző meghajtásában, ezért nem hagyható ki és nem kezelhető automatikusan fix LOW vonalként.

A halvány fényerő okát, az egyes vonalpárok kizárólagos szegmens-hozzárendelését és az eredeti vezérlő kimeneti állapotainak szerepét ez az ismétlés önmagában nem dönti el. A következő lépés ezért ne az impulzusidő növelése legyen: előbb a két pozitív eset elektromos viselkedését kell célzottan vizsgálni, változatlan meghajtási paraméterek mellett, az eredeti vezérlőtől elektromosan biztonságosan leválasztott kijelzőn.


## Állítható kitöltési tényező a 42-páros tesztfirmware-ben – 2026-12-02

A felhasználó jelezte, hogy feszültség-/árammérést nem tud végezni, ezért a következő vizsgálatot a firmware-ből, vizuális megfigyeléssel kell folytatni. A `main` ágon frissült a `esp32c3_stc1000_display_test/esp32c3_stc1000_display_test.ino` firmware:

- A webes kezelőfelületen állítható az impulzusszélesség 100–400 us között, 25 us-os lépésekben.
- A periódus változatlanul 4000 us (250 Hz).
- Ez 2,5–10% kitöltési tényezőnek felel meg; az alapérték továbbra is 100 us / 2,5%.
- A státuszoldal a tényleges impulzusszélességet és kitöltést jelzi.
- A szerveroldal ellenőrzi a 100–400 us tartományt; a firmware nem fogad el ezen kívüli értéket.
- A 7 GPIO kiosztás, a forrás HIGH / nyelő LOW működés, a másik öt vonal Hi-Z állapota változatlan.
- A Wi-Fi továbbra is kizárólag STA/CL mód; AP mód és Serial naplózás nincs.

**Javasolt következő vizsgálat:** kizárólag a két reprodukálható pozitív párt teszteljük: CH5→CH3 és CH5→CH4. Mindkettőnél induljunk 100 us-ról, majd külön-külön 125, 150, 175 és 200 us értékekkel próbáljuk, és minden lépésnél jegyezzük fel, hogy a halvány D1_c / D1_g fény erősödik-e, változatlan marad-e, vagy más szegmensek is megjelennek. Egy mérési lépésben csak az impulzusszélesség változzon. 200 us fölé egyelőre ne menjünk; az eredeti vezérlő és a kijelző elektromos leválasztásának feltétele továbbra is érvényes.

Ez a firmware-módosítás lehetővé teszi a vizuális összehasonlítást műszeres mérés nélkül, de önmagában nem korlátozza az áramot és nem igazolja a kijelző áramkorlátozását. Ha a fény hirtelen erősödik, nem kívánt elemek gyulladnak ki, vagy bármi melegedést észlelsz, azonnal állítsd le.


## Kitöltési tényező növelésének vizuális hatása – 2026-12-02

A felhasználó a frissített firmware állítható impulzusszélességével megfigyelte, hogy **a kitöltési tényező növelésével a CH5→CH3 és CH5→CH4 tesztek során a kijelző fénye fokozatosan erősödik**. A visszajelzés szerint a fényerő növekedése egyenletesen követi a kitöltés emelését.

Ez összhangban van azzal, hogy a korábban reprodukálhatóan megfigyelt D1_c (CH5→CH3) és D1_g (CH5→CH4) LED-ek impulzusszerű meghajtást kapnak, és a nagyobb bekapcsolási idő növeli az átlagos fénykibocsátást. Ez erősíti a két pozitív vonalpár valódi LED-meghajtásként való értelmezését, de önmagában nem bizonyítja a teljes mátrix topológiáját, a LED-áramot vagy az áramkorlátozás megfelelőségét.

**Biztonsági korlát:** műszeres árammérés hiányában ne emeljük tovább automatikusan a kitöltést. A korábban kijelölt 200 us / 5% felső vizsgálati pont fölé ne menjünk. Rögzítsük külön a CH5→CH3 és CH5→CH4 fényerőváltozását, és figyeljük, hogy megjelenik-e bármilyen további szegmens vagy rendellenes melegedés. Rendellenességnél azonnali leállítás szükséges.

## 400 us impulzusszélességű vizuális próba – 2026-12-02

A felhasználó a kitöltést a firmware által engedélyezett felső értékig, **400 us-ig** emelte (4000 us periódus mellett ez **10% duty**). A visszajelzése szerint:

- csak az első nagy számjegy középső vízszintes szegmense világított (D1_g);
- más szegmens nem gyulladt ki;
- a D1_g fényereje ekkor már megfelelően erős / jól látható volt.

A felhasználó ebben a visszajelzésben nem nevezte meg külön a kiválasztott forrás–nyelő párt, ezért ezt a megfigyelést egyelőre nem rendeljük automatikusan sem a CH5→CH3, sem a CH5→CH4 irányhoz. A fizikai pozíció alapján az észlelt elem D1_g, de a konkrét meghajtó párt a mérési naplóban még pontosítani kell.

**Értelmezés:** a 400 us-os próbában nem jelent meg látható mellékvilágítás; a kitöltés növelése a megfigyelt szegmens fényerejét növelte. Ez hasznos vizuális eredmény, de nem bizonyítja az áramkorlátozás meglétét vagy megfelelőségét, és nem ad információt a LED-en átfolyó csúcs-/átlagáramról.

**Biztonsági megjegyzés:** a 400 us / 10% érték meghaladja a korábban javasolt, műszeres árammérés nélküli 200 us / 5% vizsgálati korlátot. A további tesztelést egyelőre legfeljebb 200 us-on folytassuk; 400 us-on ne hagyjuk tartósan működni a meghajtást. Ha bármilyen melegedés, szokatlan fényerő-változás vagy nem kívánt szegmens jelenik meg, azonnal állítsuk le.

## CH5→CH4 és CH5→CH3 megerősített 400 us-os vizuális próba – 2026-12-02

A felhasználó pontosította az előző, 400 us-os mérés forrás–nyelő párját, és a másik pozitív CH5-forrású párt is ellenőrizte. A két megfigyelés:

| Forrás → nyelő | Megfigyelt szegmens | 400 us-os vizuális eredmény |
|---|---|---|
| CH5 / GPIO10 HIGH → CH4 / GPIO1 LOW | D1_g – első nagy számjegy középső vízszintes szegmense | A fényerő nő; más LED nem világít |
| CH5 / GPIO10 HIGH → CH3 / GPIO0 LOW | D1_c – első nagy számjegy jobb alsó függőleges szegmense | A fényerő nő; más LED nem világít |

Mindkét esetben a periódus 4000 us, a 400 us impulzusszélesség 10% kitöltésnek felel meg. A felhasználó szerint a két célzott szegmens fényereje így már jól látható / megfelelő, és egyik próbában sem jelent meg más világító LED.

**Pontosított értelmezés:** a CH5→CH4 / D1_g és CH5→CH3 / D1_c kapcsolatot a korábbi 3/3 ismétléses, halvány megfigyelések, valamint a mostani kitöltésfüggő fényerő-növekedés egyaránt támogatja. A két párnál a vizsgált 400 us-os beállításon nem észleltek látható mellékvilágítást. Ez erős fizikai bizonyíték a két megfigyelt szegmens és a két irányított lábpár kapcsolatára, de nem bizonyítja a teljes kijelzőmátrixot, az áramkorlátozást vagy az LED-ek biztonságos tartós áramát.

**Biztonsági korlát változatlan:** a 400 us / 10% meghaladja a korábban műszeres árammérés nélkül kijelölt 200 us / 5% vizsgálati felső határt. A 400 us-os értéket ne használjuk tartós üzemi beállításként, és egyelőre ne folytassuk ezen vagy magasabb kitöltésen a tesztet. A következő vizsgálatok legfeljebb 200 us-on történjenek, amíg az áramkorlátozás és a terhelhetőség nincs igazolva.

## A két igazolt CH5-kapcsolat beemelése a teljes pármodellbe – 2026-12-02

A célzott fizikai tesztek alapján a fő LED-pármodell két új, reprodukálható irányított kapcsolatot kapott:
- CH5 / GPIO10 HIGH → CH3 / GPIO0 LOW = D1_c
- CH5 / GPIO10 HIGH → CH4 / GPIO1 LOW = D1_g

Mindkettőnél 3/3 ismétlésben megjelent a megnevezett szegmens; a kitöltés növelése a fényerőt növelte, és a felhasználó 400 us / 4000 us beállításnál sem látott más világító LED-et. Ezek a kapcsolatok közvetlen fizikai/optikai tesztből származnak, nem az eredeti analizátoros CSV-kből.

A `main` ágon frissült:
- `stc1000_phase_pair_model.py`: a `KNOWN_PAIRS` most 22 kapcsolatot tartalmaz, a `SCAN_CHANNELS` pedig mind a hét csatornát vizsgálja;
- `docs/STC1000_LED_REVERSE_ENGINEERING_2026-12-02.md`: külön fejezet rögzíti az új kapcsolatokat, bizonyítéki eredetüket és korlátaikat.

Visszamenőleges korlátozás: a régi hullámforma-CSV-kben CH5 végig LOW, ezért a két új, CH5-forrású pár nem aktiválódik a régi maszkokból számolt előrejelzésekben. Ez nem cáfolja a fizikai mérést, csak azt jelenti, hogy az eredeti felvételek nem tartalmaznak CH5 HIGH mintát.

A 400 us / 10% vizuálisan működött, de továbbra sem igazolja az áramkorlátozást vagy a tartós terhelhetőséget. Műszeres árammérés nélkül a további vizsgálati felső határ maradjon 200 us / 5%.
## Új, még pontosítandó többes lábpár-megfigyelés – 2026-12-02

A felhasználó további próbák során azt tapasztalta, hogy a „6-ról 4-re” kombináció ugyanazt a látható eredményt adta, mint az általa „5-ről 1-re” kombinációként megnevezett próba, és több más kombináció is hasonló eredményt adott.

A megfigyelés fontos figyelmeztetés: a jelenlegi egy-LED–egy-irányított-pár megfeleltetés nem tekinthető általános szabálynak. Egy látható szegmenshez több vezetékkombináció is vezethet, vagy a vizsgálati környezet / a többi csatlakoztatott vezérlőkimenet befolyásolhatja a fényutat. A pontos elektromos ok egyelőre nem ismert.

**Ezeket a kombinációkat még nem vettem fel a modellbe.** A „6→4” és „5→1” jelölés fizikai GPIO-számot vagy CH-csatornaszámot jelenthet; a pontos értelmezés és a teljes megfigyelt LED-kép tisztázása nélkül nem szabad pinpárt vagy szegmens-hozzárendelést kitalálni.

Következő adatfelvételkor minden hasonló párnál külön rögzítendő:
- a forrás és nyelő pontos azonosítója (CH-szám és/vagy GPIO-szám);
- melyik szegmens(ek) világított(ak), beleértve a halványakat is;
- megjelent-e bármilyen más szegmens vagy AUX jelző;
- az impulzusszélesség és periódus;
- ismétlésszám és az eredmény reprodukálhatósága.

A következő összehasonlítás előtt tisztázni kell, hogy a „6-ról 4-re” és „5-ről 1-re” számozás CH-csatornákat vagy ESP32 GPIO-számokat jelöl-e. Addig a két újonnan említett próba csak minőségi, előzetes megfigyelésként szerepel, nem bizonyított modellkapcsolatként.

A korábbi biztonsági korlát változatlan: árammérés nélkül a további tesztek legfeljebb 200 us impulzusszélességgel történjenek.


## A „6→4” és „5→1” CH-jelölés pontosítása – 2026-12-02

A felhasználó megerősítette, hogy a számok CH-csatornákat jelentenek, nem GPIO-számokat. Ennek megfelelően:
- CH6→CH4 = GPIO20 HIGH → GPIO1 LOW
- CH5→CH1 = GPIO10 HIGH → GPIO6 LOW

A felhasználó szerint a CH6→CH4 ugyanazt a látható eredményt adta, mint a CH5→CH1, és több más kombináció is hasonló eredményt adott. Ez az új visszajelzés ellentmond a korábbi naplóbejegyzésnek, amely szerint a CH5→CH1 próba teljesen sötét volt. A két megfigyelést külön, időrendben kell megőrizni; a korábbi eredményt nem töröljük, de a CH5→CH1 állapotát mostantól ellentmondásosnak / újraellenőrzendőnek tekintjük.

A két párt és a „több más kombinációt” nem vesszük fel automatikusan a KNOWN_PAIRS modellbe. A jelenlegi információból még nem derül ki, hogy pontosan melyik LED vagy LED-kombináció világított, ezért a „ugyanazt csinálta” megfigyelés egyelőre csak a két próba közötti hasonlóságot rögzíti, nem konkrét szegmens-hozzárendelést.

Következő tisztázandó adat: melyik konkrét szegmens(ek) vagy kijelzőelemek világítottak a CH6→CH4 és CH5→CH1 próbánál? A teljes kijelzőképet kell figyelembe venni, a halvány elemekkel együtt. Műszeres árammérés nélkül a további impulzusszélesség legfeljebb 200 us maradjon.


## Több forráscsatorna ugyanazt a D1_g szegmenst gyújtja – 2026-12-02

A felhasználó pontosította a korábban említett hasonló eredményeket: **CH5→CH4, CH6→CH4 és CH7→CH4** mind ugyanazt az elemet, az első nagy számjegy középső vízszintes szegmensét (D1_g) gyújtja meg halványan.

A csatorna/GPIO megfeleltetés:
- CH5 / GPIO10 HIGH → CH4 / GPIO1 LOW: halvány D1_g (korábban már 3/3 ismétléssel megfigyelt, majd nagyobb impulzusszélességnél fényesebb is lett).
- CH6 / GPIO20 HIGH → CH4 / GPIO1 LOW: halvány D1_g (új felhasználói megfigyelés).
- CH7 / GPIO21 HIGH → CH4 / GPIO1 LOW: halvány D1_g (új felhasználói megfigyelés).

Ez azt jelenti, hogy a D1_g megvilágítása a jelenlegi kísérletben nem egyetlen forráscsatornához kötődik: legalább három különböző HIGH forrás mellett ugyanaz a CH4 LOW nyelő és ugyanaz a látható szegmens jelenik meg. Ez fontos bizonyíték arra, hogy az egyszerű, egy LED = egyetlen irányított GPIO-pár modell nem írja le teljesen a fizikai viselkedést. Lehetséges több elektromos út, közös hálózati út vagy a mérési környezet/kapcsolódó áramkörök hatása; ezek közül egyik ok sincs még igazolva.

A CH5→CH4 eredmény korábbi ismételt és fényerő-változtatásos megfigyelései ettől függetlenül megmaradnak. A CH6→CH4 és CH7→CH4 új eredményét még nem tekintjük ismétlésekkel validáltnak. A három párt külön soron kell nyilvántartani, és nem szabad a további forráspárokat automatikusan ugyanilyen viselkedésűnek feltételezni.

A modellben egyelőre nem bővítjük a bizonyított LED-párokat: a több forráscsatorna miatt előbb kontrollált ismétlés szükséges azonos impulzusbeállítással. Minden esetben a teljes kijelzőképet kell figyelni, a halvány elemeket is beleértve. Műszeres árammérés nélkül a további vizsgálat impulzusszélessége legfeljebb 200 us legyen.


## CH4 LOW mellett mind a hat másik csatorna ugyanazt a D1_g szegmenst gyújtja – 2026-12-02

A felhasználó újabb pontosítása szerint a korábban rögzített CH5→CH4, CH6→CH4 és CH7→CH4 megfigyelés mellett **CH1→CH4, CH2→CH4 és CH3→CH4 is ugyanazt a halvány elemet, az első nagy számjegy középső vízszintes szegmensét (D1_g) gyújtja**.

A jelenlegi teljes megfigyelési lista tehát:
- CH1 / GPIO6 HIGH → CH4 / GPIO1 LOW: halvány D1_g
- CH2 / GPIO7 HIGH → CH4 / GPIO1 LOW: halvány D1_g
- CH3 / GPIO0 HIGH → CH4 / GPIO1 LOW: halvány D1_g
- CH5 / GPIO10 HIGH → CH4 / GPIO1 LOW: D1_g (korábban 3/3 ismétléssel is megfigyelt)
- CH6 / GPIO20 HIGH → CH4 / GPIO1 LOW: halvány D1_g
- CH7 / GPIO21 HIGH → CH4 / GPIO1 LOW: halvány D1_g

Vagyis a CH4 LOW nyelő mellett **a CH1, CH2, CH3, CH5, CH6 és CH7 mind ugyanazt a D1_g szegmenst eredményezi**. Ez erősen megkérdőjelezi az egyszerű, kizárólagos egy-LED–egy-irányított-GPIO-pár modellt. A megfigyelés önmagában nem dönti el, hogy a háttérben közös panelhálózat, több áramút, lebegő/Hi-Z állapot, az eredeti vezérlőhöz való csatlakozás vagy más mérési kölcsönhatás áll-e.

**Modellkezelés:** a hat párt most még nem emeljük be hat külön bizonyított D1_g kapcsolatként a KNOWN_PAIRS modellbe. A megfigyelések rögzítése nem azonos a topológia bizonyításával. A következő vizsgálatnál a forráspárokat egyenként, azonos beállításokkal és a teljes kijelzőkép figyelésével kell ellenőrizni; a halvány szegmenseket is fel kell jegyezni.

**Biztonság:** műszeres árammérés és igazolt áramkorlátozás nélkül a további tesztimpulzus legfeljebb 200 us (5% duty, 4 ms periódus mellett) legyen. Az eredeti kontroller kimeneteit a további teszt előtt elektromosan le kell választani, vagy bizonyított Hi-Z állapotba kell hozni, hogy ne hajtsanak egymás ellen és ne torzítsák a mérést.


## Pontosítás: a CH4 nyelővel végzett teljes hatforrásos próba – 2026-12-02

A felhasználó megerősítette, hogy ezt a hat kombinációt ugyanabban a mérési körben, azonos szereposztással vizsgálta: a CH4 minden esetben nyelő (LOW), a másik kiválasztott csatorna pedig forrás (HIGH). Mind a hat kombináció ugyanazt a halvány szegmenst adta:

| Forrás (HIGH) | Nyelő (LOW) | Teljes kijelzőn megfigyelt eredmény |
|---|---|---|
| CH1 | CH4 | D1_g halványan |
| CH2 | CH4 | D1_g halványan |
| CH3 | CH4 | D1_g halványan |
| CH5 | CH4 | D1_g halványan |
| CH6 | CH4 | D1_g halványan |
| CH7 | CH4 | D1_g halványan |

Ez tehát nem hét csatorna forrásként való próbája: **hat különböző forráscsatornát vizsgáltak egyetlen közös, CH4-es nyelővel**. A felhasználó egyértelmű pontosítása szerint mindegyik esetben az első nagy számjegy középső vízszintes szegmense (D1_g) világított halványan.

Az eredmény erősíti, hogy a CH4 nyelővel és a jelenlegi mérési elrendezésben sokféle forráskombináció mellett is megjelenik D1_g. Mivel a fény minden esetben halvány, ebből még nem következik, hogy mind a hat forráscsatorna önálló, teljes értékű meghajtóútja ennek a LED-nek. A közös panelhálózat, parazita/kerülő áramút, Hi-Z viselkedés vagy az eredeti vezérlőhöz való csatlakozás hatása továbbra is lehetséges, de egyik sincs bizonyítva.

A hat megfigyelést rögzítjük, de nem vesszük fel őket automatikusan hat külön, validált LED-párként a `KNOWN_PAIRS` modellbe. A további értelmezésnél a teljes kijelzőképet és a halvány fényeket is figyelembe kell venni. Műszeres árammérés nélkül a további impulzusszélesség legfeljebb 200 us / 5% maradjon; a 400 us / 10% korábbi próba nem bizonyít biztonságos tartós áramot.


## Következő célzott mérés: CH4 mint forrás, a többi csatorna mint nyelő – 2026-12-02

A CH4 LOW nyelővel végzett előző mérési körben CH1, CH2, CH3, CH5, CH6 és CH7 forrás mellett egyaránt ugyanaz a halvány D1_g szegmens jelent meg. A következő logikus ellenőrzés a polaritás megfordítása: **CH4 legyen HIGH forrás, és egyenként a másik hat csatorna legyen LOW nyelő**.

Javasolt sorrend:
- CH4 → CH1
- CH4 → CH2
- CH4 → CH3
- CH4 → CH5
- CH4 → CH6
- CH4 → CH7

Minden próbánál:
- 100 us impulzusszélesség, 4000 us periódus (2,5% duty);
- csak a kiválasztott két vonal legyen aktív, a másik öt Hi-Z;
- minden párt külön indítsunk, az előzőt leállítva;
- a teljes kijelzőképet figyeljük, és a halvány elemeket is jegyezzük fel;
- ha bármilyen rendellenes fény, melegedés vagy más szokatlan jelenség látszik, azonnal állítsuk le.

**Fontos feltétel:** az eredeti STC1000 vezérlő kimenetei legyenek elektromosan leválasztva a tesztelt vonalakról, vagy bizonyítottan ne hajtsák azokat. A jelenlegi firmware kezelőfelülete 400 us-ig enged állítani, de ezt a felső tartományt ne használjuk: műszeres árammérés hiányában a további vizsgálat felső határa 200 us. A javasolt méréshez maradjunk 100 us-on.

A mérés értelmezése:
- Ha mind a hat fordított irány sötét, az a CH4 nyelő irányában megfigyelt jelenség erős polaritásfüggését támogatja, de a halvány fény elektromos okát még nem dönti el.
- Ha egy vagy több fordított irány is világít, rögzíteni kell a pontos teljes kijelzőképet; ez tovább gyengítené az egyszerű, kizárólagos irányított LED-pár modellt.
- Az eredményeket addig nem emeljük be bizonyított `KNOWN_PAIRS` elemként, amíg az ismételhetőség és a teljes kijelzőkép nincs tisztázva.


## CH4 HIGH forrású fordított polaritású mérés eredménye – 2026-12-02

A felhasználó elvégezte a korábban javasolt fordított irányú vizsgálatot: CH4 volt a HIGH forrás, a többi csatorna pedig egyenként LOW nyelő. Az eredmény:

| Forrás (HIGH) | Nyelő (LOW) | Teljes kijelzőn megfigyelt eredmény |
|---|---|---|
| CH4 | CH1 | teljesen sötét |
| CH4 | CH2 | teljesen sötét |
| CH4 | CH3 | halvány D1_c és halvány D3_f |
| CH4 | CH5 | teljesen sötét |
| CH4 | CH6 | teljesen sötét |
| CH4 | CH7 | teljesen sötét |

A CH4→CH3 esetben a felhasználó az első nagy számjegy jobb alsó függőleges szegmensét (D1_c), valamint a harmadik, jobb oldali kis számjegy bal felső függőleges szegmensét (D3_f) látta halványan. A másik öt fordított irány teljesen sötét volt.

**Értelmezés:** a CH4→CH3 irányú halvány kettős felvillanás nem azonos a korábban igazolt CH5→CH3 = D1_c kapcsolattal: itt más a forrás/nyelő irány, és egy második kijelzőelem (D3_f) is megjelenik. Ez arra utal, hogy a panel tényleges viselkedése nem írható le egyszerűen egyetlen LED-hez rendelt, kizárólagos irányított GPIO-párokkal. A halvány D1_c és D3_f megfigyelés egyelőre nem kerül be a bizonyított `KNOWN_PAIRS` modellbe.

A fordított irányú próba öt sötét eredménye összhangban van azzal, hogy a CH4 nyelővel korábban tapasztalt D1_g halvány jelenség polaritásfüggő. A CH4→CH3 kivétel viszont külön, több szegmenst érintő jelenség, amelynek okát a jelenlegi vizuális adatok nem döntik el. A következő elemzésben a teljes három karakteres kijelzőképet kell együtt kezelni, a halvány elemeket is beleértve.

A mérési impulzusszélességet és ismétlésszámot a felhasználó ebben a visszajelzésben nem pontosította; ezért ezekről nem teszünk feltevést. A korábbi biztonsági korlát változatlan: műszeres árammérés nélkül legfeljebb 200 us impulzusszélességgel folytatható a teszt, a 400 us / 10% beállítást nem szabad tartósan használni.


## CH4→CH3 halvány fényének fényerőfüggő megerősítése – 2026-12-02

A felhasználó pontosította a CH4 HIGH → CH3 LOW fordított polaritású mérés eredményét: a korábban észlelt halvány D1_c és D3_f fény **fényerőssége is reagál a meghajtás változtatására**. Ez azt jelenti, hogy a két elem nem pusztán statikus háttérfényként vagy a kijelzőn véletlenül látható derengésként jelent meg; a CH4→CH3 teszt meghajtási feltételei befolyásolják a látható fényerőt.

A felhasználó nem részletezte, hogy pontosan melyik impulzusszélesség-változtatásra, milyen mértékben és külön-külön mennyire reagált a D1_c és D3_f, ezért ezekről nem teszünk számszerű vagy külön szegmensenkénti állítást.

**Értelmezés:** ez erősíti, hogy a CH4→CH3 út ténylegesen elektromosan hat a kijelzőre. A megfigyelt két szegmens együttes megjelenése továbbra sem illeszthető be egy egyszerű, egy irányított GPIO-pár = egy LED modellbe. A D1_c és D3_f kapcsolatot külön, több szegmenst eredményező megfigyelésként tartjuk nyilván; nem vesszük fel egyetlen LED-hozzárendelésként a `KNOWN_PAIRS` modellbe.

A következő vizsgálatnál a CH4→CH3 párt kell elkülönítve kezelni, a teljes kijelzőképet figyelve. Műszeres árammérés hiányában a további tesztimpulzus legfeljebb 200 us legyen; 400 us / 10% duty tartós használata továbbra sem javasolt.


## CH4→CH3: D1_c és D3_f azonos fényerőváltozása – 2026-12-02

A felhasználó újabb pontosítása szerint a CH4 HIGH → CH3 LOW meghajtásnál a két halványan megjelenő elem, D1_c és D3_f **azonosan változtatja a fényerejét** a meghajtás változtatásakor.

Ez a két szegmens fényerőváltozásának együttmozgását jelenti. A megfigyelés összeegyeztethető azzal, hogy ugyanaz az elektromos út vagy meghajtási feltétel közösen befolyásolja őket. Önmagában azonban nem bizonyít közös fizikai LED-et, közös anód-/katódhálózatot vagy konkrét paneltopológiát; ezekhez további elektromos bizonyíték kellene.

A CH4→CH3 ezért továbbra is egyetlen tesztkombinációként, de **két együtt változó kijelzőelem megfigyeléseként** szerepel. Nem bontjuk két külön bizonyított LED-párra, és nem vesszük fel a jelenlegi egy-LED-per-pár `KNOWN_PAIRS` modellbe.

A további elemzésnél fontos megőrizni a teljes kijelzőképet és a két elem együttmozgását. Műszeres árammérés nélkül a további tesztimpulzus legfeljebb 200 us legyen.


### Következő összehasonlító mérés

A CH5→CH3 korábban D1_c-t eredményezett, míg CH4→CH3 D1_c-t és D3_f-et is. Ezt a két forrást kell azonos feltételekkel közvetlenül összehasonlítani:

1. CH5 HIGH → CH3 LOW, 100 us impulzus.
2. CH4 HIGH → CH3 LOW, ugyanúgy 100 us impulzus.
3. Ha a fény túl halvány az értékeléshez, mindkettőt külön-külön 200 us-on is meg lehet ismételni; 200 us fölé ne menjünk.
4. Mindkét esetben a teljes kijelzőt figyeljük, és külön jegyezzük fel D1_c és D3_f jelenlétét/fényerejét.

Ha azonos impulzus mellett a CH5→CH3 csak D1_c-t, a CH4→CH3 pedig továbbra is D1_c + D3_f-et ad, akkor a D3_f megjelenése a CH4 forrás használatához kötött különbségként erősödik meg. Ez még mindig nem bizonyítja a belső áramköri topológiát, de jól elkülöníti a két megfigyelést.


## A már elvégzett CH3-nyelős mérések figyelembevétele és a valóban új kombinációk – 2026-12-02

A felhasználó jelezte, hogy a korábban már elvégzett méréseket nem szabad újra javasolni. A következő adatokat ezért lezártnak és ismertnek tekintjük:
- CH5 HIGH → CH3 LOW: D1_c.
- CH4 HIGH → CH3 LOW: D1_c és D3_f együtt; a két elem fényereje azonosan változik.

Ezeket nem kérjük újramérni.

### Következő, még nem dokumentált CH3-nyelős források

A CH3 LOW nyelő mellett a még nem dokumentált forráscsatornák:
- CH1 HIGH → CH3 LOW
- CH2 HIGH → CH3 LOW
- CH6 HIGH → CH3 LOW
- CH7 HIGH → CH3 LOW

Ezek az új kombinációk azt döntik el, hogy a D1_c megjelenése több forráscsatornánál is előfordul-e, illetve hogy a D3_f együttvilágítása csak a CH4→CH3 esethez kötődik-e. A korábbi CH4-nyelővel végzett méréseket nem ismételjük, mert azok más nyelőirányú vizsgálatok.

A meglévő esp32c3_stc1000_display_test firmware már képes e párok külön-külön történő meghajtására; ehhez nem szükséges új firmware. Beállítás: 100 us impulzus, 4000 us periódus, a kiválasztott forrás HIGH, CH3 LOW nyelő, a többi öt vonal Hi-Z. Műszeres árammérés hiányában legfeljebb 200 us használható. Minden esetben a teljes kijelzőképet kell figyelni, beleértve a halvány elemeket.


## Új visszajelzés a CH3-nyelős méréssorról – 2026-12-02

A felhasználó jelezte, hogy az egyik mostani CH3-nyelős próbánál az első nagy számjegy jobb alsó függőleges szegmense (D1_c) világít, de szerinte ezt a jelenséget már korábban is mértük. Ez összhangban van a már dokumentált CH5 HIGH → CH3 LOW = D1_c eredménnyel, valamint a CH4 HIGH → CH3 LOW esetben megfigyelt D1_c + D3_f kettős jelenséggel.

A mostani visszajelzésből nem derül ki, melyik forráscsatorna (CH1, CH2, CH6 vagy CH7) volt HIGH. Ezért az eredményt egyelőre nem lehet új kombinációhoz rendelni, és nem szabad új mérési tényként vagy modellkapcsolatként rögzíteni. A forráscsatorna pontosítása szükséges; a korábban mért CH5→CH3 és CH4→CH3 kombinációkat nem kell megismételni.


## CH3 LOW mellett a négy további forrás is D1_c-t eredményez – 2026-12-02

A felhasználó pontosította a legutóbbi mérési eredményt: a CH3 LOW nyelő mellett mind a négy korábban még nem dokumentált forráscsatorna ugyanazt az elemet, az első nagy számjegy jobb alsó függőleges szegmensét (D1_c) gyújtja meg:

| Forrás (HIGH) | Nyelő (LOW) | Megfigyelés |
|---|---|---|
| CH1 | CH3 | D1_c |
| CH2 | CH3 | D1_c |
| CH6 | CH3 | D1_c |
| CH7 | CH3 | D1_c |

Ez kiegészíti a korábban ismert CH5 HIGH → CH3 LOW = D1_c eredményt. A CH4 HIGH → CH3 LOW ettől eltérő eset: ott D1_c mellett D3_f is halványan megjelenik, és a két elem fényereje együtt változik.

A jelenlegi felhasználói megfigyelések szerint tehát CH3 LOW mellett CH1, CH2, CH5, CH6 és CH7 forrásból is D1_c látható; CH4 forrásból D1_c + D3_f látható. Ez a forráscsatornától függő, de több különböző forrásnál azonos optikai eredmény nem illik az egyszerű, kizárólagos egy-LED–egy irányított GPIO-pár modellbe. Nem következtetünk ebből még konkrét belső kapcsolásra vagy arra, hogy ezek teljes értékű, azonos áramú LED-meghajtó utak.

A négy új megfigyelést rögzítjük, de a KNOWN_PAIRS modellbe nem vesszük fel őket automatikusan bizonyított, különálló LED-párként. A teljes kijelzőképet és a halvány elemeket továbbra is együtt kell értékelni. Műszeres árammérés nélkül a további tesztimpulzus legfeljebb 200 us legyen.


## Korrekció: CH7→CH3 már szerepelt a korábbi 30-as pártesztben – 2026-12-02

A későbbi CH3-nyelős eredmények újraellenőrzésekor összevetettem azokat a régi, 30 lépéses párteszt dokumentált sorrendjével. A 30-as tesztben a GPIO21 HIGH → GPIO0 LOW kombináció (CH7→CH3) már szerepelt, és az eredménye D1_c volt. Ezért a mostani CH7→CH3 megfigyelés nem új kombináció, hanem a régi eredmény megerősítése.

A CH3 LOW mellett jelenleg dokumentált források:
- CH1→CH3: D1_c (új célzott megfigyelés)
- CH2→CH3: D1_c (új célzott megfigyelés)
- CH5→CH3: D1_c (korábbi célzott fizikai mérés)
- CH6→CH3: D1_c (új célzott megfigyelés)
- CH7→CH3: D1_c (a 30-as pártesztben már szerepelt; most megerősítve)
- CH4→CH3: D1_c + D3_f együtt, a két elem fényereje azonosan változik

Így a CH3-nyelővel kapcsolatos eredmény nem hat új pár felfedezése: a hat forrásból több korábban is ismert volt. A három új célzott megfigyelés CH1, CH2 és CH6 forrásra vonatkozik. A korábbi és új tesztek eltérő mérési körülményeit nem tekintjük automatikusan azonosnak; a régi 30-as tesztben a GPIO10 fix LOW volt, és az eredeti vezérlő jelvezetékei csatlakoztatva maradtak.

## CH3 és CH4 mint közös nyelők: a jelenlegi adatokból levonható óvatos következtetés

Két külön nyelőnél is forráscsatornától függetlenül ugyanaz a kijelzőelem jelent meg:
- CH4 LOW nyelő mellett CH1, CH2, CH3, CH5, CH6 és CH7 HIGH forrásból egyaránt halvány D1_g látszott.
- CH3 LOW nyelő mellett CH1, CH2, CH5, CH6 és CH7 HIGH forrásból D1_c látszott; CH4 HIGH esetén D1_c mellett D3_f is megjelent.

Ez a két megfigyeléscsoport arra utal, hogy a látható eredmény erősen összefügg a kiválasztott LOW nyelőcsatornával, nem csak a forráscsatornával. Ez azonban nem bizonyítja, hogy a CH3 vagy CH4 közvetlenül egyetlen szegmens elektródájára csatlakozik. A célzott tesztfirmware a nem kiválasztott vonalakat Hi-Z-ra állítja, de a korábbi dokumentált méréseknél az eredeti STC1000 vezérlő jelvezetékei csatlakoztatva maradtak; az eredeti vezérlőn vagy a panelen keresztüli kerülő áramút ezért továbbra is lehetséges magyarázat.

A következő elemzési lépés nem újabb találomra kiválasztott GPIO-pár, hanem a régi 30-as párteszt, a 42-es teszt és a célzott hétcsatornás próbák körülményeinek összevetése: melyik mérésnél volt CH5 fix LOW, melyiknél volt Hi-Z, és melyiknél maradt az eredeti vezérlő csatlakoztatva. A különböző mérési környezetek eredményeit nem szabad egyetlen tiszta LED-pár táblába összeolvasztani.

A `KNOWN_PAIRS` modellben a CH1→CH3, CH2→CH3 és CH6→CH3 megfigyeléseket egyelőre nem rögzítjük külön bizonyított párként; a forrásfüggetlen D1_c jelenség inkább külön mérési megfigyelés, amelynek elektromos oka még nem ismert. Műszeres árammérés nélkül a további tesztimpulzus legfeljebb 200 us legyen.


## Elemzési következtetés: CH3 és CH4 nyelőcsatorna-függő optikai mintázata – 2026-12-02 17:20

A célzott, két aktív vonallal végzett mérések eddigi eredményeit nyelőcsatornánként összegezve két markáns mintázat látszik:

| LOW nyelő | HIGH források | Megfigyelt teljes kijelzőkép |
|---|---|---|
| CH3 | CH1, CH2, CH5, CH6, CH7 | D1_c |
| CH3 | CH4 | D1_c + D3_f; a két elem fényereje azonosan változik |
| CH4 | CH1, CH2, CH3, CH5, CH6, CH7 | halvány D1_g |

A CH3-nyelőnél tehát öt különböző forrás mellett ugyanaz a D1_c jelenik meg; a CH4-nyelőnél mind a hat másik forrás mellett ugyanaz a halvány D1_g. A CH4→CH3 eset kivétel: ott D1_c mellett D3_f is megjelenik, és a két elem együtt változtatja a fényerejét.

### Mit támaszt alá ez az összesítés?

1. A célzott mérésekben a látható eredmény erősen együtt jár a LOW nyelőcsatornával: CH3 nyelőhöz D1_c, CH4 nyelőhöz D1_g társul a legtöbb forrás esetén.
2. Ez nem illeszkedik jól az egyszerű, kizárólagos „egy irányított GPIO-pár = egy LED” modellhez, mert ugyanaz a látható elem több különböző HIGH forrással is megjelenik.
3. A CH4→CH3 kettős megfigyelése azt is mutatja, hogy egyetlen meghajtási kombináció több kijelzőelemet befolyásolhat.
4. A halvány D1_g megfigyeléseket nem szabad teljes értékű, azonos áramú LED-meghajtásként kezelni. A fényerő és az ismételhetőség forrásonként nincs minden esetben számszerűen validálva.

### Amit ebből még nem lehet kijelenteni

Nem bizonyított, hogy CH3 közvetlenül D1_c, CH4 pedig közvetlenül D1_g elektródájára csatlakozik. A célzott tesztfirmware a nem kiválasztott ESP32-C3 vonalakat Hi-Z állapotba teszi, de a korábbi dokumentált próbáknál az eredeti STC1000 vezérlő jelvezetékei csatlakoztatva maradtak. Emiatt az eredeti vezérlőn vagy a panelen keresztüli kerülő áramút, illetve a csatlakoztatott áramkör kölcsönhatása továbbra is lehetséges magyarázat. Ezek közül egyik sincs bizonyítva.

### Modellkezelési döntés

- A CH1/CH2/CH6→CH3 és CH1/CH2/CH3/CH5/CH6/CH7→CH4 megfigyeléseket nem emeljük be automatikusan különálló, bizonyított LED-párként a `KNOWN_PAIRS` táblába.
- A CH4→CH3 eredmény egyetlen tesztkombináció marad, két együtt mozgó optikai elemmel; nem bontjuk két külön LED-párra.
- A jelenlegi 22 elemű pármodell feltételes modell marad, a fenti célzott megfigyelések pedig külön optikai megfigyeléscsoportot alkotnak.
- A következő lépés továbbra is a meglévő mérések körülményeinek és a régi páros scanek adatainak összevetése, nem újabb véletlenszerű GPIO-párteszt.

Új aktív teszt előtt az eredeti vezérlő kimeneteit elektromosan le kell választani a vizsgált vonalakról, vagy igazolni kell, hogy nem hajtanak egymás ellen. Műszeres árammérés nélkül a tesztimpulzus legfeljebb 200 us lehet.


## Matematikai szűkítés a hiányzó szegmensekhez – 2026-12-02

Hét GPIO között 42 irányított HIGH→LOW pár lehetséges. A jelenlegi `KNOWN_PAIRS` 22 kapcsolatot tartalmaz, így 20 nem szerepel benne. Ezek közül a GPIO10-et nem érintő tíz irányt a régi 30-as párteszt már vizsgálta, de más címkét vagy eltérő/üres eredményt adott; a GPIO10-et érintő irányokat a 30-as teszt nem fedte le. A 42-es hétcsatornás teszt külön eredményei miatt a modellből kimaradó párok nem minősíthetők automatikusan új, még nem tesztelt kombinációknak.

A négy közös hiányzó szegmens: **D1_d, D2_c, D3_a, D3_g**. Egyik sem szerepel a 30-as célzott párteszt címkéi között, és egyikhez sincs hozzárendelés a jelenlegi 22 elemű modellben. A kombinatorika önmagában nem tudja kiválasztani, melyik nem igazolt pár tartozna hozzájuk. A történeti hullámformákban CH5 végig LOW, ezért a CH5-forrású irányok aktivitása azokból nem számolható ki; a logikai szintek nem bizonyítják a GPIO-k kimeneti irányát sem.

**Döntés:** a `KNOWN_PAIRS` változatlan marad; a négy hiányzó szegmenshez nem rendelünk spekulatív párt. Új fizikai mérés csak az eredeti vezérlő kimeneteinek leválasztása vagy igazolt Hi-Z állapota után jöhet szóba, legfeljebb 200 us impulzusszélességgel műszeres árammérés hiányában.


## Közös összevetés: 42-es párteszt, több-GPIO-s optikai CSV-k és 11 eredeti hullámforma – 2026-12-02

A 42-es firmware tényleges sorrendje a `{6,7,0,1,10,20,21}` GPIO-listán forrásonként hat nyelőt vizsgál; a 42 lépés mind a 42 irányított párt lefedi. Ezért a `KNOWN_PAIRS`-ban nem szereplő 20 irány nem tekinthető automatikusan meg nem mértnek.

A `docs/measurements/2026-12-02_pair_scan_42.csv` 42 sora 32 nem üres címkét (30 egyedi, 2 többes) és 10 explicit `none` eredményt tartalmaz. A 30-as párteszttel közös 30 irányból **25 címke/státusz egyezik pontosan**, öt eltérés:
- GPIO6→GPIO20: D2_e vs D3_e;
- GPIO7→GPIO6: AUX1 vs AUX1;COOL;
- GPIO7→GPIO21: none vs unit_degree;
- GPIO1→GPIO6: D3_dp vs multiple;D3_dp;
- GPIO21→GPIO20: none vs D1_f.

A repó gyökérbeli `stc1000-led-map.csv` fájlja ugyanennek tűnő 42 lépéses exportként 20 nem üres és 22 üres rekordot tartalmaz; a `docs/measurements` 42-es CSV-jétől 24 lépésben eltér. A gyökérbeli üres rekordok nem none-ok. A két export eredetét/verzióját nem sikerült bizonyítani, ezért nem olvasztjuk össze őket.

A négy hiányzó szegmens **D1_d, D2_c, D3_a, D3_g** előfordulása mind az öt optikai mérési CSV-ben nulla: 30-as pár, 42-es pár, 60-as hármas, 210-es négyes és 180-as ötös. A több-LED-es címkéket teljes kijelzőképként kezeltük; a négy szegmens így sem jelenik meg egyetlen rögzített kombinációban sem.

A későbbi célzott tesztek és a 42-es teszt között feltétel-függő eltérés van:
- CH4→CH3: 42-es 21. lépés D3_f; célzott mérés D1_c + D3_f;
- CH5→CH3: 42-es 27. lépés none; célzott mérés D1_c;
- CH5→CH4: 42-es 28. lépés none; célzott mérés D1_g.
A 42-es firmware 1 ms/10 ms meghajtást használt, ezért az eredményeket nem szabad az eltérő beállítású későbbi célzott tesztekkel azonos körülményűnek tekinteni.

A 11 eredeti hullámforma 24 576 mintás, összesen 270 336 soros. CH5 mind a 270 336 mintában LOW; felvételenként 27–36 különböző logikai maszk fordul elő. Gyakori logikai HIGH→LOW együttállások mintaszámai például CH2→CH7: 58 968; CH6→CH7: 58 583; CH4→CH7: 56 077; CH3→CH7: 55 654. Ezek nem kimeneti irány- vagy LED-aktiválási bizonyítékok: a CSV-k nem tartalmazzák a GPIO irányát, Hi-Z állapotát vagy optikai címkéket. CH5 soha nem HIGH, ezért CH5-forrású együttállás egyáltalán nem látható bennük.

**Következtetés:** a négy hiányzó szegmenshez nincs ismétlődő optikai bizonyíték, és a logikai analizátoros hullámformákból sem lehet hozzájuk párt választani. A `KNOWN_PAIRS` változatlan marad. A 42-es scan mind a 42 párt kipróbálta, ezért a következő adatmunka az eltérő 42-es exportok eredetének tisztázása, nem újabb „nem tesztelt” irányok keresése. Új fizikai teszt csak az eredeti vezérlő kimeneteinek leválasztása vagy igazolt Hi-Z állapota után jöhet szóba; árammérés nélkül legfeljebb 200 us impulzusszélességgel.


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


## Munkairány-korrekció: a kijelző elektromos leolvasásának visszafejtése (2026-12-02)

A jelenlegi munka nem jutott el az eredeti STC1000 kijelzővezérlési protokolljának visszafejtéséig. A mesterséges GPIO-pár meghajtások azt mutatják meg, hogy bizonyos tesztfeltételek mellett milyen optikai reakciót vált ki egy-egy pin-kombináció; ez nem azonos az eredeti vezérlő tényleges meghajtási állapotainak dekódolásával.

### Miért akadtunk el?
- A 30/42 páros és a több-GPIO-s scanek optikai címkéi nem adnak stabil, egyértelmű pin→LED leképezést.
- A későbbi CH3/CH4 nyelőtesztekben a fényjelenség nagyrészt a nyelőcsatornához kötődött, nem a forráshoz; ezért ezekből nem szabad közvetlen LED-pár topológiát építeni.
- Az eredeti logikai analizátoros felvételek hét digitális szintet tartalmaznak, de nem különböztetik meg az aktív LOW meghajtást a Hi-Z állapottól, és nem mérik a kimeneti áramot.
- A korábbi hullámforma-elemzés maszk-együttállásokat és fázisprofilokat azonosított, de ezekből önmagukban nem állapítható meg a kijelző meghajtási protokollja vagy a tényleges LED-áramút.

### Új cél – vissza a passzív eredeti jelrögzítéshez

A következő elemzési körben a mesterséges LED-gyújtási eredményeket nem használjuk elsődleges dekóderként. Az elsődleges adat az eredeti STC1000 működése közben rögzített hétcsatornás jelalak. A cél:

1. A hét jel időbeli állapotváltásainak és ismétlődő kereteinek meghatározása, nem csupán az egyidejű HIGH bitek számlálása.
2. A stabilan ismétlődő időrés-/fázisszerkezet feltárása minden elérhető felvételben.
3. Az egyes csatornák közötti átmenetek sorrendjének és együttmozgásának elemzése, különösen a CH5 folyamatos LOW állapotának és a CH7/CH6 szerepének vizsgálata.
4. A hőmérséklet vagy kijelzett érték változásával együtt változó jelalakrészek elkülönítése a kijelző állandó elemeitől.
5. A következtetések szétválasztása: mi közvetlenül látható a digitális felvételen, mi csak hipotézis, és mihez kell analóg feszültség-/árammérés.

### Korlát és következő döntési pont

A meglévő digitális felvételekből továbbra is lehet időzítési/protokollmintázatot keresni, de a Hi-Z és az aktív LOW megkülönböztetéséhez a digitális analizátor önmagában nem elegendő. Ha a következő passzív hullámforma-elemzés sem mutat olyan ismétlődő időrésstruktúrát, amely a kijelzett értékekhez köthető, akkor új mérési adat kell: legalább analóg feszültségmérés nagy impedanciájú szondával, illetve biztonságos körülmények között árammérés. Nem folytatjuk a véletlenszerű GPIO-pár kombinációk gyűjtését pusztán azért, hogy újabb LED-címkéket adjunk a táblázathoz.

**Projektirány-döntés:** a cél mostantól az eredeti vezérlő passzív, időbeli jelalakjának visszafejtése. A GPIO-pár optikai tesztek másodlagos, kiegészítő bizonyítékok maradnak. A `KNOWN_PAIRS` változatlan.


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


## 2026-12-03 – 32-slot dekóder végrehajtási audit (repo állapot)

A 32 slotos dekóder javításának és LOCO-validálásának indításakor ellenőriztem az `analysis/phase-diff-diagnostics` ág tényleges tartalmát.

- Az ágon jelenleg 12 címkézett `stc1000_capture_*.csv` fájl van (a dokumentum korábbi része 11-et sorolt; az újabb fájlok között szerepel a 21.4 és 35.4). A „27 capture” készlet nem található ezen az ágon.
- A commitolt `stc1000_decoder.py` 80 fázisrekeszes, hullámforma-profil összehasonlító prototípus; nem a beszélgetésben említett 32 slotos, `SLOT_SEG`/`SLOT_ALWAYS` táblás program.
- A 32 slotos forráskód és a hozzá tartozó slot-/LED-hozzárendelési táblák nem szerepelnek a repó fájllistájában, ezért a frame-index, rotációs margó, slotmaszk-statisztika és leave-one-capture-out (LOCO) eredmények nem számolhatók újra a tényleges modell alapján.

**Következtetés:** nem állítok elő kitalált LOCO-eredményt és nem helyettesítem a hiányzó 32 slotos modellt egy másik dekóderrel. A tényleges javításhoz a 32 slotos scriptet (a táblákkal együtt) fel kell tenni a repóba vagy ide be kell illeszteni. Amint a forrás rendelkezésre áll, a validációt a ténylegesen elérhető capture-eken futtatom, és a hiányzó felvételeket külön jelzem.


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
