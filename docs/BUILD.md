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


## Teljes build GitHub Actions-ben

A `.github/workflows/firmware.yml` workflow az alábbi eseményekre indul:
- push a `main` ágra;
- pull request a `main` ág felé;
- kézi indítás a GitHub Actions felületéről (`workflow_dispatch`).

A futtatókörnyezet Ubuntu 22.04 x86_64. A workflow telepíti a Luckfox SDK által igényelt host csomagokat, lefuttatja a bootstrapot, majd a `scripts/build-firmware.sh` szkriptet. Ez a vendor `./build.sh all` folyamatot futtatja, tehát U-Boot, kernel, Buildroot rootfs, vendor media/app komponensek és a végső firmware-csomag is a build része. A Buildroot fordítás így a három saját csomag fordítását is tartalmazza.

Siker esetén a workflow ellenőrzi legalább az alábbi fájlokat:
- `work/luckfox-pico/output/image/update.img`
- `work/luckfox-pico/output/image/rootfs.img`
- `work/luckfox-pico/output/image/oem.img`
- `work/luckfox-pico/output/image/userdata.img`
- `build/external-bin/` alatt a hét újrafordított programot.

Ezeket a GitHub Actions futás Artifacts részébe csomagolja. A build artifact a firmware telepítéséhez szükséges képeket és külön a hét programot tartalmazza; az SDK teljes buildkönyvtárát nem.

A GitHub-hosted standard Ubuntu runner tárhelye korlátozott. A workflow ezért eltávolít néhány, ehhez a buildhez nem szükséges előre telepített nagy SDK-t, és a build elején kiírja a rendelkezésre álló tárhelyet. Ha a firmware build a runner tárhely- vagy időkorlátja miatt áll le, az nem tekinthető sikeres buildnek; ilyenkor nagyobb tárhelyű self-hosted/larger runner szükséges.

## Tiszta helyi build

A véglegesített `main` klónozása után a következő két parancs elegendő a pinned SDK letöltéséhez, a konfigurációk és patchek telepítéséhez, majd a teljes firmware fordításához:

```bash
git clone https://github.com/kohalmi666/teszt.git
cd teszt
./scripts/bootstrap-sdk.sh
./scripts/build-firmware.sh
```

A bootstrap az SDK-t a `work/luckfox-pico` könyvtárba, a pontosan rögzített commitból, sekély fetch-csel tölti le. A saját board konfigurációt a vendor `project/cfg/BoardConfig_IPC/` könyvtárába másolja, és a vendor build által elvárt `.BoardConfig.mk` relatív szimbolikus linket hozza létre. Így a vendor `project/build.sh` ténylegesen beolvassa a beállításokat, és a boardhoz tartozó pre-build szkriptek útvonala is megmarad.

A build eredményei:
- Firmware képek: `work/luckfox-pico/output/image/`
- Exportált binárisok: `build/external-bin/`

A GitHub Actions sikeres fordítása önmagában nem igazolja a firmware fizikai panelen történő bootolását, az Ethernetet, I²C-t, watchdogot vagy hangkimenetet. Ezekhez külön hardveres próba szükséges.
