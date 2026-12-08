# Build útmutató

## Rögzített SDK

- Upstream: https://github.com/LuckfoxTECH/luckfox-pico
- Commit: `824b817f889c2cbff1d48fcdb18ab494a68f69d1`
- A commit a felhasználó által használt SDK `main` commitjával egyezik.
- A vendor `build.sh` Buildroot útvonala: `sysdrv/source/buildroot/buildroot-2023.02.6`.

A Buildroot forrás nem külön git checkout: az SDK a `sysdrv/tools/board/buildroot/buildroot-2023.02.6.tar.gz` archívumot tartalmazza. A `sysdrv/Makefile` build szabálya ezt bontja ki a `sysdrv/source/buildroot/` alá, amelyet a vendor `.gitignore` kizár.

A commit rögzítése azért fontos, hogy egy későbbi upstream `main` változás ne módosítsa észrevétlenül a buildkörnyezetet.

## Előkészítés

```bash
git clone https://github.com/kohalmi666/teszt.git
cd teszt
./scripts/bootstrap-sdk.sh
```

A script nem töröl meglévő könyvtárat. Ha a `work/luckfox-pico` már létezik, leáll. A checkout után bemásolja a board configot és a Buildroot defconfigot, majd először mindkét kernel patch `git apply --check` ellenőrzését futtatja le. Csak ha mindkettő tisztán alkalmazható, akkor alkalmazza őket:
- I²C3 M1 engedélyezése 400 kHz-en;
- hardveres watchdog DTS node engedélyezése.

## Build

A jelenlegi script a vendor `./build.sh all` folyamatot indítja el:

```bash
./scripts/build-firmware.sh
```

A build előtt még ellenőrizni kell:
- a board configból generált környezeti változókat;
- a rootfs méretet;
- a patch-ek tényleges alkalmazását a tiszta SDK checkouton;
- az audio és watchdog eszközfát;
- a Buildroot csomagkonfigurációt és a külső toolchain kompatibilitását.

## Javasolt fejlesztési sorrend

1. SDK bootstrap és vendor alap build ellenőrzése.
2. Buildroot archívum kibontásának és config betöltésének ellenőrzése.
3. Mosquitto, MC és i2c-tools csomagopciók ellenőrzése a Buildroot konfigurációban.
4. Ethernet és SSH ellenőrzése.
5. Watchdog DTS patch, driver és userspace teszt.
6. Audio útvonal azonosítása és tesztelése.
7. Natív C fejlesztői környezet méretvizsgálata.
8. Kamera/video függőségek áttekintése és eltávolítása, ha biztonságos.
9. Rootfs méret optimalizálás, image build és boot teszt.

## Tárhely

A board config 85 MB rootfs partíciót határoz meg. A build végén ellenőrizni kell az UBIFS image méretét és a ténylegesen foglalt rootfs méretet. A natív GCC teljes csomagját nem tekintjük garantáltan elférőnek.


## Saját Buildroot external tree

A projekt a `buildroot-external/` könyvtárban tartja a saját csomagokat. A `scripts/build-firmware.sh` ellenőrzi a külső fa kötelező fájljait, majd abszolút útvonallal exportálja a `BR2_EXTERNAL` változót a vendor `build.sh all` folyamatának. A Buildroot első konfigurációs hívása ezt rögzíti a Buildroot munkakönyvtárban.

A saját csomagok:
- `tinyalsa-custom`: TinyALSA rögzített upstream commitból, a utility programokkal;
- `minimp3`: rögzített commitból származó fejléc telepítése a staging sysrootba;
- `hangd`: az `external/hangd` C-forrásának fordítása a Buildroot target toolchainnel.

A Mosquitto broker és a kliensek továbbra is a Buildroot natív csomagjából készülnek. A `BR2_PACKAGE_HANGD=y` opció a saját defconfigban bekapcsolja a hangd csomagot; annak függőségei automatikusan kiválasztják a TinyALSA és minimp3 csomagokat.

**Ellenőrzési korlát:** a csomagok hozzáadása és a `BR2_EXTERNAL` átadása még nem jelenti azt, hogy a teljes SDK build sikeres. A következő lépés tiszta Buildroot konfigurációs próba, majd külön csomagfordítás. A Mbed TLS 2.28.5 API-kompatibilitása, a target linkelés és az eszközön való futás csak ezek után tekinthető igazoltnak.

A teljes firmware build sikeres lefutása után a wrapper meghívja a `scripts/export-external-bin.sh` szkriptet is. Ez a Buildroot `output/target` könyvtárából ellenőrzi és a `build/external-bin/` könyvtárba másolja a hét programot. Ha külön szeretnéd újraexportálni őket, futtasd:

```bash
bash scripts/export-external-bin.sh
```

A szkript nem másolja át a régi `external/bin` binárisokat, és nem módosítja a telepített eszköz fájljait.


## Saját csomagok izolált fordítási próbája

A teljes firmware fordítása előtt külön ellenőrizhető a külső Buildroot fa és a három saját csomag:

```bash
bash scripts/test-external-packages.sh
```

Ez külön `output-external-test` Buildroot outputot használ, és egymás után fordítja a `tinyalsa-custom`, `minimp3` és `hangd` csomagokat. A már létező teszt outputot nem írja felül. Az SDK alapértelmezett helye `work/luckfox-pico`; más helyhez az `SDK_DIR` változó adható meg.


A tesztelőszkript a vendor Buildroot forrásarchívumából külön, biztonságos tesztforrásfát bont ki a `sysdrv/source/buildroot/buildroot-2023.02.6-external-test` könyvtárba. Nem hívja meg a vendor `buildroot_create` célt, mert az törölné és újra kibontaná az eredeti Buildroot forráskönyvtárat. A teszt a repo saját defconfigját használja, és a toolchain elérhetőségét is ellenőrzi.
