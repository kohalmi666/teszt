# STC-1000 kijelző – projektösszefoglaló

## Cél

Az STC-1000 termosztát hét kijelzővezetékének (CH1–CH7) logikai jeleiből szeretnénk megérteni a multiplexelt kijelző működését, majd később külön dekódolni a számjegyeket és a kijelző állapotjelzőit.

A repó korábbi mérési mintái eltávolításra kerültek a `main` ágról. Az új mérési sorozatot a jelen dokumentum alapján, tiszta és egységes protokoll szerint kell felvenni.

## Ami a jelenlegi elemzésekből biztos

- A felvételek hét digitális csatorna logikai állapotát rögzítik; a CSV formátum oszlopai: `Sample`, `Time_us`, `CH1` … `CH7`.
- A korábbi rögzítések tipikusan 24 576 mintát tartalmaztak, 50 µs körüli mintaközzel és kb. 1,229 s időtartammal. A V3 rögzítő 49 152 mintát készít 25 µs körüli mintaközzel, hasonló teljes időtartam mellett.
- A jelben stabil, ismétlődő kijelzőciklus figyelhető meg, körülbelül 4,011 ms (kb. 249,3 Hz). A felvétel kezdőfázisa eltérhet, ezért az összehasonlításhoz ciklusfázis szerinti hajtogatás és körkörös fáziseltolás szükséges.
- A CH5 a korábban vizsgált felvételekben végig alacsony volt. Ez önmagában nem bizonyítja, hogy a fizikai vezeték nincs bekötve vagy nem használatos.
- A csatornák időbeli sorrendje és fázishelyes állapota fontosabb, mint a csatornánkénti magas szintű kitöltési tényező önmagában.
- A jelenlegi feldolgozás jelanalízis és ismert felvételek hullámforma-összehasonlítása. A hasonlósági pontszám nem hőmérséklet-dekódolás, és nem azonosítja biztosan a fizikai LED-szegmenst.
- A kijelző nem csak hőmérsékletet mutathat: a Cool, Heat és Set jelzők, az F1–F4 paraméterképernyők, valamint hibajelzések is külön képernyőállapotot alkothatnak.
- A Charlieplexelés lehetséges magyarázat, de a CSV-k csak logikai szinteket tartalmaznak. A GPIO-kimeneti/bemeneti iránya és a Hi-Z állapot nincs rögzítve, ezért a Charlieplexelés jelenleg nem bizonyított.

## Eszközök

Python 3.10+ szükséges. A Python elemzőprogramok külső csomag nélkül futnak.

- `stc1000_decoder.py` – CSV beolvasása, ciklus becslése, fázisprofil készítése és referencia-összehasonlítása.
- `stc1000_profile_diagnostics.py` – fázisprofil- és állapoteloszlás-diagnosztika.
- `stc1000_capture_report.py` – egy felvétel rangsorolása a referenciafelvételekhez képest.
- `stc1000_repeatability.py` – több CSV ismételhetőségi elemzése ZIP-archívumból; az archívumot nem bontja ki a fájlrendszerbe.
- `esp32c3_stc1000_recorder/esp32c3_stc1000_recorder.ino` – ESP32-C3 rögzítőprogram.
- `tests/` – az elemző eszközök automatizált tesztjei.

Példa parancsok:

```bash
python stc1000_decoder.py uj_felvetel.csv --no-match
python stc1000_decoder.py uj_felvetel.csv --calibration-dir ./references
python stc1000_profile_diagnostics.py --compare meres_a.csv meres_b.csv
python stc1000_capture_report.py uj_felvetel.csv
python stc1000_repeatability.py meresek.zip
```

A referenciaillesztéshez megadott könyvtárban `stc1000_capture_*.csv` nevű CSV-ket keres a program.

## Rögzítő

Az ESP32-C3 sketch Arduino-ESP32 3.x core-hoz készült. A GPTimer hardveres periódikus riasztást ad; a hét GPIO állapotát a megszakításkezelő egyidejűleg olvassa. A rögzítő tényleges időbélyegeket tárol, így a mintavételi eltérések/jitter kimutathatók.

A GPIO-olvasás továbbra is szoftveres ISR-ben történik. Egy késői megszakítás időben későbbi állapotot olvashat, és az időbélyeg nem tudja visszaállítani az elmulasztott pillanat állapotát. Nagy pontosságú, jittermentes rögzítéshez később perifériás/DMA-alapú mintavétel vagy külső logikai analizátor lehet szükséges.

## Új minták felvételi protokollja

Minden új CSV-hez rögzítsük külön:

1. a kijelzőn látható teljes értéket és a °C jelzést;
2. Cool, Heat és Set állapotát (ki/be/villog);
3. képernyőállapotot: normál mérés, F1/F2 gyors lekérdezés, F1–F4 menü vagy egyéb;
4. a mintavételi periódust, a rögzítő verzióját és a tényleges mintaszámot;
5. a mérés sorszámát és a vele időben párosítható előlapfotót.

Az összehasonlítható ismétlésekhez azonos kijelzett értéket és azonos működési állapotot legalább háromszor rögzítsünk. A fájlnév ne legyen az egyetlen címke: a méréshez tartozó metaadatot is őrizzük meg.

## Következő lépések

1. Új, címkézett mérési sorozat felvétele az egységes protokoll szerint.
2. A hét MCU-láb irányának és Hi-Z állapotának rögzítése, ha ez biztonságosan és műszakilag lehetséges.
3. A fázisprofilok és az előlapfotók szinkron párosítása.
4. A kijelzőszegmensek és státuszjelzők kísérleti azonosítása.
5. Csak a fenti lépések után külön számjegy- és állapotdekóder kialakítása.

## Kijelzőszegmensek azonosításának állapota – 2026-12-02

- **Biztosan fizikai LED-szegmenshez rendelt CH-kombináció: 0.**
- A Library-ben található `20261202_073903.jpg` fotón egy világító szegmens látható, de a fotó önmagában nem rendeli hozzá ezt a hét csatorna egyik konkrét időbeli kombinációjához sem.
- A kb. 4,011 ms-os multiplexciklus és a hét csatorna hullámformái ismertek; ezekből önmagukban még nem állapítható meg a fizikai szegmens.
- A következő mérésnél a kijelzőfotót és a hétcsatornás felvételt azonos időpillanathoz kell kötni, majd kontrolláltan egyesével változtatni a kijelzett szegmenseket/állapotokat.
- A „kombináció” számlálásába csak olyan minta kerülhet be, amelynél a CH1–CH7 állapot és a ténylegesen világító fizikai szegmens vagy ikon egyértelműen össze van párosítva.

## Megjegyzés

A régi mintafájlok eltávolítása nem törli a korábbi Git-előzményeket. A régi adatok a korábbi commitokban továbbra is elérhetők lehetnek.
