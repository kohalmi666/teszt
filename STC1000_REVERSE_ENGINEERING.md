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

 
## Korrekció és mélyebb vizsgálat a 21,4 °C-os ismétlésekhez

A korábbi „két pontos csoport” megállapítás kizárólag a 80 rekeszes, fázisonkénti leggyakoribb (módusz) állapotot hasonlította össze. Ez hasznos első jelzés volt, de önmagában túl erős következtetés lenne belőle két külön kijelzőállapotra következtetni. A mostani diagnosztika minden körkörös fáziseltolást megvizsgál, a teljes 128 lehetséges 7 bites maszk fázisonkénti eloszlását is összehasonlítja, és 40/80/160/320 rekeszes felbontásban megismétli az illesztést.

### Nyers ismétlések azonossága

- A (2) és (3) felvétel 24 576 elemű, hétcsatornás maszksorozata bájtról bájtra azonos. A maszksorozat SHA-256 ujjlenyomatának első 16 hexadecimális karaktere mindkettőnél: f3b2b787f37775e6. Ezek ezért nem tekinthetők két független jelalak-megfigyelésnek.
- A (7) felvétel maszksorozata eltér (ujjlenyomat-prefix: 0c2ce84395337d48), de a 80 rekeszes móduszprofilja a (2)-vel egy körkörös eltolás után pontosan egyezik.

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

A külön stc1000_capture_0_0.csv ZIP-tag ettől is lényegesen eltér: a 21,4 °C-os referenciához 59,029%-os teljes eloszlás-hasonlóságot adott. Ezt külön mérésként kell kezelni; a fájlnév önmagában nem igazolja a tényleges kijelzett hőmérsékletet.

### Reprodukálhatóság

A diagnosztikai program és a teljes ellenőrző munkafolyamat sikeresen lefutott: Python 3.11 fordítás, **13 egységteszt**, ZIP-elemzés, a többfelbontású profilvizsgálat és a korábbi referencia-összehasonlítások mind sikeresek. GitHub Actions futás: https://github.com/kohalmi666/teszt/actions/runs/46712752714

A jelenlegi következtetés: a (2) és (3) maszksorozata azonos, a (7) ugyanazt a domináns 80/320 rekeszes ciklusmintát adja, de eloszlásszinten maradnak eltérések. A három felvételt ezért nem szabad bizonyíték nélkül „másik hőmérsékletként” vagy külön fizikai LED-szegmensmintaként címkézni.
