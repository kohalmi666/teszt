# Munkajegyzet – STC1000 recorder

## Hatókör és kötelező munkaszabály
- Kizárólag a kohalmi666/teszt repository main ágát használd.
- Más branch-et, forkot vagy másik repositoryt ne vizsgálj és ne használj alapul.
- A recorder elsődleges forrása: esp32c3_stc1000_recorder/esp32c3_stc1000_recorder.ino.
- A korábbi alapfelvételek COOL módban, folyamatos COOL LED mellett készültek; a 2026-12-01/02-i kontrollpárok már külön ON és BLINK állapotot is tartalmaznak. Ne általánosítsd az ON állapotot minden felvételre.

## CSV-séma
A CSV első oszlopai változatlanul:
Sample,Time_us,CH1,CH2,CH3,CH4,CH5,CH6,CH7.

A meglévő Python elemzők kompatibilitásának megőrzése érdekében a metadata oszlopok ezek után következnek. A metadata értékek minden adatsorban ismétlődnek, így egy sor önmagában is összekapcsolható a mérési körülményekkel.

Metadata mezők:
- UTC mérési időpont
- kijelzett és beállított hőmérséklet
- üzemmód
- COOL, HEAT és SET LED állapot
- kompresszor állapota
- környezeti hőmérséklet
- szabad szöveges megjegyzés
- mintaköz és időzítési statisztikák

A COOL LED és a többi LED állapota lehet ON/OFF/BLINK/UNKNOWN; az ismeretlen állapotot nem szabad automatikusan OFF-nak értelmezni.

## Rögzítő műszaki alapértékek
- ESP32-C3 SuperMini, Arduino-ESP32 core 3.x.
- GPIO mapping: CH1..CH7 = GPIO 6, 7, 0, 1, 10, 20, 21.
- Alap mintaköz: 25 µs.
- Rögzítési idő: 1 228 800 µs.
- A hét csatorna egyetlen GPIO bemeneti regiszterolvasásból készül.
- A GPIO mintavétel ISR-ben történik; ez nem hardveres DMA mintavétel, ezért a tényleges időbélyegek jittert mutathatnak.
- Wi-Fi hitelesítő adatot soha ne írj be commitolt forrásba; placeholder maradjon.

## Következő módosításoknál
- A webes UI, /capture, /status, /data útvonalak és a meglévő CSV alapmezők maradjanak meg, hacsak a felhasználó mást nem kér.
- A CSV metadata mezőinek sorrendjét és nevét dokumentáld, ha változik.
- Ne állítsd, hogy a digitális logikai mintavétel megmutatja a külső eszköz pinirányát vagy Hi-Z állapotát.
- A kódváltozás után ellenőrizd a fordíthatóságot és az elemzők CSV-kompatibilitását, ha a környezet ezt lehetővé teszi.


## Cool LED ON/BLINK kontrollpárok – állapot 2026-12-02

A korábbi alapmérések COOL módban, folyamatos COOL LED mellett készültek, de ez már nem általánosítható minden felvételre: két címkézett ON/BLINK pár áll rendelkezésre.

- Történeti pár a main előzményében, a2e28c2: stc1000_capture (10).csv (35,4 °C, COOL_LED=ON, 2026-12-01T20:24:39.957Z) és stc1000_capture (15).csv (35,4 °C, COOL_LED=BLINK, 2026-12-01T20:23:11.767Z). Mindkettő 49 152 minta, 25 µs medián mintaköz, kb. 1,229 s időtartam. A két CSV a jelenlegi main-fából később törlésre került, de a main történetében az a2e28c2 commitból visszaolvasható.
- Jelenlegi main pár: stc1000_capture_35_6.csv (35,6 °C, ON, 2026-12-02T05:19:58.589Z) és stc1000_capture_35_6_v2.csv (35,6 °C, BLINK, 2026-12-02T05:20:44.612Z). Mindkettő 49 152 minta, 25 µs medián mintaköz, kb. 1,229 s időtartam.
- Mindkét párban a pontos 0x22 maszk (CH2+CH6 magas) kb. 100 µs szélességű impulzusai ON alatt kb. 4 ms-onként ismétlődnek. BLINK alatt 252,7–256,9 ms-os hosszú szünetek láthatók. Ez csak jelölt korreláció: a logger nem tárolja a GPIO-kimeneti irányt vagy a Hi-Z állapotot.
- A 35,6-os pár 80 rekeszes móduszprofilja 99,73% bit-hasonlóságot, 99,05% pontos móduszegyezést és egyetlen eltérő rekeszt ad (0x22 → 0x00). A 35,4-es történeti pár 97,27% / 90,48%, tíz eltérő móduszrekesszel; ott nem állítható, hogy a teljes hullámforma-különbség kizárólag a Cool LED villogása.
- A 35,4-es CSV-k mellett lévő 14:21 és 14:46 nevű fotók 21,1 és 21,4 értéket mutatnak, nem 35,4-et, és időben sem illeszkednek a 20:23Z/20:24Z CSV-időkhöz. A jelenlegi main 07:39-es fotója sem szinkron a 06:19–06:20 helyi idejű 35,6-os felvételekkel. Egyik képpárt sem használjuk a Cool LED állapotának igazolására.

