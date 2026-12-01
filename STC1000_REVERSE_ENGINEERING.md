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
