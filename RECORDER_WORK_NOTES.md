# Munkajegyzet – STC1000 recorder

## Hatókör és kötelező munkaszabály
- Kizárólag a kohalmi666/teszt repository main ágát használd.
- Más branch-et, forkot vagy másik repositoryt ne vizsgálj és ne használj alapul.
- A recorder elsődleges forrása: esp32c3_stc1000_recorder/esp32c3_stc1000_recorder.ino.
- A felhasználó által pontosított mérési feltétel: az eddigi felvételek COOL módban készültek, a COOL LED folyamatosan világított.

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
