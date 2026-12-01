# STC1000 kijelző-visszafejtés

A repó az STC1000 hét kijelzővezetékéről készült logikai analizátoros CSV-dumpokat és azok elemzőeszközét tartalmazza. Jelenleg 11 címkézett felvétel van benne.

## Eszköz

A stc1000_decoder.py Python 3.10+ verzióval, külső csomagok nélkül fut. Elemzi a hét csatorna állapotait, becsüli az ismétlődő kijelzőciklust, majd az ismert hőmérsékletű felvételekhez hasonlítja a hullámformát.

```bash
python stc1000_decoder.py stc1000_capture_22_2.csv
```

Új mérés összehasonlítása a repóban lévő kalibrációs felvételekkel:

```bash
python stc1000_decoder.py uj_felvetel.csv --calibration-dir .
```

Ket meres fazisprofiljanak kozvetlen osszehasonlitasa:

```bash
python stc1000_decoder.py stc1000_capture_21_8.csv --compare stc1000_capture_21_9.csv --no-match
```

Tíz új, 21,4 °C-os ismétlődő felvétel ZIP-elemzése:

```bash
python stc1000_repeatability.py Downloads.zip --include-substring "stc1000_capture (" --reference stc1000_capture_21_4.csv
```

A program a tíz számozott CSV-t fázisprofil szerint csoportosítja, kitöltési tényezőt és ciklusidőt mér, továbbá összehasonlítja a korábbi 21,4 °C-os referenciával. A ZIP-ben szereplő külön `stc1000_capture_0_0.csv` fájlt a tíz ismétlésből kizárja a megadott szűrő.

A három eltérő (2), (3), (7) felvétel mélyebb vizsgálata:

```bash
python stc1000_profile_diagnostics.py Downloads.zip --reference stc1000_capture_21_4.csv
```

Ez minden körkörös fáziseltolást megvizsgál, jelzi az egyformán jó illesztéseket, összeveti a teljes 128 lehetséges 7 bites állapot fázisonkénti eloszlását, és 40/80/160/320 rekeszes felbontásban is ellenőrzi a profil stabilitását. A teljes eloszlás hasonlósága a súlyozott teljes variációs távolság (TVD) komplementere; nem azonos a móduszprofil bit-hasonlóságával.

## Fontos korlát

Ez jelenleg jelanalizáló és referencia-illesztő prototípus, nem teljes számjegydekóder. A CSV-k csak a vezetékek logikai szintjét tartalmazzák, a kontroller I/O-lábainak irányát és Hi-Z állapotát nem. Ezért a Charlieplexelés még hipotézis, és a program még nem garantálja az új felvételekből a hőmérséklet pontos kiolvasását.

A mérési eredményeket, a ciklusidőket és a következő szükséges lépéseket a [STC1000 visszafejtési jegyzetek](STC1000_REVERSE_ENGINEERING.md) dokumentálják.
