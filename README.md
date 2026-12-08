# Luckfox Pico Plus – egyedi Buildroot firmware

Ez a repó a **Luckfox Pico Plus (RV1103), SPI NAND** egyedi firmware-ének konfigurációit, módosításait, build-szkriptjeit és dokumentációját tartalmazza.

Az előző STC1000 reverse-engineering projekt fájljai kikerültek a `main` ágból.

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

A kamera/video funkciók eltávolítása csak a függőségek ellenőrzése után történik. A gyári hangútvonal azonosított: I²S0 + belső RV1103 ACODEC, a panel TP kimenetének gyári használata igazolt.

## Könyvtárak

- `config/`: saját board- és Buildroot-konfiguráció
- `overlay/`: a cél rootfs-re települő saját fájlok
- `patches/`: SDK-, kernel- és Buildroot-patchek
- `scripts/`: SDK előkészítés és build indítása
- `docs/`: hardver-, csomag- és builddokumentáció

## Első lépések

Ubuntu 22.04 x86_64 hoston:

```bash
git clone https://github.com/kohalmi666/teszt.git
cd teszt
./scripts/bootstrap-sdk.sh
```

A script a hivatalos Luckfox SDK rögzített commitját tölti le a `work/luckfox-pico` könyvtárba, majd bemásolja a saját board- és Buildroot-konfigurációt. Végül ellenőrzi és alkalmazza az I²C3 M1 / 400 kHz és watchdog kernel patcheket.

A firmware buildelését csak a konfigurációk és a hardverfüggő beállítások ellenőrzése után indítsd. Részletek: [docs/BUILD.md](docs/BUILD.md).

## Fontos korlátok

A 85 MB-os rootfs partíció szűkös. A natív GCC, Python és nagyobb fejlesztői csomagok helyigényét mérni kell; nem tekintjük előre garantáltnak, hogy a teljes natív toolchain belefér. A cél a szükséges funkciók elérése a partícióméretek és a bootfolyamat megtartásával.

## Forrásverzió

A hivatalos SDK forrása és a rögzített commit: [docs/BUILD.md](docs/BUILD.md).


## GitHub Actions build

A `main` ágra történő push és a `main` felé nyitott pull request elindítja a teljes firmware buildet a GitHub Actions-ben. A futás Ubuntu 22.04 x86_64 környezetben a rögzített Luckfox SDK commitot tölti le, előkészíti a saját board/Buildroot konfigurációt, majd lefuttatja a `scripts/build-firmware.sh` teljes buildfolyamatot.

A sikeres futás végén a GitHub Actions **Artifacts** részéből letölthetők az elkészült firmware image-ek és a hét frissen fordított külső program. A CI-futás fordítási ellenőrzés; fizikai panelen történő boot- és perifériatesztet nem végez.
