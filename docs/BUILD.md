# Fordítási útmutató – Luckfox Pico Plus (RV1103, SPI NAND)

Ez a dokumentum a projekt tiszta klónozásától a teljes SPI NAND firmware elkészítéséig vezeti végig a fordítást. A helyi build és a GitHub Actions ugyanazokat a projektfájlokat, ugyanazt a rögzített Luckfox SDK commitot és ugyanazt a Buildroot-konfigurációt használja.

## 1. Fordítási környezet

Ajánlott és a GitHub Actions-ben ténylegesen használt host:
- Ubuntu 22.04
- x86_64
- Bash, Git, Make és a Luckfox SDK által igényelt fordító-/buildeszközök
- működő internetkapcsolat az SDK és a Buildroot forráscsomagok letöltéséhez
- elegendő szabad tárhely a teljes SDK, a kernel, az U-Boot, a Buildroot és az elkészült image-ek számára

A GitHub Actions workflow az alábbi host csomagokat telepíti. Helyi fordításnál ugyanezt a készletet telepítheted:

```bash
sudo apt update
sudo apt install -y --no-install-recommends \
  git openssh-client make gcc g++ gcc-multilib g++-multilib \
  expect gawk texinfo libssl-dev bison flex fakeroot cmake unzip \
  gperf autoconf device-tree-compiler libncurses5-dev pkg-config \
  bc python3 python-is-python3 passwd openssl file cpio rsync \
  curl wget zlib1g-dev libelf-dev lzop libtool automake
```

## 2. Forrás letöltése

A projekt egyetlen hiteles fejlesztési ága a `main`.

```bash
git clone --branch main --single-branch \
  https://github.com/kohalmi666/teszt.git
cd teszt
```

A projekt saját forrása tartalmazza a board-konfigurációt, a Buildroot defconfigot, a kernel patcheket, a `BR2_EXTERNAL` csomagfát és a buildszkripteket. A teljes vendor SDK-t nem tároljuk a projekt repóban; a bootstrap tölti le a rögzített upstream verziót.

## 3. SDK előkészítése

Futtasd:

```bash
./scripts/bootstrap-sdk.sh
```

A szkript:
1. Ellenőrzi, hogy a cél `work/luckfox-pico` könyvtár még nem létezik. Ha már létezik, megáll, és nem törli vagy írja felül.
2. Sekély Git fetch-csel letölti a hivatalos Luckfox SDK pontosan rögzített commitját.
3. Ellenőrzi a checkout SHA-ját.
4. A saját board konfigurációt a vendor `project/cfg/BoardConfig_IPC/` könyvtárába másolja.
5. Létrehozza a vendor build által elvárt relatív `.BoardConfig.mk` szimbolikus linket.
6. Bemásolja a saját Buildroot defconfigot a vendor által használt helyre.
7. Először mindkét kernel patch alkalmazhatóságát ellenőrzi, majd alkalmazza őket:
   - I²C3 M1 engedélyezése 400 kHz-en;
   - a hardveres watchdog DTS node engedélyezése.

A rögzített upstream SDK:
- Repository: https://github.com/LuckfoxTECH/luckfox-pico
- Commit: `824b817f889c2cbff1d48fcdb18ab494a68f69d1`

A használt Buildroot verzió: `2023.02.6`.

## 4. Teljes firmware fordítása

Az előkészítés után:

```bash
./scripts/build-firmware.sh
```

A wrapper ellenőrzi az SDK-t, a board konfigurációt és a külső Buildroot fa fájljait, majd exportálja a projekt `buildroot-external/` útvonalát a `BR2_EXTERNAL` környezeti változóba. Ezután a vendor SDK teljes buildjét indítja:

```bash
./build.sh all
```

A teljes vendor build tartalmazza:
- U-Boot fordítását;
- Linux kernel és Device Tree fordítását;
- Buildroot root filesystem fordítását;
- vendor media és alkalmazás komponenseket;
- SPI NAND firmware image-ek csomagolását.

A Buildroot build részeként készülnek el a projekt saját csomagjai is:
- `tinyalsa-custom`: TinyALSA és a TinyALSA segédprogramok;
- `minimp3`: rögzített commitból származó fejléc;
- `hangd`: az `external/hangd` C-forrásának fordítása a target cross-toolchainnel.

A firmware build végén a wrapper meghívja a `scripts/export-external-bin.sh` szkriptet, amely a Buildroot target rootfsből a hét frissen fordított programot exportálja.

## 5. Build eredmények

A fő kimeneti könyvtárak:

| Tartalom | Hely |
|---|---|
| Firmware képek | `work/luckfox-pico/output/image/` |
| Buildroot target rootfs | `work/luckfox-pico/sysdrv/source/buildroot/buildroot-2023.02.6/output/target/` |
| Exportált saját/program binárisok | `build/external-bin/` |

