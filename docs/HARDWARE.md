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

Ezek engedélyezik a drivert, de önmagukban nem igazolják a működő eszközt. Ellenőrizni kell:
- a DTS watchdog node-ot és `status` értékét;
- az órajel/reset/pinctrl függőségeket;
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

A forrás-DTS-ben azonban a Pico Plus board fájl (`rv1103g-luckfox-pico-plus.dts`) az `i2c3` és `i2c0` node-okat `status = "disabled"` értékkel állítja be. A közös IPC DTS megadja ezek pinmuxát, de nem kapcsolja be a vezérlőket. Ezért a forrás-DTS és a futó gyári rendszer között eltérés van, amelyet még tisztázni kell.

A futó adapter azonosításához:
```sh
i2cdetect -l
cat /sys/bus/i2c/devices/i2c-3/name
readlink -f /sys/bus/i2c/devices/i2c-3/device/of_node
```

A saját firmware-ben szükséges az adott vezérlő és pinmux engedélyezése, `CONFIG_I2C`, `CONFIG_I2C_CHARDEV` és Buildroot `i2c-tools`. A buszszámot runtime kell ellenőrizni; a 3-as számot nem szabad kizárólag a DTS node nevéből levezetni.

## Kötelezően tisztázandó

- A futó gyári Buildroot rendszer i2c-3 adapterének OF-node útvonala és aktív DTB-je.
- Miért működik az I²C3 a gyári rendszeren, miközben a vizsgált board DTS disabled állapotot tartalmaz.
- A TP hangkimenet pontos fizikai jelének és szintjének ellenőrzése.
