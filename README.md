# STC1000 kijelző-visszafejtés

A repó az STC1000 hét kijelzővezetékéről készült logikai analizátoros CSV-dumpokat és azok elemzőeszközét tartalmazza. Jelenleg 25 címkézett felvétel van benne, beleértve a négy teljes hosszúságú V3 mintavételű felvételt.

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

## Fontos korlát

Az STC-1000 kijelzőjén nem kizárólag hőmérséklet szerepel: a Cool, Heat és Set állapotjelzők, az F1–F4 beállítási képernyők, valamint hibakódok is megjelenhetnek. Ezeket külön képernyőállapotként kell kezelni; részletek a visszafejtési jegyzetekben.

Ez jelenleg jelanalizáló és referencia-illesztő prototípus, nem teljes számjegydekóder. A CSV-k csak a vezetékek logikai szintjét tartalmazzák, a kontroller I/O-lábainak irányát és Hi-Z állapotát nem. Ezért a Charlieplexelés még hipotézis, és a program még nem garantálja az új felvételekből a hőmérséklet pontos kiolvasását.

A mérési eredményeket, a ciklusidőket és a következő szükséges lépéseket a [STC1000 visszafejtési jegyzetek](STC1000_REVERSE_ENGINEERING.md) dokumentálják.

## ESP32-C3 rögzítőprogram

Az új Arduino sketch itt található: [esp32c3_stc1000_recorder.ino](esp32c3_stc1000_recorder/esp32c3_stc1000_recorder.ino). ESP32-C3 SuperMini laphoz, **Arduino-ESP32 3.x** core-hoz készült; a GitHub Actions Arduino-ESP32 3.3.1 core-ral is ellenőrzi.

A feltöltés előtt a sketch elején állítsd be a saját Wi-Fi SSID-t és jelszót. Ha ezek nincsenek beállítva, vagy a router nem érhető el, a készülék a külön megadott tartalék hozzáférési pontot indítja el. A tartalék AP jelszavát is cseréld le.

### Módosítások a korábbi rögzítőhöz képest

- A mintavételt a GPTimer hardveres időzítő indítja; az alapérték 25 µs, és a `SAMPLE_INTERVAL_US` 50 µs-ra állítható.
- A rögzítés időtartama automatikusan állandó, kb. 1 228 800 µs: 25 µs esetén 49 152 minta, 50 µs esetén 24 576 minta készül. Így a két mintavételi mód ugyanannyi kijelzőciklust fed le.
- A hét bemenet egyetlen GPIO-bemeneti regiszterolvasásból készül, így ugyanahhoz a pillanathoz tartoznak.
- Az ISR minden minta tényleges időközét méri az `esp_timer_get_time()` órával. A memóriaigény csökkentésére a program 16 bites mintaközöket tárol, majd azokat a CSV `Time_us` oszlopának előállításakor visszaösszegzi.
- A weboldal dinamikusan jelzi a célmintaszámot, a mért mintaköz minimumát, átlagát és maximumát, valamint a beállított mintaközhöz képesti ±5 µs tűrésen kívüli intervallumok számát.
- A mintaköz 16 biten felüli kimaradása külön számlálót kap; ez megakadályozza, hogy egy nagy késés észrevétlenül hibás időbélyegként jelenjen meg.
- A diagram és a CSV a visszaépített, tényleges időbélyegeket használja; a letöltött CSV továbbra is kompatibilis a Python elemzőprogrammal.
- A mintavételi megszakítás nem végez hálózati műveletet, szövegformázást vagy dinamikus memóriafoglalást.

**Mérési korlát:** a GPTimer pontos periódikus megszakítást állít elő, de a GPIO-leolvasás továbbra is egy szoftveres ISR-ben történik. Ha a CPU éppen hosszabb, megszakítást tiltó szakaszban van, a tényleges leolvasás késhet; ezt az új időbélyegek kimutatják, de nem állítják vissza az elmulasztott pillanat GPIO-állapotát. A nagyon pontos, jittermentes felvételhez később DMA/perifériás mintavétel vagy külső logikai analizátor lehet a következő lépés.

A GPTimer az Espressif dokumentációja szerint hardveres periódikus riasztást és ISR callbacket biztosít; az `esp_timer_get_time()` ISR-ből is hívható, mikroszekundumos időalappal. Lásd az [ESP32-C3 GPTimer leírását](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/timer.html) és az [ESP Timer időbélyegzési dokumentációját](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/system/esp_timer.html).


A repó két új ESP32-C3 mérését is tartalmazza (19,5 °C és 19,7 °C). Ezek közvetlen összehasonlítása különösen fontos: a 0,2 °C különbség mellett a CH4, CH6 és CH7 aktivitása jelentősen változik. A pontos értelmezéshez a Cool/Heat/Set jelzők állapotát is fel kell jegyezni; részletek a visszafejtési jegyzetekben.


A két felvétel teljes, 128 állapotból álló fáziseloszlásának és a 40/80/160/320 rekeszes érzékenységnek a vizsgálata:

```bash
python stc1000_profile_diagnostics.py --compare stc1000_capture_19_5.csv stc1000_capture_19_7.csv
```


Új 19,4–20,0 °C-os felvételek, valamint 25 µs-os mintavételi sorozat is bekerült. A részletes keresztösszehasonlítást, jitter-elemzést és a képernyőállapotokra vonatkozó hipotéziseket a visszafejtési jegyzetek tartalmazzák.


A V3-as 25 µs-os felvételek teljes rangsorolása és a teljes 128 állapotú fáziseloszlás összehasonlítása:

```bash
python stc1000_capture_report.py stc1000_capture_23_3_v3recorder.csv
```

A riport minden többi CSV-vel összeveti a felvételt, külön rangsorolva a móduszprofil és a teljes állapoteloszlás szerinti egyezést.