A fő image-ek:
- `update.img`: teljes, Rockchip firmware-csomag; ezt kell használni a teljes SPI NAND frissítéshez;
- `rootfs.img`: UBIFS root filesystem;
- `oem.img`;
- `userdata.img`;
- `boot.img`;
- `uboot.img`;
- `idblock.img`;
- `env.img`;
- `download.bin`.

A teljes telepítési eljárás Windows és Linux alól: [INSTALL.md](INSTALL.md). **Teljes firmware frissítéshez az `update.img` fájlt használd; ne írj külön partíció-image-eket kézzel megadott flashcímekre.**

Az exportált programok:
- `hangd`
- `mosquitto`
- `mosquitto_pub`
- `mosquitto_sub`
- `tinyplay`
- `tinymix`
- `tinypcminfo`

A binárisok a Luckfox ARM/uClibc targethez készülnek. A runtime shared library-ket a Buildroot firmware rootfs telepíti; a `build/external-bin/` export önmagában nem egy teljes, különálló root filesystem.

## 6. GitHub Actions – automatikus teljes build

Workflow: `.github/workflows/firmware.yml`

Indítás:
- push a `main` ágra, nem csak Markdown fájlok módosításakor;
- pull request a `main` ág felé, nem csak Markdown fájlok módosításakor;
- kézi indítás a GitHub **Actions** fülén a **Luckfox Pico Plus firmware** workflow kiválasztásával és a **Run workflow** gombbal.

A workflow Ubuntu 22.04 x86_64 runneren fut, telepíti a host függőségeket, ellenőrzi a shellszkripteket, végrehajtja a bootstrapot és a teljes firmware buildet, majd ellenőrzi:
- a `update.img`, `rootfs.img`, `oem.img`, `userdata.img` létezését és nem üres méretét;
- a hét exportált program futtathatóságát és ARM ELF architektúráját.

Ezután `BUILD_MANIFEST.txt` fájlt hoz létre SHA-256 hash-ekkel, és feltölti a firmware képeket, a manifestet és a hét programot GitHub Actions artifactként. Az artifact 30 napig érhető el; a teljes SDK buildkönyvtár nem része a ZIP-nek.

### Igazolt sikeres build

2026-12-08-án a teljes GitHub Actions build sikeres volt:
- Run: https://github.com/kohalmi666/teszt/actions/runs/48037512144
- Project commit: `b2cf73ec5033786d5ce7f0613c2d7661aebafad8`
- SDK commit: `824b817f889c2cbff1d48fcdb18ab494a68f69d1`
- Workflow eredmény: `success`; mind a kilenc lépés sikeres.
- Artifact: `luckfox-pico-plus-firmware-b2cf73ec5033786d5ce7f0613c2d7661aebafad8`
- Artifact mérete: 174,564,504 bájt.

A buildelt `update.img` mérete 87,163,466 bájt, SHA-256:

```text
26c70c0566748061202a780dbf90a350464aedf2001a2bd8f751d78484eb475f
```

A `rootfs.img` mérete 60,293,120 bájt. A partícióméret a board konfiguráció szerint 85 MB; az image mérete ezen belül van.

Az artifact a GitHub Actions futás oldalán az **Artifacts** szekcióból tölthető le. A következő buildnél már az új futás artifactját és az abban szereplő manifestet használd.

## 7. Opcionális: csak a saját Buildroot csomagok külön próbája

A teljes firmware fordítása nélkül, külön output könyvtárban ellenőrizhető a külső Buildroot fa három saját csomagja:

```bash
bash scripts/test-external-packages.sh
```

Ez nem készít firmware image-et. A teljes image-ekhez a fenti `./scripts/build-firmware.sh` futtatása szükséges.

## 8. Verziók és jelenlegi igazolási szint

A sikeres CI build verziói:
- Luckfox SDK: `824b817f889c2cbff1d48fcdb18ab494a68f69d1`;
- Buildroot: `2023.02.6`;
- toolchain: `arm-rockchip830-linux-uclibcgnueabihf`, GCC 8.3.0;
- hangd: 0.5.1;
- TinyALSA: `a7cd26a17fe2add2ff38d2f281ed0b919187a068`;
- minimp3: `48e3a085f0e1a99446b34614e1e7f17f09dc2e82`;
- Mosquitto: Buildroot 2.0.18;
- Mbed TLS: Buildroot 2.28.5.

A sikeres teljes build igazolja a fordítást, a linkelést, a fő image-ek előállítását és a cél ARM binárisok ellenőrzését. A `hangd` Mbed TLS 2.28.5 könyvtárakkal compile/link szinten sikeres. A tényleges TLS kapcsolat, a fizikai panelen történő boot, az Ethernet, I²C3, watchdog és hangkimenet hardveres ellenőrzése külön feladat.

A Buildroot Mosquitto init-szkriptje és az `external/mosquitto/S94mosquitto` együttes futását a panelen ellenőrizni kell; két broker egyidejű indítását meg kell akadályozni.

A GitHub Actions fordítási sikere **nem helyettesíti a fizikai panelen végzett telepítési és perifériatesztet**.
