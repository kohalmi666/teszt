# Firmware telepítése a Luckfox Pico Plus panelre

Ez az útmutató a projekt GitHub Actions által elkészített, **Luckfox Pico Plus (RV1103), SPI NAND** firmware-ének telepítését írja le Windows és Linux alól.

A két eljárás közül csak az egyiket kell végrehajtani. Mindkettő ugyanazt a teljes Rockchip firmware-csomagot, az `update.img` fájlt írja a panel SPI NAND flashére.

> **Figyelem:** a teljes firmware-frissítés a belső flash partícióit frissíti. A panelen tárolt korábbi konfigurációk és `/userdata` adatok elveszhetnek. Mentsd ki a fontos adatokat, mielőtt elkezded. A tápellátást és az USB-kábelt a frissítés befejezéséig ne szakítsd meg.

## 1. A firmware letöltése

A jelenlegi sikeres build:

- GitHub Actions futás: [Luckfox Pico Plus firmware – Run #1](https://github.com/kohalmi666/teszt/actions/runs/48037512144)
- Build commit: `b2cf73ec5033786d5ce7f0613c2d7661aebafad8`
- Artifact: `luckfox-pico-plus-firmware-b2cf73ec5033786d5ce7f0613c2d7661aebafad8`

A GitHub Actions futás oldalán az **Artifacts** részből töltsd le a ZIP-csomagot, majd csomagold ki.

A csomagban a teljes firmware itt található:

```text
work/luckfox-pico/output/image/update.img
```

**A teljes SPI NAND frissítéshez ezt az `update.img` fájlt használd.** Ne válaszd helyette a `rootfs.img`, `boot.img`, `uboot.img`, `idblock.img`, `oem.img`, `userdata.img` vagy `env.img` fájlokat, és ne írj külön partíciókat kézzel megadott flashcímekre.

### Az image ellenőrzése

A jelenlegi build `update.img` SHA-256 értéke:

```text
26c70c0566748061202a780dbf90a350464aedf2001a2bd8f751d78484eb475f
```

Windows PowerShell:

```powershell
Get-FileHash .\work\luckfox-pico\output\image\update.img -Algorithm SHA256
```

Linux:

```bash
sha256sum work/luckfox-pico/output/image/update.img
```

Az eredménynek egyeznie kell a fenti értékkel. Újabb build esetén a megfelelő Actions futás manifestjében található hash-t használd, ne ezt a régi értéket.

## 2. Telepítés Windows 10/11 alatt – SocToolKit

### 2.1. USB driver és SocToolKit

1. Nyisd meg a [Luckfox hivatalos Pico Plus flash útmutatóját](https://wiki.luckfox.com/Luckfox-Pico-Plus-Mini/Flash-image/).
2. A **2. Install Driver** fejezetben található RK Driver Assistant letöltést használd. Indítsd el a drivertelepítőt, válaszd az **Install Driver** műveletet, majd a telepítés után indítsd újra a Windowst.
3. Töltsd le és csomagold ki a [SocToolKit v1.98 Windows csomagot](https://files.luckfox.com/wiki/Luckfox-Pico/Software/SocToolKit_v1.98_20240705_01_win.zip).
4. Indítsd el a SocToolKit programot rendszergazdaként.

### 2.2. A panel flash módba helyezése

1. Húzd ki a panel USB-kábelét.
2. Használj adatátvitelre is alkalmas USB Type-C kábelt, és közvetlenül a számítógép USB-portjához csatlakozz.
3. Tartsd lenyomva a panel **BOOT** gombját.
4. A BOOT gomb nyomva tartása közben csatlakoztasd az USB-kábelt.
5. Amikor a SocToolKit **Loader** vagy **MaskRom** eszközként felismeri a panelt, engedd fel a BOOT gombot.

A Luckfox Pico Plus hivatalos Windows útmutatója a SocToolKit platformválasztójában az **RV1106** lehetőséget írja elő ehhez az eljáráshoz. Ez az eszközprogram választása; a célpanel továbbra is Luckfox Pico Plus, RV1103 SoC-kal.

### 2.3. Teljes firmware frissítése

1. A SocToolKitben válaszd a **Firmware** funkciót.
2. Tallózd be a ZIP-ből kibontott `update.img` fájlt.
3. Várd meg, amíg a program betölti és ellenőrzi a firmware-t.
4. Kattints az **Upgrade** gombra.
5. Várd meg a sikeres befejezést. A folyamat alatt ne húzd ki az USB-kábelt és ne kapcsold le a panel tápját.

A **Firmware / Upgrade** a teljes, előre csomagolt firmware frissítésére szolgál. Ehhez ne válts át a különálló partíciók kijelölését végző módra.

## 3. Telepítés Linux alatt – Ubuntu 22.04 x86_64

A Luckfox hivatalos útmutatója az `upgrade_tool` eljárást Ubuntu 22.04 x86_64 rendszeren dokumentálja. Más disztribúció vagy CPU-architektúra nincs ebben a leírásban igazolva.

### 3.1. Szükséges eszköz letöltése

```bash
sudo apt update
sudo apt install -y unzip usbutils

wget -O upgrade_tool_v2.17.zip \
  https://wiki.luckfox.com/assets/files/upgrade_tool_v2.17-bfd48dcdba9fd8013872ca2abff19a8d.zip

unzip upgrade_tool_v2.17.zip
```

A hivatalos archívum a `upgrade_tool_v2.17_for_linux` könyvtárat tartalmazza. Lépj be, telepítsd az eszközt, majd ellenőrizd a verzióját:

```bash
cd upgrade_tool_v2.17_for_linux
sudo install -m 0755 upgrade_tool /usr/local/bin/upgrade_tool
sudo upgrade_tool -v
```

A várt verziókimenet:

```text
Upgrade Tool v2.17
```

### 3.2. A panel flash módba helyezése

1. Válaszd le a panelt az USB-ről.
2. Tartsd lenyomva a panel **BOOT** gombját.
3. Csatlakoztasd a panelt USB Type-C adatkábel segítségével a Linuxos géphez.
4. Engedd fel a BOOT gombot, amikor a panel flash módba lépett.
5. Ellenőrizd, hogy a Linux látja-e az USB eszközt:

```bash
lsusb
```

A Luckfox útmutató flash módú és normál üzemű USB-eszközfelismerési példákat is bemutat. A pontos azonosítást az [eredeti flash útmutatóban](https://wiki.luckfox.com/Luckfox-Pico-Plus-Mini/Flash-image/) ellenőrizd.

Virtuális gép esetén az USB-eszközt át kell adni a Linux vendégrendszernek. Ha a host operációs rendszer birtokolja az eszközt, az `upgrade_tool` nem fogja látni.

### 3.3. Firmware felírása

A kibontott artifactban található `update.img` fájl útvonalát add meg. Például:

```bash
sudo upgrade_tool uf \
  /teljes/eleresi/ut/work/luckfox-pico/output/image/update.img
```

A sikeres frissítés végén ezt a sort kell látnod:

```text
Upgrade firmware ok.
```

Amíg a program dolgozik, ne húzd ki a kábelt, és ne kapcsold le a panel tápellátását.

## 4. Első indítás és ellenőrzés

1. A frissítés sikeres befejezése után zárd be a flashprogramot.
2. Válaszd le az USB-kábelt.
3. Indítsd újra a panelt normál tápellátással.
4. Ellenőrizd a rendszer indulását, majd külön teszteld az Ethernetet, SSH-t, I²C3-at, watchdogot és a hangkimenetet.

A GitHub Actions build sikeres volt, és az image-fájlok, illetve az ARM binárisok ellenőrzése is sikerült. **Fizikai panelen történő boot- és perifériateszt még nem történt**, ezért az első indítás eredményét ellenőrizni kell.

## 5. Hibaelhárítás

- **A számítógép nem látja a panelt:** ellenőrizd, hogy az USB-kábel adatkábel-e, települt-e a Rockchip driver, illetve a BOOT gombot csatlakoztatás közben nyomtad-e le.
- **SocToolKit nem jelez Loader/MaskRom eszközt:** próbálj másik USB-portot/kábelt, ellenőrizd a Windows Eszközkezelőt és a driver telepítését.
- **Linux alatt az `lsusb` nem mutat új eszközt:** ellenőrizd a kábelt és – virtuális gép esetén – az USB passthrough beállítást.
- **A frissítés hibával leáll:** ne próbálj véletlenszerűen különálló image-eket írni. Mentsd el a hibakimenetet, és először a flash módot, USB kapcsolatot és a firmware-fájl sértetlenségét ellenőrizd.

## 6. Hivatalos források

- [Luckfox Pico Plus – Flash Image](https://wiki.luckfox.com/Luckfox-Pico-Plus-Mini/Flash-image/)
- [RK Driver Assistant és SocToolKit letöltési oldal](https://wiki.luckfox.com/Luckfox-Pico-RV1106/Downloads/)
- [SocToolKit v1.98 Windows csomag](https://files.luckfox.com/wiki/Luckfox-Pico/Software/SocToolKit_v1.98_20240705_01_win.zip)
- [Rockchip upgrade_tool v2.17 Linux csomag](https://wiki.luckfox.com/assets/files/upgrade_tool_v2.17-bfd48dcdba9fd8013872ca2abff19a8d.zip)
