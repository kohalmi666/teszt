# STC1000 kijelző-visszafejtés

A repó az STC1000 hét kijelzővezetékéről készült logikai analizátoros CSV-dumpokat és azok elemzőeszközét tartalmazza. Jelenleg 11 címkézett felvétel van benne.

## Eszköz

A stc1000_decoder.py Python 3.10+ verzióval, külső csomagok nélkül fut. Elemzi a hét csatorna állapotait, becsüli az ismétlődő kijelzőciklust, majd az ismert hőmérsékletű felvételekhez hasonlítja a hullámformát.

```bash
python stc1000_decoder.py stc1000_capture_22_2.csv
```

Azonos egész hőmérsékletű referenciamérések teljes páronkénti összehasonlítása:

```bash
python stc1000_pairwise.py --calibration-dir .
```

A riport a tizedesjegy 7-szegmenses Hamming-távolságát és a súlyozott vezetéktávolságot is kiírja; a 12 meglévő, azonos egész hőmérsékletű párra számolt Pearson-értéket a standard error streamen összegzi.

Minden hőmérsékletcímkéjű mérés összehasonlítása:

```bash
python stc1000_pairwise.py --calibration-dir . --all
```

Leave-one-out referenciaellenőrzés (egy-egy felvétel kihagyásával):

```bash
python stc1000_validate.py --calibration-dir .
```

A páronkénti eszköz CSV-t ír a standard kimenetre; fájlba irányítható például a `> pairwise.csv` átirányítással.

A regressziós tesztek futtatása:

```bash
python -m unittest discover -s tests -v
```

Új mérés összehasonlítása a repóban lévő kalibrációs felvételekkel:

```bash
python stc1000_decoder.py uj_felvetel.csv --calibration-dir .
```

Ket meres fazisprofiljanak kozvetlen osszehasonlitasa:

```bash
python stc1000_decoder.py stc1000_capture_21_8.csv --compare stc1000_capture_21_9.csv --no-match
```

## Fontos korlát

Ez jelenleg jelanalizáló és referencia-illesztő prototípus, nem teljes számjegydekóder. A CSV-k csak a vezetékek logikai szintjét tartalmazzák, a kontroller I/O-lábainak irányát és Hi-Z állapotát nem. Ezért a Charlieplexelés még hipotézis, és a program még nem garantálja az új felvételekből a hőmérséklet pontos kiolvasását.

A mérési eredményeket, a ciklusidőket és a következő szükséges lépéseket a [STC1000 visszafejtési jegyzetek](STC1000_REVERSE_ENGINEERING.md) dokumentálják.
