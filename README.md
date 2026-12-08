# Luckfox Pico Plus – egyedi Buildroot firmware

Ez a repó a **Luckfox Pico Plus (RV1103), SPI NAND** egyedi firmware-ének konfigurációit, módosításait, buildszkriptjeit és dokumentációját tartalmazza.

Az előző STC1000 reverse-engineering projekt fájljai kikerültek a `main` ágból. A Luckfox projektben a `main` ág a konfiguráció és a dokumentáció elsődleges forrása.

## Célrendszer

- Hardver: Luckfox Pico Plus, RV1103
- Boot: SPI NAND
- Root filesystem: Buildroot + UBIFS
- Alap: hivatalos Luckfox Pico SDK, rögzített forrásverzióval
- Hálózat: Ethernet
- Szolgáltatások: OpenSSH, Mosquitto MQTT
- Eszközök: BusyBox, Midnight Commander
- Kernel: hardveres watchdog és a szükséges hangkimenet
- Fejlesztés: C programok fordítása a panelen; natív GCC és kisebb alternatívák vizsgálata

A vendor kamera/video userspace stack eltávolítása board-specifikus buildkapcsolóval történik: a média-build és a kameraalkalmazások kimaradnak, a Wi-Fi app megmarad, az Ethernetet a Buildroot dhcpcd kezeli. A kernel kamera/ISP modulok és a 24 MiB-os Rockchip CMA heap külön, még nyitott második fázis. A gyári hangútvonal azonosított: I²S0 + belső RV1103 ACODEC, a panel TP kimenetének gyári használata igazolt.

## Könyvtárak

- `config/`: saját board- és Buildroot-konfiguráció
- `overlay/`: a cél rootfs-re települő saját fájlok
- `patches/`: kernelpatchek
- `buildroot-external/`: saját Buildroot-csomagok
- `external/`: saját alkalmazások és kiegészítő fájlok
- `scripts/`: SDK előkészítés, build és bináris export
- `docs/`: fordítási, telepítési, hardver- és csomagdokumentáció

## Gyors kezdés – teljes firmware fordítása

Ajánlott build host: Ubuntu 22.04 x86_64. A szükséges host csomagok és a részletes leírás a [fordítási útmutatóban](docs/BUILD.md) található.

```bash
git clone --branch main --single-branch https://github.com/kohalmi666/teszt.git
cd teszt
./scripts/bootstrap-sdk.sh
./scripts/build-firmware.sh
```

A bootstrap a rögzített Luckfox SDK commitot tölti le, bemásolja a saját board és Buildroot konfigurációt, létrehozza a vendor build által igényelt board konfigurációs symlinket, majd ellenőrzi és alkalmazza az I²C3 M1 / 400 kHz és watchdog patcheket.

## Firmware telepítése

A kész firmware a Luckfox Pico Plus SPI NAND flashébe írható Windows vagy Linux alól. Mindkét módszer lépései, az eszközök letöltési helyei és a biztonsági figyelmeztetések itt találhatók:

- [Telepítési útmutató – Windows és Linux](docs/INSTALL.md)

A teljes SPI NAND frissítéshez az artifactból kicsomagolt `update.img` fájlt kell használni; a különálló partíció-image-eket nem szabad kézzel, önkényes címekre írni.

## GitHub Actions

A `main` ágra történő push és a `main` felé nyitott pull request automatikusan elindítja a teljes firmware buildet. A workflow kézzel is indítható a GitHub **Actions** fülén.

- Workflow: [Luckfox Pico Plus firmware](.github/workflows/firmware.yml)
- Legutóbbi igazoltan sikeres teljes build: [Run #1 – 2026-12-08](https://github.com/kohalmi666/teszt/actions/runs/48037512144)
- A sikeres futás artifactja tartalmazza a firmware image-eket, a SHA-256 manifestet és a hét frissen fordított ARM programot.

A CI sikeres fordítása önmagában nem igazolja a fizikai panel bootolását és perifériáinak működését. Az első telepítés után hardveres ellenőrzés szükséges.

## Fontos korlátok

A rootfs partíció 85 MB. A natív GCC, Python és nagyobb fejlesztői csomagok helyigényét mérni kell; nem tekintjük előre garantáltnak, hogy a teljes natív toolchain belefér.

## Forrásverzió

A hivatalos SDK forrása és a rögzített commit: [fordítási útmutató](docs/BUILD.md#rögzített-sdk).
