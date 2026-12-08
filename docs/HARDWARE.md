# Hardver és eszközfa

## Ismert hardver

- Luckfox Pico Plus
- SoC: RV1103
- Boot medium: SPI NAND
- DTS: `rv1103g-luckfox-pico-plus.dts`
- Rootfs: UBIFS

## Watchdog

A vizsgált kernel defconfigban:
- `CONFIG_WATCHDOG=y`
- `CONFIG_DW_WATCHDOG=y`

A rögzített upstream DTS láncban az `rv1106.dtsi` definiálja a watchdogot:
- node: `watchdog@ff5a0000`;
- kompatibilitás: `rockchip,rv1106-wdt`, `snps,dw-wdt`;
- regiszter: `0xff5a0000`;
- órajelek: `TCLK_WDT_NS` és `PCLK_WDT_NS`;
- IRQ: GIC SPI 46;
- alapértelmezett státusz: `disabled`.

A Pico Plus board DTS-ben nem volt `&wdt` felülírás, ezért a driver engedélyezése önmagában nem volt elég. A felhasználó jóváhagyásával elkészült a `0002-rv1103-pico-plus-enable-watchdog.patch`, amely a board DTS-ben `&wdt { status = "okay"; };` beállítást ad hozzá. A bootstrap ezt az I²C3 patch-csel együtt ellenőrzi és alkalmazza.

Build után ellenőrizni kell:
- a kernel boot logot;
- `/dev/watchdog*` létrejöttét;
- a watchdog tényleges nyitását és időzítését.

A watchdog tesztet csak úgy szabad elvégezni, hogy a váratlan újraindulás következményei kezelhetők legyenek.

## Hang

A gyári Pico Plus DTS-ben az audioútvonal azonosítva:
- `simple-audio-card` kártya, neve: `rv-acodec`;
- I²S formátum;
- CPU DAI: `i2s0_8ch`;
- codec DAI: `acodec`;
- `i2s0_8ch` és `acodec` státusza `okay`;
- RV1103 codec kompatibilitás: `rockchip,rv1103-codec`;
- PA/erősítő engedélyező GPIO: `GPIO1_A1`, aktív magas szint.

A felhasználó a panel alsó részén lévő TP hangkimenetet a gyári Buildroot firmware-rel már használja. A saját firmware-ben ezt a gyári I²S0 + belső ACODEC útvonalat kell megőrizni. A TP pont pontos elektromos jelét és kimeneti szintjét a DTS önmagában nem bizonyítja.

A vizsgált kernel defconfig audio része:
- `CONFIG_SOUND=y`
- `CONFIG_SND_SOC=y`
- `CONFIG_SND_SOC_ROCKCHIP=y`
- `CONFIG_SND_SOC_ROCKCHIP_I2S_TDM=y`
- `CONFIG_SND_SOC_RV1106=y`
- `CONFIG_SND_USB_AUDIO=y`

## I²C

A gyári rendszerben a felhasználó `i2cdetect 3 -y` paranccsal működő 3-as buszt mért; a 0x2c, 0x2d, 0x2e és 0x2f címek válaszoltak.

A Pico Plus board DTS az I²C3-at eredetileg letiltja és 100 kHz-et állít be. A közös IPC DTS már hozzárendeli az I²C3 M1 pinmuxot. A gyári `/etc/luckfox.cfg` viszont `I2C3_M1_STATUS=1` és `I2C3_M1_SPEED=400000` értékeket tartalmaz, az aktív overlay neve `i2c3m1`. A saját kernel patch ezt a bizonyított runtime konfigurációt reprodukálja: I²C3 `okay`, 400 kHz.

A futó adapter azonosításához:
```sh
i2cdetect -l
cat /sys/bus/i2c/devices/i2c-3/name
readlink -f /sys/bus/i2c/devices/i2c-3/device/of_node
```

A saját firmware-ben szükséges az I²C3 engedélyezése, `CONFIG_I2C`, `CONFIG_I2C_CHARDEV` és Buildroot `i2c-tools`. A kernel defconfigban `CONFIG_I2C_CHARDEV=y` már igazolt. A tényleges adapter-buszszámot runtime továbbra is ellenőrizni kell.

## Kötelezően tisztázandó

- A watchdog patch alkalmazásának/buildjének ellenőrzése és a `/dev/watchdog` runtime teszt.
- A TP hangkimenet pontos fizikai jelének és szintjének ellenőrzése.
- A saját firmware bootja után az I²C3 adapter sorszámának, DT értékének és tényleges buszsebességének ellenőrzése.


## Kamera/video DMA memória – ellenőrzés a CI firmware-ben

A board configban jelenleg `RK_BOOTARGS_CMA_SIZE="24M"` van. A vendor `project/build.sh` ezt a `rk_dma_heap_cma=24M` kernel bootargumentumba illeszti. A 2026-12-08-i CI artifact `env.img` fájljában a tényleges bootargs ellenőrzött:

```text
sys_bootargs= ubi.mtd=6 root=ubi0:rootfs rootfstype=ubifs rk_dma_heap_cma=24M
```

A rögzített SDK kernel `drivers/dma-buf/rk_heaps/rk-dma-cma.c` drivere a `rk_dma_heap_cma` paraméterből CMA területet hoz létre a Rockchip DMA heap számára. A kernel konfigurációban aktív a CMA és a Rockchip CMA heap:
- `CONFIG_CMA=y`
- `CONFIG_DMA_CMA=y`
- `CONFIG_DMABUF_HEAPS_ROCKCHIP_CMA_HEAP=y`

Ez a 24 MiB nem egyszerű alkalmazási RAM, hanem a DMA heap számára fenntartott, fizikailag folytonos pufferterület. Kamera/video DMA pufferek használhatják. A kernel driver forrásában a paraméter hiányának alapértéke 32 MiB, ezért a változó üresre állítása nem biztonságos memóriafelszabadítási módszer. A Luckfox projektben a csökkentett 1 MiB-os beállítás dokumentált kiindulópont, de csak a megmaradó DMA-fogyasztók függőségeinek vizsgálata után szabad alkalmazni.

A video/ISP kernel driverek jelenleg a konfigurációban engedélyezettek; a video stack teljes eltávolítása még nem történt meg. Lásd a részletes auditot: [PACKAGES.md – Kamera/video stack](PACKAGES.md#kamera--video-stack--audit-a-2026-12-08-i-sikeres-image-alapján).

A következő hardveres ellenőrzéshez a firmware boot után:
```sh
cat /proc/cmdline
grep -E 'MemTotal|MemAvailable|CmaTotal|CmaFree' /proc/meminfo
```

A `CmaTotal` értéknek a buildben kért CMA területet kell tükröznie. A `CmaFree` az adott pillanatban szabad CMA kapacitást mutatja; a kettő nem azonos.
