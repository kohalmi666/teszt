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
- működő hangkimenet a panel alsó részén található TP tesztponton
- I²C buszok és userspace hozzáférés
- C programok fordításának lehetősége a panelen

Nem szükséges:
- kamera/video funkciók, de eltávolításuk előtt a függőségeket fel kell mérni.

### Hangkimenet – felhasználói pontosítás

A panel alsó felén található TP pontok egyike a hangkimenet. A felhasználó ezt már használja a gyári Buildroot firmware-rel.

Következmény:
- nem jack/USB hangkimenetet kell hozzáadni;
- a gyári firmware-ben működő audioútvonalat kell megőrizni;
- a pontos TP jel, codec/DAC, I²S kapcsolat, pinmux és DTS hangkártya-leírás az SDK/device tree vizsgálatával azonosítandó;
- az audio működését a saját firmware elkészülte után ugyanazon a TP ponton kell ellenőrizni.

A vizsgált kernel defconfig audio része:
- `CONFIG_SOUND=y`
- `CONFIG_SND_SOC=y`
- `CONFIG_SND_SOC_ROCKCHIP=y`
- `CONFIG_SND_SOC_ROCKCHIP_I2S_TDM=y`
- `CONFIG_SND_SOC_RV1106=y`
- `CONFIG_SND_USB_AUDIO=y`

Ezek önmagukban nem bizonyítják a watchdog vagy az audio működését. A DTS-ben ellenőrizni kell az audio/I²S/codec node-okat és a pinmuxot.

### I²C – gyári rendszerben igazolt működés

A felhasználó a gyári Buildroot rendszeren ezt futtatta:
```sh
i2cdetect 3 -y
```

A 3-as I²C busz scan eredményében a következő címek válaszoltak:
- `0x2c`
- `0x2d`
- `0x2e`
- `0x2f`

Ez igazolja, hogy a gyári firmware-ben a 3-as busz elérhető, és az `i2cdetect` userspace eszköz működik. A négy válaszoló cím önmagában nem bizonyít négy külön fizikai eszközt; lehet címdekódolás vagy egy eszköz több címen történő válasza is.

A saját firmware követelményei:
- az adott I²C vezérlő és pinmux engedélyezése a kernelben/DTS-ben;
- `CONFIG_I2C` és az adott SoC I²C controller driver megtartása;
- `CONFIG_I2C_CHARDEV` / `i2c-dev` elérhetősége, hogy létrejöjjön a `/dev/i2c-*` interfész;
- Buildroot `i2c-tools` csomag, benne `i2cdetect`, `i2cget`, `i2cset`, `i2cdump`;
- boot után a 3-as busz megjelenésének és a scan eredményének ellenőrzése.

A kernel konfigurációs szimbólumokat és a tényleges buszszámozást a rögzített SDK kernelconfigjában és DTS-ében még ellenőrizni kell. Nem szabad feltételezni, hogy a buszszám minden buildben automatikusan 3 marad.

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

Mosquitto, Midnight Commander és i2c-tools még nincs engedélyezve/ellenőrizve.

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

A watchdog DTS node, I²C controller/chardev opciók és az audio device tree útvonal még ellenőrzendő.

### GitHub munkarepo állapota

A `kohalmi666/teszt` repó `main` ágát a felhasználó kifejezett jóváhagyásával teljesen lecseréltük az új Luckfox projektre.

- Véglegesített fájlmódokkal: `a6ca935cdaa2c7588c9c186d7c6d1e1d7aa1a417`
- Jegyzetfrissítés: ez a commit és a mostani pontosítások következő commitja.
- Az STC1000 fájlok eltűntek az aktuális `main` fából; a korábbi commitok a Git történetében megmaradnak.

### Következő vizsgálatok

1. A panel TP hangkimenetéhez tartozó gyári DTS/audio codec útvonal azonosítása.
2. A 3-as I²C busz kernelconfigja, DTS node-ja és buszszámának eredete.
3. `i2c-dev` és Buildroot `i2c-tools` engedélyezése.
4. Mosquitto és MC Buildroot opciók ellenőrzése.
5. Watchdog DTS node és `/dev/watchdog` ellenőrzése.
6. Natív GCC vagy TCC elérhetősége, függőségei és rootfs-helyigénye.
7. A video/media funkciók függőségeinek áttekintése.
8. Végleges rootfs méret és 85 MB-os partícióba illeszkedés.

### Munkamódszer

- A GitHub repó `main` ága a saját konfiguráció és dokumentáció igazságforrása.
- Az upstream SDK commitja külön rögzített.
- Konfigurációmódosítás előtt diffet és indoklást készítünk.
- Minden mérés/build eredmény bekerül ebbe a fájlba.
