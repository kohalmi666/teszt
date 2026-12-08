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

A vizsgált kernel defconfig audio része:
- `CONFIG_SOUND=y`
- `CONFIG_SND_SOC=y`
- `CONFIG_SND_SOC_ROCKCHIP=y`
- `CONFIG_SND_SOC_ROCKCHIP_I2S_TDM=y`
- `CONFIG_SND_SOC_RV1106=y`
- `CONFIG_SND_USB_AUDIO=y`

A fizikai kimenet és a codec még nincs azonosítva. Az I2S vezérlő engedélyezése nem jelent önmagában analóg hangkimenetet; szükséges lehet külső DAC/codec és megfelelő DTS sound-card kapcsolat.

## Kötelezően tisztázandó

A hangkimenet milyen hardverre csatlakozik: 3,5 mm jack, I2S DAC, USB audio vagy más?