A részletes számok és a 40/80/160/320 rekeszes összehasonlítás a COOL_LED_ANALYSIS.md és a STC1000_REVERSE_ENGINEERING.md fájlban szerepel. Ismeretlen LED-állapot továbbra sem értelmezhető OFF-ként.


## Utolsó main-ellenőrzés – 2026-12-02

Az elemzés és a dokumentációs commitok utáni friss faellenőrzéskor a main HEAD: cc60f41535520d650761594090aafd0c5a5cd0cf. Új mérési CSV nem került be: a gyökérben továbbra is a két 35,6 °C-os ON/BLINK capture van; a stc1000-led-map.csv a mapper exportja, nem recorder-felvétel. A gyökérben lévő egyetlen újabb fotó, 20261202_073903.jpg, nem időben párosítható a 06:19–06:20 helyi idejű capture-párral. A main azóta történt módosításai nem adtak új recorder-mérési fájlt; a következő elemzési körben a friss main tree-t kell újra ellenőrizni.


## Main ág újraellenőrzése – 2026-12-03

Friss main HEAD az audit során: `d7cc5e6713b044fc255c5e7a05294e0b318be72e`. Az előző jegyzetben rögzített HEAD (`cc60f41535520d650761594090aafd0c5a5cd0cf`) után 2026-12-02-i mapper-annotációs fájlok és részletes elemzési dokumentum kerültek a main-re. **Új nyers recorder capture CSV nincs**; a fő waveform referencia továbbra is a `stc1000_capture_35_6.csv` és `stc1000_capture_35_6_v2.csv`.

Új mapper CSV-k: `docs/measurements/2026-12-02_pair_scan_30.csv`, `pair_scan_42.csv`, `triple_scan_60.csv`, `four_gpio_210.csv`, `five_gpio_180.csv`, valamint `measurements/2026-12-02_targeted_pair_isolation_30.csv`. Ezek címkézési exportok, nem recorder-fájlok: nincs bennük a `Sample, Time_us, CH1..CH7` mintasorozat. Ezért a recorder jitter-, scan-ciklus-, csatornakitöltés- és fázisprofil-elemzéseket nem szabad rájuk alkalmazni.

A 42-es annotációban 32 címkézett és 10 explicit `none` sor van; a 60 lépéses triple scan 54 pozitív/6 explicit `none`; a 210 lépéses négy-GPIO export 204 nem üres/6 üres; a 180 lépéses öt-GPIO export 178 nem üres/2 üres. Az üres mező nem `none`. A mapper `updated_at` mentési idő, nem garantált megfigyelési timestamp.

A jelenlegi egyetlen main-fotó `20261202_073903.jpg`; a dokumentált 35,6-os ON/BLINK capture időpontjaihoz nem szinkron, és az új mapper exportokhoz sem találtam igazolt páros fotót. Cool LED állapotát új képpel nem validáltuk.

A main-en tárolt új D3-fázisjelentés 11 waveformot az `analysis/phase-diff-diagnostics` ágról idéz; ezek a fájlok nincsenek a main tree-ben. A main-only munkaszabály miatt azokat nem használtam újra. Ezt a reprodukálhatósági korlátot a fő reverse-engineering jegyzet is rögzíti.
