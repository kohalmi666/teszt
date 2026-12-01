# STC1000 kijelzo-visszafejtes

A repo az STC1000 het kijelzovezeterol keszult logikai analizatoros CSV-dumpokat es azok elemzoeszkozet tartalmazza.

## Eszkoz

A stc1000_decoder.py Python 3-mal, kulso csomagok nelkul fut. Elemzi a het csatorna allapotait, becsuli az ismetlodo kijelzociklust, majd az ismert homersekletu felvetelekhez hasonlitja a hullamformat.

```bash
python stc1000_decoder.py stc1000_capture_22_2.csv
```

Uj meres osszehasonlitasa a repoban levo kalibracios felvetelekhez:

```bash
python stc1000_decoder.py uj_felvetel.csv --calibration-dir .
```

## Fontos korlat

Ez jelenleg jelanalizalo es referencia-illeszto prototipus, nem teljes szamjegdekoder. A CSV-k csak a vezetékek logikai szintjet tartalmazzak, a kontroller I/O-labainak iranyat es Hi-Z allapotat nem. Ezert a Charlieplexeles meg hipotézis, es a program meg nem garantalja az uj felvetelekbol a homerseklet pontos kiolvasasat.

A meresi eredmenyeket, a ciklusidoket es a kovetkezo szukseges lepeseket a [STC1000 visszafejtesi jegyzetek](STC1000_REVERSE_ENGINEERING.md) dokumentaljak.
