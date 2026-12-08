# Luckfox Buildroot – munkanapló

## Kiindulási állapot – 2026-12-08

### Felhasználói cél

Luckfox Pico Plus (RV1103) saját firmware, SPI NAND boot és UBIFS rootfs alapon.

Kért funkciók:
- Ethernet
- Mosquitto MQTT broker
- Midnight Commander (`mc`)
- OpenSSH
- BusyBox
- hardveres watchdog, elérhető `/dev/watchdog` eszközzel
- működő hangkimenet
- C programok fordításának lehetősége a panelen

Nem szükséges:
- kamera/video funkciók, de eltávolításuk előtt a függőségeket fel kell mérni.

### Hardver / partíciók

A kiválasztott board: `BoardConfig-SPI_NAND-Buildroot-RV1103_Luckfox_Pico_Plus-IPC.mk`.

A felhasználó által bemutatott partíciók:
- env: 256 KB
- idblock: 256 KB
- uboot: 512 KB
- boot: 4 MB
- oem: 30 MB
- userdata: 6 MB
- rootfs: 85 MB

A partíciók pontos kiosztását a build során a board configgal együtt újra ellenőrizni kell.

### Helyi SDK állapot

A felhasználó helyi SDK-ja: `/projekt/luckfox-pico`.
A vizsgált SDK commit: `824b817f8` (main).
A munkafa tiszta volt.

A Buildroot forráskönyvtár a helyi checkoutban nem volt jelen a `sysdrv/source` alatt, mert ezt a könyvtárat a vendor `.gitignore` kizárja. A hivatalos SDK a Buildroot 2023.02.6 forrásarchívumát tartalmazza:
`sysdrv/tools/board/buildroot/buildroot-2023.02.6.tar.gz` (7,554,641 bájt).

A `sysdrv/Makefile` `buildroot_create` / `buildroot` szabályai ezt az archívumot bontják ki ide:
`sysdrv/source/buildroot/buildroot-2023.02.6`.

A vendor `build.sh` Buildroot útvonala ugyanez. Külön Buildroot git clone vagy submodule nem szükséges.

### Rögzített upstream

- Repo: https://github.com/LuckfoxTECH/luckfox-pico
- Branch: `main`
- Rögzített commit: `824b817f889c2cbff1d48fcdb18ab494a68f69d1`
- A commit 2026-03-22-i, aláírt upstream commit.
- SDK Buildroot útvonal: `sysdrv/source/buildroot/buildroot-2023.02.6`.
- A Buildroot forrásarchívum a rögzített SDK commit része.

A build reprodukálhatósága érdekében a script ezt a commitot checkoutolja, nem követi automatikusan a későbbi upstream main változásait.

### Board konfigurációból ismert értékek

- `RK_BOOT_MEDIUM=spi_nand`
- `LF_TARGET_ROOTFS=buildroot`
- `RK_BUILDROOT_DEFCONFIG=luckfox_pico_defconfig`
- `RK_KERNEL_DTS=rv1103g-luckfox-pico-plus.dts`
- `RK_PARTITION_FS_TYPE_CFG=rootfs@IGNORE@ubifs,oem@/oem@ubifs,userdata@/userdata@ubifs`
- A board configban szereplő RK_CHIP és kernel/U-Boot defconfig nevek RV1106 elnevezésűek; ezeket vendor-konvencióként változatlanul hagytuk.

### Kiinduló Buildroot defconfig

A felhasználó által bemutatott `luckfox_pico_defconfig` tartalma bekerült a `config/buildroot/luckfox_pico_defconfig` fájlba. Ez megegyezik az upstream SDK alap defconfigjával; a kívánt új csomagok még nincsenek hozzáadva.

A kiinduló konfiguráció külső ARM Cortex-A7 toolchaint használ:
- GCC 8
- uClibc
- toolchain path: `tools/linux/toolchain/arm-rockchip830-linux-uclibcgnueabihf`

Már engedélyezettként ismert:
- OpenSSH
- BusyBox
- Python3 és több Python-csomag
- hálózati alapcsomagok, curl, rsync stb.

Mosquitto és Midnight Commander még nincs igazolva/engedélyezve.

### Kernel konfigurációból ismert értékek

A felhasználó által lekérdezett kernel defconfig:
- `CONFIG_WATCHDOG=y`
- `CONFIG_DW_WATCHDOG=y`
- `CONFIG_SOUND=y`
- `CONFIG_SND_SOC=y`
- `CONFIG_SND_SOC_ROCKCHIP=y`
- `CONFIG_SND_SOC_ROCKCHIP_I2S_TDM=y`
- `CONFIG_SND_SOC_RV1106=y`
- `CONFIG_SND_USB_AUDIO=y`

Ezek önmagukban nem bizonyítják a watchdog vagy az audio működését. DTS-ben ellenőrizni kell a watchdog és audio/I2S/codec node-okat, a pinmuxot és a kernel logot.

### GitHub munkarepo állapota

A `kohalmi666/teszt` repó `main` ágát a felhasználó kifejezett jóváhagyásával teljesen lecseréltük az új Luckfox projektre.

- Kezdő commit: `40cb69a7b6b79f3f8c0c4bcc52fe2ed596f8ce02`
- Véglegesített fájlmódokkal: `a6ca935cdaa2c7588c9c186d7c6d1e1d7aa1a417`
- Az STC1000 fájlok eltűntek az aktuális `main` fából; a korábbi commitok a Git történetében megmaradnak.
- A repo saját board configot, alap Buildroot defconfigot, bootstrap/build scripteket és dokumentációt tartalmaz.
- A bootstrap a hivatalos SDK-t a fenti rögzített commitra állítja be.

### Nyitott kérdések / következő vizsgálatok

1. A hangkimenet fizikai típusa: jack, I2S külső DAC, USB audio vagy más.
2. A DTS teljes include láncában van-e engedélyezett audio codec/I2S útvonal.
3. A watchdog DTS node engedélyezett-e, és létrejön-e a `/dev/watchdog`.
4. A Buildroot 2023.02.6 csomagkínálatában a Mosquitto és MC pontos szimbólumai.
5. A natív GCC vagy TCC elérhetősége, függőségei és rootfs-helyigénye.
6. A video/media funkciók tényleges függőségei; csak ezután lehet őket kikapcsolni.
7. A végleges rootfs mérete és a 85 MB-os partícióba való biztonságos illeszkedése.

### Munkamódszer

- A GitHub repó `main` ága a saját konfiguráció és dokumentáció igazságforrása.
- Az upstream SDK commitja külön rögzített.
- A helyi SDK munkakönyvtár csak buildkörnyezet; az eredeti helyi checkoutot nem módosítjuk automatikusan.
- Konfigurációmódosítás előtt diffet és indoklást készítünk.
- Minden mérés/build eredmény bekerül ebbe a fájlba.
