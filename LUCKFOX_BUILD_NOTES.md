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


### DTS-vizsgálat – rögzített SDK commit

A felhasználó megerősítette, hogy a futó gyári Buildroot ugyanennek a Luckfox SDK-nak a gyári buildje. Ezért első körben nem szükséges külön firmware/SDK feltöltése; a forrás-DTS vizsgálata a rögzített upstream commiton történik.

Vizsgált fájlok a `824b817f889c2cbff1d48fcdb18ab494a68f69d1` commitból:
- `sysdrv/source/kernel/arch/arm/boot/dts/rv1103g-luckfox-pico-plus.dts`
- `sysdrv/source/kernel/arch/arm/boot/dts/rv1103-luckfox-pico-ipc.dtsi`
- `sysdrv/source/kernel/arch/arm/boot/dts/rv1103.dtsi`
- `sysdrv/source/kernel/arch/arm/boot/dts/rv1106-evb.dtsi`
- a board config: `project/cfg/BoardConfig_IPC/BoardConfig-SPI_NAND-Buildroot-RV1103_Luckfox_Pico_Plus-IPC.mk`

#### Hangútvonal – DTS alapján azonosítva

A `rv1103-luckfox-pico-ipc.dtsi` fájlban:
- `acodec_sound` node: `compatible = "simple-audio-card"`;
- kártyanév: `rv-acodec`;
- audio formátum: I²S;
- CPU DAI: `&i2s0_8ch`;
- codec DAI: `&acodec`;
- `&i2s0_8ch` státusza `okay`;
- `&acodec` státusza `okay`, kompatibilitását az RV1103 DTS `rockchip,rv1103-codec` értékre állítja;
- a codec `pa-ctl-gpios` tulajdonsága: `<&gpio1 RK_PA1 GPIO_ACTIVE_HIGH>`.

Az `rv1106-evb.dtsi` szintén engedélyezi az `i2s0_8ch` node-ot. A felhasználó megerősítette, hogy a panel alsó részén lévő TP hangkimenetet a gyári Buildroot firmware-rel már használja.

Következtetés: a saját firmware-ben ezt a gyári ASoC útvonalat kell megőrizni: I²S0 + belső RV1103 ACODEC + PA vezérlő GPIO1_A1. A TP pont pontos elektromos jelét és a tényleges kimeneti szintet a forrás-DTS önmagában nem azonosítja; a fizikai panelrajz vagy mérés szükséges hozzá.

#### I²C – forrás-DTS és futó rendszer közötti ellentmondás

A Pico Plus board DTS (`rv1103g-luckfox-pico-plus.dts`) kifejezetten ezt tartalmazza:
- `&i2c3 { status = "disabled"; clock-frequency = <100000>; };`
- `&i2c0 { status = "disabled"; clock-frequency = <100000>; };`

A közös IPC DTS ugyanakkor pinmuxot állít be:
- `&i2c3`: `pinctrl-0 = <&i2c3m1_xfer>`;
- `&i2c0`: `pinctrl-0 = <&i2c0m2_xfer>`.

Az RV1103 SoC DTS is beállítja az I²C3 pinmuxot, de ez nem írja felül a board DTS `status = "disabled"` értékét.

Ez ellentmond a felhasználó futó gyári Buildroot rendszerén mért ténynek: az `i2cdetect 3 -y` működik, és a 0x2c–0x2f címek válaszolnak.

A felhasználó pontosította, hogy az I²C3-at a gyári rendszer telepítése után ő maga engedélyezte a `luckfox-config` eszközzel. Ez megmagyarázza, miért aktív a futó rendszerben annak ellenére, hogy az SDK board DTS alapállapotban `disabled` értéket tartalmaz. A runtime DTB tehát a konfigurációs lépés után már az engedélyezett állapotot mutatja.

A korábbi buszszámozási vizsgálat alapján az `i2c-3` a `ff460000` címen lévő SoC I²C3 vezérlő. A státuszvizsgálat szerint az I²C3 és I²C4 egyaránt aktív a futó rendszerben. Az I²C4 engedélyezésének eredete még nem ismert.

Nem szükséges az I²C3-at újra engedélyezni a gyári konfigurációban; a saját Buildroot konfigurációban viszont gondoskodni kell arról, hogy a kívánt I²C3 státusz és pinmux megmaradjon. A `luckfox-config` által végzett módosítás pontos mechanizmusát (DTS/DTB módosítás, overlay vagy más konfigurációs fájl) még nem azonosítottuk.

A felhasználótól célzott runtime adatok szükségesek:
```sh
i2cdetect -l
cat /sys/bus/i2c/devices/i2c-3/name
readlink -f /sys/bus/i2c/devices/i2c-3/device/of_node
```
Ha az utolsó útvonal nem létezik, a sysfs adapter és az eszközfa kapcsolatát más módon kell felderíteni. A futó DTB másolata is hasznos lehet, ha elérhető:
```sh
ls -l /sys/firmware/fdt
```
A pontos buszazonosítást ezek alapján kell elvégezni, nem pusztán az `i2c3` névből.


### Következő vizsgálatok

1. A `luckfox-config` által végzett I²C3 engedélyezés pontos mechanizmusának feltárása; az I²C4 engedélyezési eredetének tisztázása.
2. Az I²S0 + RV1103 ACODEC hangútvonal megőrzése és a TP kimenet ellenőrzése.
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


#### I²C3 runtime azonosítás – felhasználói mérés

A gyári Buildroot rendszeren:
```text
i2c-3   rk3x-i2c   I2C adapter
i2c-4   rk3x-i2c   I2C adapter
```
Az `i2c-3` OF-node feloldása:
`/sys/firmware/devicetree/base/i2c@ff460000`.

Az SDK rögzített commitjának `rv1106.dtsi` fájlja ezt a node-ot egyértelműen így definiálja:
`i2c3: i2c@ff460000`, `reg = <0xff460000 0x1000>`, driver kompatibilitás: `rockchip,rv1106-i2c`.

Következtetés: a gyári rendszer `i2c-3` adaptere valóban az SDK DTS szerinti `i2c3` hardveres vezérlő. A buszszámozási bizonytalanság megszűnt. Az eredeti eltérés továbbra is fennáll: a vizsgált Pico Plus board DTS `&i2c3` node-ja `disabled`, de a futó rendszerben aktív és regisztrált.

Következő célzott runtime ellenőrzés:
```sh
for n in i2c@ff460000 i2c@ff470000; do
  echo "=== $n ==="
  if [ -f "/sys/firmware/devicetree/base/$n/status" ]; then
    tr -d '\\000' < "/sys/firmware/devicetree/base/$n/status"; echo
  else
    echo "(status property absent)"
  fi
done
```
A hiányzó `status` property a device tree-ben alapértelmezés szerint engedélyezett állapotot jelent. A runtime státusz és pinctrl további vizsgálata segít kideríteni, hogy a futó DTB eltér-e a forrás-DTS-től, vagy a státusz a bootfolyamat során módosul.


#### I²C runtime státusz – 2026-12-08

A felhasználó lefuttatta a runtime device tree státuszvizsgálatát:
```text
i2c@ff460000: okay
i2c@ff470000: okay
```

A korábbi sysfs mérés szerint:
- `i2c-3` → `/sys/firmware/devicetree/base/i2c@ff460000` → SoC I²C3;
- `i2c-4` → a `ff470000` címen lévő SoC I²C4 vezérlő.

Felhasználói pontosítás: az I²C3-at a gyári rendszer telepítése után a felhasználó a `luckfox-config` segítségével engedélyezte. Ez a forrás-DTS és runtime státusz közötti eltérés ismert magyarázata; nem kell többé firmware-verzió eltérésként vagy automatikus bootloader-módosításként kezelni.

Biztosan megállapítható:
- a gyári rendszerben az I²C3 és I²C4 runtime státusza egyaránt `okay`;
- az I²C3 engedélyezése a felhasználó által végzett `luckfox-config` beállítás eredménye;
- az I²C4 engedélyezésének eredete még nem ismert;
- a `luckfox-config` belső működését még meg kell vizsgálni, hogy a saját firmware-ben ugyanazt a kívánt állapotot reprodukáljuk.

A saját Buildroot konfigurációban az I²C3 engedélyezését és megfelelő pinmuxát explicit módon kell biztosítani. Az I²C4-et csak akkor kell bekapcsolni, ha a felhasználói igény vagy további hardveres vizsgálat indokolja.


#### `luckfox-config` működése – SDK forráskód alapján

A rögzített upstream SDK commitban (`824b817f889c2cbff1d48fcdb18ab494a68f69d1`) megvizsgáltuk:
- `project/cfg/BoardConfig_IPC/overlay/overlay-luckfox-config/usr/bin/luckfox-config`
- `project/cfg/BoardConfig_IPC/overlay/overlay-luckfox-config/etc/init.d/S99luckfoxconfigload`

Biztosan megállapítható a forráskódból:

1. Az I²C konfigurációt a `luckfox_i2c_app()` végzi.
2. Engedélyezéskor az overlay tartalma az adott vezérlőre `status = "okay"`, a kiválasztott `pinctrl-0` és a megadott `clock-frequency` tulajdonságokat állítja be.
3. Tiltáskor `status = "disabled"` kerül be, és a pinctrl mezőt üresen hagyja.
4. A `luckfox_dtbo_overlay()` a `dtc` segítségével DTBO-t fordít, majd a Linux configfs Device Tree overlay interfészén tölti be:
   `/sys/kernel/config/device-tree/overlays/<overlay_node>/dtbo`, majd `status=1`.
5. A kiválasztott I²C mód és sebesség az `/etc/luckfox.cfg` fájlba kerül.
6. Az `S99luckfoxconfigload` indítószkript a rendszerindításkor meghívja a `luckfox-config load` parancsot, amely az `/etc/luckfox.cfg` tartalma alapján ismét létrehozza az overlayeket.

A Luckfox hivatalos konfigurációs dokumentációja ugyanezt írja le: a `luckfox-config` dinamikus Device Tree mechanizmust használ, az `/etc/luckfox.cfg` tárolja a konfigurációt, és a betöltés automatikusan megtörténik a rootfs indulásakor. A dokumentáció külön kiemeli, hogy a konfiguráció a gyári/alap Device Tree-re épül, ezért módosított DTS mellett a funkciók működését külön ellenőrizni kell.

Fontos pontosítás: a `luckfox-config` nem pusztán az `/etc/luckfox.cfg` fájl módosításával kapcsolja be az I²C-t. Az interaktív beállításkor tényleges DT overlayt tölt be, a cfg fájl pedig az induláskori visszaállításhoz szükséges állapotot tárolja.

A Luckfox Pico Plus pin-diagramja az I²C3 M1 alternatív funkciót a következő lábakhoz rendeli:
- SDA: GPIO1_D2
- SCL: GPIO1_D3

Az SDK kódja az engedélyezésnél alapértelmezésként 5 000 000 Hz értéket használ, ha a cfg-ben nincs megadott sebesség; a felhasználó konkrét beállított sebességét a saját `/etc/luckfox.cfg` fájljából kell ellenőrizni. A tényleges buszsebességet a hardver és a driver korlátai is befolyásolják.

A saját firmware-ben elsődlegesen a natív DTS-ben kell reprodukálni a szükséges állapotot (I²C3 `okay`, I²C3 M1 pinmux), nem szükséges a teljes `luckfox-config` futtatókörnyezetet beépíteni csak az I²C3 miatt.

A felhasználó gyári rendszere alapján még szükséges mérés:
```sh
echo '=== /etc/luckfox.cfg ==='
cat /etc/luckfox.cfg
echo '=== aktív overlayek ==='
ls -la /sys/kernel/config/device-tree/overlays/
echo '=== i2c3 runtime node ==='
ls -la /sys/firmware/devicetree/base/i2c@ff460000/
```
Ezekből megállapítható a mentett I²C3 mód/sebesség, az overlay neve, és a runtime node tényleges tulajdonságai. Az I²C4 eredete továbbra sem ismert.


#### I²C3 M1 – a felhasználó által megadott runtime konfiguráció – 2026-12-08

A gyári Luckfox rendszeren a felhasználó megadta az alábbi /etc/luckfox.cfg tartalmat:
```ini
SPI0_M0_CS_ENABLE=1
SPI0_M0_MODE=1
I2C3_M1_STATUS=1
I2C3_M1_SPEED=400000
USB_MODE=peripheral
```

A configfs overlay könyvtárban az aktív overlay neve: i2c3m1.

Az I²C3 runtime Device Tree node: /sys/firmware/devicetree/base/i2c@ff460000/. A node könyvtárában jelen van a clock-frequency, pinctrl-0, pinctrl-names és status tulajdonság. A tulajdonságok értékét a bemutatott ls -la kimenet nem dekódolja; ezért a ténylegesen betöltött DT clock-frequency érték külön olvasással még ellenőrizhető. A cfg viszont egyértelműen 400 000 Hz értéket tárol.

Megerősített konfiguráció:
- I²C3 M1 mód engedélyezve: I2C3_M1_STATUS=1;
- mentett sebesség: I2C3_M1_SPEED=400000 (400 kHz);
- aktív overlay: i2c3m1;
- a korábban azonosított M1 pinmux: SDA GPIO1_D2, SCL GPIO1_D3;
- a runtime vezérlő az i2c@ff460000 node, amely az SDK DTS-ben az I²C3.

Következtetés a saját firmware-hez:
- Az I²C3-at engedélyezni kell.
- Az M1 pinmuxot kell kiválasztani (GPIO1_D2 SDA, GPIO1_D3 SCL).
- A Device Tree clock-frequency kiinduló értéke 400000 legyen, hogy a gyári, felhasználó által beállított konfigurációt reprodukálja.
- A tényleges buszsebességet a saját firmware bootja után méréssel/driver-adatokkal kell ellenőrizni; a cfg érték önmagában a konfigurációs szándékot igazolja, nem oszcilloszkópos buszsebesség-mérést.
- Az I²C4 jelenléte a gyári runtime-ban továbbra sem indokolja automatikusan az I²C4 bekapcsolását a saját firmware-ben.

A korábban kért /etc/luckfox.cfg, overlay-lista és I²C3 node-lista lekérdezés ezzel teljesült. Következő lépés az I²C3 M1 beállításának megtervezése a saját DTS-ben, majd a pontos diff bemutatása jóváhagyásra.

#### Saját DTS módosítás előkészítése – I²C3 M1 / 400 kHz – 2026-12-08

A rögzített SDK commitban ismét ellenőriztük a teljes DTS include láncot:
- rv1103g-luckfox-pico-plus.dts
- rv1103-luckfox-pico-ipc.dtsi
- rv1103.dtsi

A közös IPC DTS-ben az I²C3 M1 pinmux már definiált és hozzárendelt:
```dts
&i2c3 {
    pinctrl-names = "default";
    pinctrl-0 = <&i2c3m1_xfer>;
};
```

A Pico Plus board DTS ezt követően az I²C3 node-ot letiltja és 100 kHz-et állít be:
```dts
&i2c3 {
    status = "disabled";
    clock-frequency = <100000>;
};
```

Ezért a saját firmware-hez nem kell új pinmux definíciót hozzáadni. A szükséges DTS változtatás kizárólag:
- status: disabled → okay;
- clock-frequency: 100000 → 400000.

A saját repo jelenlegi bootstrap-szkriptje csak a board configot és Buildroot defconfigot másolja be; kernel patch-et még nem alkalmaz. A javasolt reprodukálható megoldás egy kis kernel patch a patches/kernel könyvtárban, amelyet a bootstrap-szkript a rögzített SDK checkouton git apply segítségével alkalmaz. Ezt a patch-et és a bootstrap módosítást még nem commitoltuk és nem alkalmaztuk; előbb a felhasználó jóváhagyása szükséges.

A ténylegesen betöltött runtime DT tulajdonságok numerikus ellenőrzésére később kérhető:
```sh
od -An -tu4 /sys/firmware/devicetree/base/i2c@ff460000/clock-frequency
```
A device tree property big-endian cellként van tárolva, ezért a host byte order szerinti od kimenet értelmezésénél endianitásra figyelni kell; biztosabb megoldás a dtc/dtc -I fs dekódolás, ha elérhető. A cfg 400000 értéke már ismert, de ez a lekérdezés külön ellenőrizné a runtime DT értékét.

#### Jóváhagyott I²C3 M1 kernel patch elkészült – 2026-12-08

A felhasználó jóváhagyta az I²C3 M1 400 kHz-es beállítását és a bootstrap automatizálását. A módosítások a main ágon elkészültek:
- Új patch: patches/kernel/0001-rv1103-pico-plus-enable-i2c3-m1-400khz.patch
- Bootstrap módosítás: scripts/bootstrap-sdk.sh a patch meglétét ellenőrzi, majd git apply --check után alkalmazza.
- Patch dokumentáció: patches/README.md frissítve.

A patch a rögzített upstream DTS-ben a következő módosítást végzi:
- I²C3 status: disabled → okay;
- clock-frequency: 100000 → 400000.

A pinmux nem változik: a közös IPC DTS-ben már i2c3m1_xfer van hozzárendelve (M1, SDA GPIO1_D2, SCL GPIO1_D3). I²C0 és I²C4 változatlan.

Commitok:
- 9c534e4145c06fe3572abd10cb1a116eb2bdc3be – patch létrehozása;
- da8e63fe701600d2528b5010d9d28ce61893131c – bootstrap automatizálás;
- 1a9b9c7d362c0353c9b738a39194cae6a1fb056e – patch hunk sorszámának igazítása a rögzített upstream forráshoz (I²C3 blokk 73. sor);
- 0959206f19e1a659e0ec9e4334b9eb0662ab9f30 – patch dokumentáció.

Fontos validációs státusz: a GitHubon a fájlok commitolva vannak, de a patch tényleges git apply --check és git apply futtatása a felhasználó helyi SDK-ján még nem történt meg. A bootstrap következő futtatása ezt automatikusan elvégzi. Build vagy target teszt még nem történt.

#### Buildroot 2023.02.6 csomagszimbólumok és toolchain-függőségek ellenőrzése – 2026-12-08

A pontos upstream buildroot/buildroot 2023.02.6 tag Config.in fájljaiból ellenőrizve:
- BR2_PACKAGE_MOSQUITTO létezik. A BR2_PACKAGE_MOSQUITTO_BROKER alopció default y; a Mosquitto MMU-t és dinamikus library-t igényel.
- BR2_PACKAGE_MC létezik; függőségei: BR2_USE_WCHAR, BR2_TOOLCHAIN_HAS_THREADS, BR2_USE_MMU. A saját defconfig WCHAR-t engedélyez. A custom uClibc external toolchain Buildroot opciójában a threads default y, ha nincs felülírva.
- BR2_PACKAGE_I2C_TOOLS létezik; függősége BR2_PACKAGE_BUSYBOX_SHOW_OTHERS, amely a saját defconfigban már y.
- BR2_PACKAGE_MAKE létezik.
- BR2_PACKAGE_BINUTILS létezik; a target binutils opció WCHAR-t igényel.
- A kernel defconfigban CONFIG_I2C_CHARDEV=y.
- A Buildroot 2023.02.6 upstream forrásban nincs package/tcc/Config.in.
- A GCC Buildroot opciók a host/toolchain buildet kezelik; nincs egyszerű target GCC csomagopció, amely natív GCC-t telepítene a rootfs-be. Natív GCC-hez egyedi megoldás kellene, várhatóan jelentős mérettel.

A jelenlegi defconfigban BR2_PACKAGE_BUSYBOX_SHOW_OTHERS=y és BR2_TOOLCHAIN_EXTERNAL_WCHAR=y. A custom uClibc external toolchain threads támogatásának alapértelmezése Buildroot 2023.02.6-ban y. A tényleges dinamikus linkelési képességet a külső toolchain ellenőrzésével/builddel még igazolni kell.

A csomagok bekapcsolása még nem történt meg. A docs/PACKAGES.md frissült a pontos szimbólumokkal, függőségekkel és a natív GCC/TCC korlátaival. Következő lépés: a Mosquitto, mc és i2c-tools defconfig-módosítás diffjének előkészítése, majd jóváhagyás kérése; build után rootfs méretmérés.

A patch fájl hunk-fejlécét a forrás 73. sorához igazítottuk, és a régi/új hunk sorainak számát is ellenőriztük (7/7). A fájl GitHubon frissítve; tényleges `git apply --check` továbbra is csak a tiszta SDK munkapéldányban lesz véglegesen igazolható.


#### Csomagfüggőségi láncok részletes ellenőrzése – 2026-12-08

A Buildroot 2023.02.6 pontos receptjeiből további megállapítások:
- Midnight Commander: `libglib2` függőség kötelező. Ha nincs ncurses kiválasztva, a Config.in S-Langot választ. A libglib2 libffi, PCRE1 és zlib függőséget is kiválaszt; a jelenlegi defconfig PCRE2-t tartalmaz, ez nem helyettesíti a PCRE1 csomagot. Az mc ezért több függőséget hoz be, mint az mc bináris önmagában.
- Mosquitto: 2.0.18. A TLS támogatást a Buildroot recept csak `BR2_PACKAGE_OPENSSL=y` esetén kapcsolja be; a defconfigban meglévő GNUTLS nem kapcsolja be ezt az opciót. cJSON, c-ares és libwebsockets opcionálisak, jelenleg nem szükségesek a broker alapfunkciójához. A broker MMU-t és dinamikus library-ket igényel.
- i2c-tools: a Python3 engedélyezése miatt a Buildroot recept a py-smbus modult is fordítja/telepíti.
- A tényleges target méretet továbbra sem lehet a forráskódból pontosan megállapítani; a Buildroot build után a `du`/target könyvtár és az UBIFS image mérete lesz mérvadó.

A csomagok továbbra sincsenek bekapcsolva a defconfigban. A docs/PACKAGES.md a függőségi láncokkal és méretkockázatokkal frissült.


#### Watchdog DTS státusz ellenőrzése – 2026-12-08

A rögzített upstream commit `824b817f889c2cbff1d48fcdb18ab494a68f69d1` forrása alapján:
- `rv1106.dtsi` definiálja a `wdt: watchdog@ff5a0000` node-ot;
- kompatibilitás: `rockchip,rv1106-wdt`, `snps,dw-wdt`;
- regiszter: `0xff5a0000 0x100`;
- clock-names: `tclk`, `pclk`;
- órajelek: `TCLK_WDT_NS`, `PCLK_WDT_NS`;
- IRQ: GIC SPI 46;
- a node alapértelmezett státusza `disabled`.
A Pico Plus board DTS-ben nincs `&wdt` override, és a vizsgált EVB DTS sem kapcsolja be. A kernel defconfigban `CONFIG_WATCHDOG=y` és `CONFIG_DW_WATCHDOG=y`, de a DTS node engedélyezése nélkül ettől még nem garantált a `/dev/watchdog`.

Javasolt külön DTS módosítás:
```dts
&wdt {
    status = "okay";
};
```
Ezt még nem alkalmaztuk, mert új kernel konfigurációs változtatás; külön felhasználói jóváhagyást igényel. A meglévő I²C3 patchhez hozzáadható, vagy külön patchként kezelhető.

A board DTS-ben az Ethernet `&gmac { status = "okay"; };` már engedélyezett.

A `docs/HARDWARE.md` frissítve: a korábban nyitott I²C DTS/runtime eltérés már megoldottként szerepel (I²C3 M1, 400 kHz), a watchdog DTS hiányossága pedig új nyitott feladatként.


---

## Legfrissebb jóváhagyott konfigurációs állapot – 2026-12-08

A felhasználó jóváhagyta a Mosquitto broker, Midnight Commander, i2c-tools és a hardveres watchdog DTS engedélyezését. Az alábbi állapot a korábbi, még jóváhagyásra váró bejegyzéseket felülírja.

### Buildroot defconfig módosítás

A `config/buildroot/luckfox_pico_defconfig` végére bekerült:

```make
# MQTT broker and local administration tools
BR2_PACKAGE_MOSQUITTO=y
BR2_PACKAGE_MOSQUITTO_BROKER=y
BR2_PACKAGE_MC=y
BR2_PACKAGE_I2C_TOOLS=y
```

A konfigurációs opciókat a Buildroot 2023.02.6 upstream forrásban korábban ellenőriztük. A függőségi láncok és méretkockázatok a `docs/PACKAGES.md` fájlban vannak dokumentálva:
- MC → libglib2, S-Lang (ha nincs ncurses), libffi, PCRE1, zlib;
- Mosquitto TLS nem kapcsolódik be automatikusan a jelenlegi GNUTLS miatt; a Buildroot recept OpenSSL opciót vár;
- i2c-tools a Python3 miatt py-smbus modult is telepíthet.

A csomagok bekerültek a defconfigba, de még nem futott Buildroot konfigurációfrissítés vagy teljes build. A tényleges függőségek, toolchain kompatibilitás és rootfs-helyigény build után igazolandó.

### Watchdog DTS patch

Új fájl:
`patches/kernel/0002-rv1103-pico-plus-enable-watchdog.patch`

A patch a Pico Plus board DTS végén hozzáadja:

```dts
&wdt {
    status = "okay";
};
```

A watchdog node definícióját az upstream `rv1106.dtsi` tartalmazza, alapállapota disabled. A kernel defconfigban már `CONFIG_WATCHDOG=y` és `CONFIG_DW_WATCHDOG=y`; a board DTS engedélyezése egészíti ki ezt.

### Bootstrap módosítás

A `scripts/bootstrap-sdk.sh` most két patch-et kezel:
1. `0001-rv1103-pico-plus-enable-i2c3-m1-400khz.patch`
2. `0002-rv1103-pico-plus-enable-watchdog.patch`

Előbb mindkét patch fájl meglétét és `git apply --check` alkalmazhatóságát ellenőrzi. Csak akkor kezdi el bármelyik alkalmazását, ha mindkét ellenőrzés sikeres. Ez megakadályozza, hogy a második patch hibája esetén az első már félig módosítsa az SDK-t.

### Ellenőrzési státusz

- A Buildroot defconfig módosítása GitHubon commitolva.
- A watchdog patch és bootstrap módosítás GitHubon commitolva.
- A két kernel patch hunkját egy helyi, a rögzített upstream DTS-ből rekonstruált tesztfájlon `git apply --check` és `git apply` segítségével ellenőriztük; mindkettő tisztán alkalmazható egymás után.
- Ez a teszt nem helyettesíti a tiszta, teljes SDK checkouton végzett bootstrap tesztet.
- A teljes SDK bootstrap, a vendor Buildroot build, az UBIFS méretmérés és a hardveres boot/runtime teszt még nem történt meg.
- A watchdog tényleges működését csak boot után, `/dev/watchdog*`, kernel log és biztonságos timeout-teszt alapján tekintjük igazoltnak.

### Módosítások commitjai

- `53ac6b1af74aab5ef2705aa00b4f06216c368fdf` – watchdog patch hozzáadása;
- `b05d1b5f02bd9eac7427fddaf40ac76d7f0c9206` – Mosquitto, MC, i2c-tools defconfig opciók;
- `2c55f9517a891479d8b45cb9de64ea7ebc887eb7` – bootstrap két patch-es ellenőrzése és alkalmazása;
- `e71ae2da13b08b478ddb137489b411085f410594` – watchdog patch trailing whitespace javítása;
- `6af6211b4f8dcc5099eb91c860d3b455a956e4a5` – patches README;
- `4fa38bf5aa3f44c82d978d74045853d85832710a` – csomagállapot dokumentáció;
- `b05fd0c7e3f9920d805bb47603de565fb0b384b3` – hardver dokumentáció;
- `7c39f7f0dfc0bd5e4287de0c8d625847def32180` – fő README;
- `ebf41c90cebfde5ce05f67bb7ef5c7858636b7ab` – build útmutató.

### Következő munka

1. A bootstrap teljes tesztje tiszta SDK checkouton, rögzített commiton.
2. Buildroot `olddefconfig` / konfigurációs log ellenőrzése: minden négy jóváhagyott opció ténylegesen aktív-e, és nincs-e toolchain-függőségi figyelmeztetés.
3. Teljes firmware build.
4. Rootfs target méret és UBIFS image méret ellenőrzése a 85 MB partícióhoz.
5. Boot után Ethernet, SSH, Mosquitto, mc, I²C3 és watchdog runtime teszt.
6. Audio kimenet ellenőrzése a már ismert I²S0 + RV1103 ACODEC útvonalon.
7. Natív C fejlesztői lehetőség külön vizsgálata; natív GCC helyett egyelőre cross-compile marad az alapértelmezett javaslat.


Kiegészítő helyi ellenőrzés:
- A GitHubon tárolt aktuális `scripts/bootstrap-sdk.sh` tartalmával megegyező script Bash szintaxisellenőrzése (`bash -n`) sikeres.
- A két kernel patch egymás utáni `git apply --check` és `git apply` tesztje egy helyi teszt-repóban sikeres volt, amely a rögzített upstream DTS érintett sorait és sorszámait rekonstruálta.
- Ez továbbra sem teljes SDK checkouton végzett teszt; a valódi bootstrap csak a felhasználó hostján, tiszta SDK célkönyvtárba történő klónozáskor lesz véglegesen ellenőrizve.


---

## Újonnan feltöltött ZIP – vizsgálat függőben (2026-12-08)

A `main` gyökérkönyvtárában megjelent egy `pico.zip` nevű fájl:
- Git blob: `f604dbc10a4d1de062681c5c7d407bd939f0ab20`
- méret: 1,101,585 bájt;
- a fájl jelen van a GitHub repóban, de a GitHub szöveges fájlolvasója bináris ZIP-ként nem tudja dekódolni.

A GitHub connector base64-ként vissza tudja adni a ZIP-et, de ebben a munkamenetben a bináris tartalmat nem tudtam átadni a ZIP-kicsomagoló környezetnek. Ezért a ZIP tartalmáról még nincs állítás, és semmilyen fájl nem lett belőle beépítve a firmware buildbe.

Következő lépés: a felhasználó töltse fel közvetlenül a `pico.zip` fájlt a beszélgetésbe. Ezután teljes tartalomjegyzék, fájltípusok, buildrendszer/SDK eltérések és függőségek vizsgálata szükséges. A tényleges integrációs módosítások előtt diffet és integrációs tervet kell bemutatni jóváhagyásra.


---

## Külső fájlok feltöltése és első műszaki vizsgálata – 2026-12-08

A felhasználó javította a feltöltést. Az `external/` könyvtár most már elérhető a GitHub `main` ágon:
https://github.com/kohalmi666/teszt/tree/main/external

### Tartalomjegyzék

- `external/README.md` – Karinthy hangmodul és helyi MQTT-broker működési/telepítési leírása.
- `external/telepit.sh` – BusyBox `sh` telepítő, amely a binárisokat `/userdata/bin` alá másolja, konfigurációkat és init scripteket telepít, majd újraindítja a szolgáltatásokat.
- `external/bin/`:
  - `hangd` (739,632 bájt a Git tree metaadata szerint; base64 API dekódolásban 739,632 bájt)
  - `mosquitto` (276,452 bájt a tree szerint; base64 dekódolásban 276,453 bájt – a GitHub metadata és dekódolt tartalom közötti 1 bájtos eltérés további ellenőrzést igényel)
  - `mosquitto_pub`, `mosquitto_sub`
  - `tinyplay`, `tinymix`, `tinypcminfo`
  - `ca.pem` (234,072 bájt), `teszt_1k.wav` (960,044 bájt), `VERZIOK.txt`.
- `external/hangd/`: `hangd.c`, `hang_logika.h`, `hangd.conf`, `S95hangd`.
- `external/mosquitto/`: `S94mosquitto`, `mosquitto.conf`, `bridge.conf.minta`, `passwd.minta`, `temak.katalogus`.

A könyvtárban jelenleg nincs `minimp3.h`, noha a `hangd.c` `#include "minimp3.h"` sort és `MINIMP3_IMPLEMENTATION` makrót használ. A forrásból hiányzó fejléc a jelenlegi Git tree alapján build-blokkoló; a verziófájl megadja a minimp3 commitazonosítóját, de a pontos forrást/fejlécet külön be kell szerezni vagy a hiányzó fájlt fel kell tölteni. A README által hivatkozott tesztek, hostoldali feltöltő/fordító scriptek és a hardverbekötési leírás sem szerepelnek az `external/` jelenlegi fájafájában.

### Binárisok architektúrája

A GitHub base64 fájlletöltéséből az ELF fejlécek dekódolva:
- minden vizsgált futtatható ELF32, little-endian, `ET_EXEC`;
- `e_machine=40` (ARM);
- a VERZIOK fájl szerint a build compiler `arm-rockchip830-linux-uclibcgnueabihf-gcc`, GCC 8.3.0.

Ez architektúra szinten illeszkedik a Luckfox Pico Plus ARM/uClibc toolchain céljához, de a tényleges ABI, dinamikus loader és `DT_NEEDED` függőségek még nincsenek teljesen ellenőrizve. A fájlok targeten való futását ezért nem tekintjük igazoltnak.

### Hangmodul – funkció és függőségek

A `hangd.c` forrásából:
- HTTP szolgáltatás alapértelmezett 80-as porton;
- kötelező tokenes kérés-hitelesítés (üres token esetén a kéréseket elutasítja);
- I²C busz 3 alapértelmezéssel, MCP4451/MCP4461 digitális potméterek vezérlésére;
- ALSA/TinyALSA kimenet, `tinyplay`/mixer vezérléssel;
- MP3 dekódolás minimp3 segítségével;
- HTTP/HTTPS rádió és AI-bemondás letöltés;
- Mbed TLS 3.x API-kat használ;
- opcionális `/dev/watchdog` kezelés, a mellékelt configban `watchdog=0`;
- állapot-/eseményütemező logika külön `hang_logika.h` fájlban.

A forrás közvetlen include-függőségei között szerepel a Linux I²C chardev, TinyALSA, Mbed TLS és a hiányzó minimp3 fejléc. A jelenlegi Buildroot defconfigban:
- I²C tools és a kernel I²C chardev már engedélyezett;
- CA certificates már engedélyezett;
- GNUTLS engedélyezett, de Mbed TLS csomag nincs megadva;
- TinyALSA csomag nincs még azonosítva/engedélyezve;
- a jelenlegi Mosquitto Buildroot csomag 2.0.18-at épít, míg a külső bináris 2.0.20-as.

A hangd új Buildroot csomagként történő fordításához Mbed TLS 3.6.2 és TinyALSA kompatibilis forrás/build szükséges, vagy igazolni kell, hogy a forrás API-kompatibilis a Buildroot által biztosított verziókkal. A verziófájlban szereplő Mbed TLS v3.6.2 önmagában nem bizonyítja, hogy a jelenlegi Buildroot csomag ezt a verziót szolgáltatja.

### Mosquitto és telepítő – integrációs kockázatok

A külső csomag egy külön, előre fordított Mosquitto 2.0.20 binárist és kliensprogramokat tartalmaz. Ezzel párhuzamosan a saját Buildroot defconfig már bekapcsolja a Mosquitto 2.0.18 csomagot. Mindkét példány beépítése névütközést, duplikált helyigényt és eltérő library/konfigurációs útvonalakat okozhat. A javasolt irány a Buildrootból fordított Mosquitto verzió megtartása vagy tudatos, egységes verzióra váltás; a külső binárisokat nem szabad vakon a rootfs-be másolni.

A külső `mosquitto.conf`:
- 1883/TCP listener;
- anonymous hozzáférés tiltva;
- jelszófájl: `/userdata/mosquitto/passwd`;
- `user root` beállítás;
- persistence kikapcsolva;
- `include_dir /userdata/mosquitto/conf.d`;
- logolás `/tmp` alá és memória/queue korlátok.

A `passwd.minta` sima szöveges `felhasznalo:jelszo` formátumot ír le, ami a TLS nélküli egyedi binárishoz tartozó külön megoldás. Ezt nem szabad automatikusan átvenni a Buildroot Mosquitto csomaghoz; ellenőrizni kell, hogy a Buildroot verzió milyen jelszófájl-formátumot és `mosquitto_passwd` segédprogramot biztosít. A jelszófájl jogosultsága 0600-ra van állítva.

A `telepit.sh` telepítési modellje jelenleg nem alkalmas közvetlen Buildroot integrációra:
- futó eszközön, utólag másolja a binárisokat `/userdata/bin` alá;
- az init scripteket közvetlenül `/etc/init.d` alá telepíti;
- Mosquitto konfigurációt minden futtatáskor felülír;
- a hangd konfigurációt csak első telepítéskor másolja;
- külső, nem része ennek a repónak a host oldali `tools/pico/pico_feltolt.sh` scriptet feltételezi.

Buildroot firmware-ben ezek helyett a programokat csomagként vagy rootfs overlayként, a konfigurációkat pedig megfelelő overlay/default-konfigurációként kell telepíteni. A felhasználói adatokat (`passwd`, bridge jelszó, hangd token) nem szabad a firmware image-be beégetni.

### Biztonsági és üzemeltetési megjegyzések

- A `hangd.conf` tokenje jelenleg üres; a program kódja ezt hibás/tiltott állapotként kezeli. Éles telepítés előtt egyedi token szükséges.
- A HTTP szerver minden interfészen figyel, alapértelmezett portja 80; a token titkosítása TLS nélkül hálózaton nem védett. Csak megbízható LAN-on vagy külön védett hálózati szegmensben használható, vagy TLS/reverse proxy szükséges.
- A Mosquitto listener 1883-on TLS nélkül működik; a jelszó és az MQTT adatforgalom a hálózaton titkosítatlan.
- A `bridge.conf.minta` placeholder távoli címet/jelszót tartalmaz; valós titkot nem szabad commitolni.
- A hangd configban a watchdog alapból ki van kapcsolva; a watchdog bekapcsolása csak stabil teszt után jöhet szóba.
- A `telepit.sh` rootként futó, destruktív konfiguráció-felülírásokat tartalmaz (Mosquitto fő config); Buildroot overlayre átültetve ezeket külön kell kezelni.

### Előzetes integrációs javaslat – még nem alkalmazva

1. A `hangd`-t saját Buildroot package-ként kell fordítani, nem a mellékelt bináris másolásával.
2. Be kell szerezni/hozzá kell adni a hiányzó `minimp3.h` forrást, és rögzíteni kell annak licencét/verzióját.
3. Ellenőrizni kell a Buildroot 2023.02.6 Mbed TLS és TinyALSA csomagverzióit, konfigurációs opcióit és API kompatibilitását; szükség esetén vendorolt, verziórögzített külső package.
4. A Mosquitto esetén a meglévő Buildroot 2.0.18 csomagot kell elsődlegesnek tekinteni, és a konfigurációt/initet ehhez igazítani; a 2.0.20 bináris csak akkor válthatja fel, ha a felhasználó ezt kifejezetten kéri és a függőségek igazoltak.
5. A `tinyplay`, `tinymix`, `tinypcminfo` helyett a Buildroot TinyALSA csomag által telepített eszközöket kell használni, ha a verzió és opciók megfelelnek.
6. A hangd config, Mosquitto config, init scriptek és CA tanúsítványok overlay/package fájlként kerüljenek a rootfs-be; jelszó/token/bridge beállítások első boot vagy manuális provisioning során jöjjenek létre.
7. A WAV tesztfájl ne kerüljön a végleges firmware-be automatikusan; maradjon külön teszt/deploy adat.
8. Build előtt ellenőrizni kell az összes bináris `DT_NEEDED` és interpreter függőségét, majd build után rootfs méretet mérni a 85 MB-os partícióhoz.

### Állapot

- A GitHub `main` ágon az `external/` tartalma beolvasva és első körben elemezve.
- A hét előre fordított ELF bináris ARM ELF32 little-endian, e_machine ARM.
- Forrás- és konfigurációs elemzés megtörtént; teljes függőségvizsgálat és build még nem.
- Semmilyen fájl nem lett beépítve a Buildroot konfigurációba, rootfs overlaybe vagy SDK-ba.
- Konfiguráció/kód módosítása előtt konkrét diffet és integrációs tervet kell bemutatni, majd jóváhagyást kérni.


---

## Új SDK-artifactok a main ágon – 2026-12-08 (commit 1b40ddb8)

A felhasználó új commitot tett a `main` ágra:
- commit: `1b40ddb8c80f6c0e1318b960d6b12a446902fdf1`
- üzenet: `pico SDK`
- időpont: 2026-12-08 08:00:20 UTC.

A commit új `external/sdk/` tartalmat ad hozzá. A commit fájllistája többek között:
- `external/sdk/hangd_0_1.tar`
- `external/sdk/pico_bin.tar` és `pico_bin.tar.gz`
- `external/sdk/mbed_arm/` alatt számos Mbed TLS objektumfájl és `libmbed.a`
- `external/sdk/out/` alatt előre fordított hangd, Mosquitto és TinyALSA eszközök, config, init script, CA és WAV.

### Tar archívumok ellenőrzése

A GitHub main ágról letöltött base64 blobokból a TAR fejlécek dekódolásával az alábbi tartalomjegyzékek készültek:

`external/sdk/hangd_0_1.tar` (153 600 bájt):
- `hangd` – 145 392 bájt, előre fordított bináris
- `hangd.conf` – 1 311 bájt
- `S95hangd` – 736 bájt
- `VERZIOK.txt` – 210 bájt

Ez az archívum nem tartalmazza a hangd C forrását, és nem tartalmazza a `minimp3.h` fejlécet sem.

`external/sdk/pico_bin.tar` (2 959 360 bájt):
- `teszt_1k.wav` – 960 044 bájt
- `hangd` – 731 440 bájt
- `S95hangd` – 736 bájt
- `ca.pem` – 240 216 bájt
- `hangd.conf` – 1 043 bájt
- `mosquitto_sub` – 194 476 bájt
- `tinyplay` – 120 712 bájt
- `mosquitto_pub` – 186 252 bájt
- `tinymix` – 120 760 bájt
- `mosquitto` – 276 452 bájt
- `VERZIOK.txt` – 281 bájt
- `tinypcminfo` – 116 616 bájt

A TAR listázás igazolja az archívumok fájlneveit és méreteit, de a binárisok ABI/loader/DT_NEEDED függőségeit, illetve a targeten történő futást még nem.

### Verzióeltérés és integrációs következmény

Az újonnan commitolt `external/sdk/out/VERZIOK.txt` a korábbi SDK-artifactokhoz ezt rögzíti:
- hangd 0.2 (70b2847)
- minimp3 commit 48e3a08
- Mbed TLS v3.6.2
- TinyALSA commit a7cd26a
- Mosquitto 2.0.20, TLS nélkül
- ARM Rockchip uClibc hard-float GCC 8.3.0 toolchain.

A commitban szereplő `external/sdk/hangd_0_1.tar` archívum és a jelenlegi `external/hangd/hangd.c` forrás nem tekinthető automatikusan azonos verziónak. A `pico_bin.tar` és az `external/sdk/out/` binárisok szintén előre fordított kiadási artifactok, nem Buildroot csomagforrások.

A korábban rögzített hiányzó `minimp3.h` problémát az új commit önmagában nem oldja meg: a vizsgált TAR-archívumok egyike sem tartalmazza ezt a fejlécet, és az új commit fájllistájában sem szerepel külön `minimp3.h`.

Az `external/sdk/mbed_arm/*.o` és `libmbed.a` megléte arra utal, hogy a Mbed TLS-t korábban külön ARM libraryként fordították, de ezek az objektumok nem helyettesítik a Buildroot csomag integrációját. A pontos ABI, konfigurációs header, linker-függőségek és licenc/forrás megfelelőség további vizsgálatot igényel.

### Következő lépések

1. A `external/sdk/out/VERZIOK.txt` és a teljes jelenlegi `external/hangd/hangd.c` verziószintű összevetése.
2. A `pico_bin.tar.gz` tartalmának és a két előre fordított `hangd` bináris eltéréseinek ellenőrzése.
3. Az új binárisok ELF `PT_INTERP`, `DT_NEEDED`, ARM EABI és hard-float attribútumainak ellenőrzése.
4. A Mbed TLS objektumkönyvtár és a Buildroot 2023.02.6 Mbed TLS csomag közötti különbség feltárása; az objektumfájlok automatikus átvétele nem javasolt.
5. A `minimp3.h` hiánya továbbra is nyitott kérdés.
6. Csak az elemzés után készülhet konkrét Buildroot package/overlay diff; módosítás továbbra is csak felhasználói jóváhagyás után történhet.

Állapot: az új commitot és a két TAR tartalomjegyzékét ellenőriztük. Sem build-konfiguráció, sem forráskód, sem overlay nem módosult.


---

## Külső binárisok forrásból fordíthatósága – Buildroot 2023.02.6 vizsgálat – 2026-12-08

A felhasználó pontosította a célt: az `external/bin/` alatt jelenleg tárolt futtatható programokat később saját forrásból, reprodukálhatóan újra lehessen fordítani a Luckfox Pico Plus ARM/uClibc targetjére. A firmware-integrációt ezért eleve fordítható forráscsomagokra kell alapozni; a jelenlegi ARM binárisok csak referencia-artefactok, nem lehetnek a build bemenetei.

### Az external/bin tényleges tartalma

A main ágon az `external/bin/` alatt hét futtatható program található:
- `hangd` – 739 632 bájt;
- `mosquitto` – 276 452 bájt;
- `mosquitto_pub` – 186 252 bájt;
- `mosquitto_sub` – 194 476 bájt;
- `tinyplay` – 120 712 bájt;
- `tinymix` – 120 760 bájt;
- `tinypcminfo` – 116 616 bájt.

A könyvtárban további adatok:
- `ca.pem` – CA tanúsítványcsomag, nem fordítandó program;
- `teszt_1k.wav` – hangteszt fájl, nem fordítandó program;
- `VERZIOK.txt` – buildkörnyezet-verziók.

A `VERZIOK.txt` szerinti referencia-build:
- ARM toolchain: `arm-rockchip830-linux-uclibcgnueabihf-gcc`, GCC 8.3.0;
- hangd 0.5.1, commit `f1207b0`;
- minimp3 commit `48e3a08`;
- Mbed TLS v3.6.2;
- TinyALSA commit `a7cd26a`;
- Mosquitto v2.0.20, TLS nélkül.

A `external/sdk/out/` és a `pico_bin.tar` régebbi, hangd 0.2-es artifactokat is tartalmaznak. A mostani fordítási alapnak a jelenlegi `external/hangd/hangd.c` 0.5.1 forrást kell tekinteni, nem az SDK/out 0.2 binárist.

### Buildroot 2023.02.6 – hivatalos csomagok ellenőrzött állapota

A rögzített Buildroot release forrásfájljait a `buildroot/buildroot` repository `2023.02.6` tagjén ellenőriztük.

**Mosquitto:**
- Van natív Buildroot package: `package/mosquitto`.
- A verzió 2.0.18, tehát a jelenlegi external bináris 2.0.20-as verziójától eltér.
- A csomag a klienseket (mosquitto_pub/sub) fordítja; a broker csak `BR2_PACKAGE_MOSQUITTO_BROKER=y` esetén épül.
- A TLS támogatást a Buildroot recipe az OpenSSL csomag jelenlétéhez köti (`BR2_PACKAGE_OPENSSL=y`), GNUTLS önmagában nem elég.
- A recipe a host oldali `mosquitto_passwd` programot is előállítja; a targetre telepített eszközök és a jelszófájl-provisioning külön ellenőrzendő.
- Javaslat: ne legyen külön kézzel bemásolt mosquitto bináris. A Buildroot csomag fordítsa a broker + klienseket; verziórögzítésnél dönteni kell, hogy 2.0.18 megfelel-e, vagy a recipe-t 2.0.20-ra emeljük.

**TinyALSA:**
- Van natív Buildroot package: `package/tinyalsa`.
- Buildroot 2023.02.6 verziója 2.0.0, nem a referencia `a7cd26a` commit.
- A Buildroot recipe alapértelmezésben `-Dutils=disabled` opcióval fordítja, ezért a `tinyplay`, `tinymix`, `tinypcminfo` eszközök nem készülnek el.
- A 2023. februári Buildroot levelezőlistán létezik patch az opcionális `BR2_PACKAGE_TINYALSA_TOOLS` opcióra, de ez a módosítás nincs benne a rögzített 2023.02.6 tagben.
- Két reális megoldás: (A) kis, célzott Buildroot recipe patch az eszközök engedélyezésére; (B) saját külső TinyALSA package a verziófájlban rögzített `a7cd26a` upstream commitból, Meson `-Dutils=enabled` beállítással. A referencia-verzió reprodukálása miatt a B megoldás előnyösebb, ha a commit ténylegesen elérhető és buildelhető.

**Mbed TLS:**
- Van natív Buildroot package: `package/mbedtls`.
- Buildroot 2023.02.6 verziója 2.28.5, míg a külső hangd 3.6.2-vel készült.
- A jelenlegi `hangd.c` által használt API-k: entropy, CTR-DRBG, SSL config/context, TLS handshake/read/write, CA lánc és X.509 parse, valamint `psa_crypto_init`. Ezeknek egy része a 2.28.x és 3.x vonalon is létezik, de API-kompatibilitás és linkelés még nincs fordítással bizonyítva.
- Nem szabad automatikusan a régi Buildroot 2.28.5-öt elfogadni, de nem is indokolt előre kijelenteni, hogy biztosan inkompatibilis. Első tesztként a 2.28.5 staging headerekkel kell a 0.5.1 hangd forrást lefordítani; ha API- vagy viselkedési eltérés van, akkor verziórögzített 3.6.2 külső package/Buildroot package override következzen.
- Az `external/sdk/mbed_arm/*.o` és `libmbed.a` előre fordított objektumai nem tekinthetők forrásalapú, reprodukálható buildnek, és nem lesznek a végleges firmware build bemenetei.

**minimp3:**
- A `hangd.c` a `minimp3.h` fejlécet közvetlenül include-olja és `MINIMP3_IMPLEMENTATION` makrót definiál.
- A fejléc jelenleg hiányzik a main fájafából és a vizsgált TAR archívumokból.
- A verziófájl pontos upstream commitot ad: `48e3a08`.
- Az upstream projekt egyetlen fejlécből álló MP3 dekóder; licenc: CC0-1.0. Forrás: https://github.com/lieff/minimp3 és https://github.com/lieff/minimp3/blob/48e3a08/minimp3.h (a commit URL elérhetőségét letöltéskor ellenőrizni kell).
- A hangd csomag buildje során ezt a pontos commitot kell letölteni/ellenőrizni, majd a fejlécet a fordítási include útvonalhoz adni; nem a mozgó master ágat kell használni.

### Fontos buildrendszer-hiány a saját repóban

A jelenlegi `scripts/build-firmware.sh` a vendor `./build.sh all` parancsot hívja, de a saját Buildroot kiegészítő csomagfát még nem adja át a Buildrootnak.
A jelenlegi `scripts/bootstrap-sdk.sh` csak a board configot, Buildroot defconfigot és két kernel patch-et másol/alkalmaz; nincs benne `BR2_EXTERNAL` setup.

Ahhoz, hogy a saját `hangd` és TinyALSA csomagok a vendor Buildroot buildben is láthatók legyenek, szükséges egy szabványos Buildroot external tree:
- `buildroot-external/external.desc`;
- `buildroot-external/Config.in`;
- `buildroot-external/external.mk`;
- `buildroot-external/package/hangd/{Config.in,hangd.mk}`;
- szükség esetén `buildroot-external/package/tinyalsa-custom/{Config.in,tinyalsa-custom.mk}`;
- opcionálisan verziórögzített minimp3 csomag vagy a hangd package letöltési lépése.

A `BR2_EXTERNAL` útvonalat a vendor build teljes hívási láncán át kell juttatni a Buildroot make-ig. Ezt még ellenőrizni kell az upstream SDK build scriptjeiben; a jelenlegi `build-firmware.sh` önmagában még nem biztosítja.

### Javasolt végleges fordítási architektúra

1. A Buildroot marad a közös, egyetlen cross-build rendszer és a toolchain/sysroot forrása.
2. A Mosquitto broker + pub/sub a Buildroot natív csomagjából készül; a 2.0.18 vs 2.0.20 verziódöntés a csomagteszt után.
3. A TinyALSA könyvtár + három CLI eszköz egyetlen forrásbuildből készüljön; a rögzített `a7cd26a` verzió előnyben, ha fordítható.
4. A `hangd` saját Buildroot package legyen, amely az `external/hangd/hangd.c` és `hang_logika.h` fájlokat használja, és a TinyALSA + Mbed TLS + pthread + I²C kernel headers függőségekkel linkel.
5. A `minimp3.h` pontos commitból, hash-ellenőrzéssel érkezzen.
6. A firmware build végén a target rootfsből külön export lépés állítsa elő a `build/external-bin/` könyvtárat, benne a hangd, mosquitto, mosquitto_pub/sub, tinyplay, tinymix, tinypcminfo futtathatókkal. A `ca.pem` és `teszt_1k.wav` külön adatfájl marad, nem fordítási eredmény.
7. Legyen külön `scripts/build-external.sh` vagy hasonló wrapper, amely ugyanazt a Buildroot package buildet futtatja, és a hét programot exportálja. Ne legyen második, külön toolchain-konfiguráció.
8. A 85 MB rootfs limit miatt a fejlesztői fordító és fejlesztői headerek host oldalon maradjanak; a target image-be csak a futtatáshoz szükséges programok és runtime library-k kerüljenek. A natív GCC igény ettől külön, méretméréssel döntendő el.

### Következő ellenőrzések, módosítás előtt

1. Az SDK vendor build scriptjeiben végigkövetni, hogyan hívja a Buildroot make-et, és hogyan lehet biztonságosan átadni a `BR2_EXTERNAL` változót.
2. A `tinyalsa@a7cd26a` commit elérhetőségét, Meson opcióit és telepített eszközneveit ellenőrizni.
3. A hangd 0.5.1 forrás fordítását tesztelni a Buildroot 2.28.5 Mbed TLS staging sysrootjával; ha nem kompatibilis, előkészíteni 3.6.2 package override-ot.
4. A Mosquitto 2.0.20 forrás checksumját és Buildroot recipe kompatibilitását ellenőrizni; döntés 2.0.18 vs 2.0.20.
5. A target Mosquitto jelszófájl-provisioninget a Buildroot által fordított brokerhez igazítani; a jelenlegi sima szöveges `felhasznalo:jelszo` formátum nem tekinthető kompatibilisnek az upstream Mosquitto password_file formátumával.
6. A `hangd` package build/link parancsait és a szükséges staging függőségeket ténylegesen tesztelni.
7. Konkrét diffet bemutatni a felhasználónak; Buildroot config, build script, package és overlay változtatás csak jóváhagyás után.

Állapot: a Buildroot 2023.02.6 csomag-recepteket és a saját forrásokat olvastuk; teljes fordítás és csomagintegráció még nem történt. Sem a konfiguráció, sem a firmware build script, sem az external binárisok nem változtak.


### Vendor Buildroot-hívás és BR2_EXTERNAL átadás – 2026-12-08

A rögzített upstream SDK commitban (`824b817f889c2cbff1d48fcdb18ab494a68f69d1`) a Buildroot hívási láncát végigkövettük.

Érintett fájlok:
- `project/build.sh`
- `sysdrv/Makefile`
- a Buildroot 2023.02.6 `Makefile`

A tényleges lánc:
1. Az SDK `build.sh all` a `project/build.sh` buildfolyamatát futtatja.
2. A `project/build.sh` `build_rootfs()` függvénye a `make rootfs -C ${SDK_SYSDRV_DIR}` parancsot hívja.
3. A `sysdrv/Makefile` `rootfs` célja a kiválasztott Buildroot rootfs buildcélját futtatja; a Pico Plus Buildroot beállításnál ez a `buildroot` cél.
4. A `sysdrv/Makefile` `buildroot` szabálya szükség esetén kibontja a `sysdrv/tools/board/buildroot/buildroot-2023.02.6.tar.gz` archívumot, majd egymás után három Buildroot make parancsot futtat:
   - `make ... luckfox_pico_defconfig`
   - `make ... source`
   - `make ...` (teljes build)
5. A végén a Buildroot `output/images/rootfs.tar` tartalmát a vendor rootfs kimeneti könyvtárába bontja ki.

A `sysdrv/Makefile` nem törli, nem írja felül és nem tiltja le a `BR2_EXTERNAL` változót. A `project/build.sh` általános `RK_*` környezeti változókat tisztítja/kezeli, de a `BR2_EXTERNAL` változót nem távolítja el.

A Buildroot 2023.02.6 saját Makefile-ja a `BR2_EXTERNAL` make változót használja, és az első konfigurációs híváskor létrehozza a Buildroot könyvtárban a `.br2-external.mk` állapotfájlt. A Buildroot dokumentáció szerint a változó átadható bármelyik Buildroot make hívásnak; az útvonal automatikusan rögzül a Buildroot kimeneti/forrás állapotfájljában a további hívásokhoz.

**Következtetés:** jelenlegi SDK-hívási láncban várhatóan elegendő a saját `build-firmware.sh` scriptből abszolút útvonallal exportálni a `BR2_EXTERNAL` változót az SDK `build.sh all` meghívása előtt. A három egymást követő Buildroot make hívás az örökölt környezeti változót megkapja. Ez tisztább és kisebb beavatkozás, mint a vendor `sysdrv/Makefile` módosítása.

Ezt a viselkedést még izolált, minimális próba-builddel kell igazolni. A teljes firmware build és a csomagok tényleges fordítása továbbra sem történt meg.

#### Javasolt BR2_EXTERNAL fa

A repo gyökerében létrehozandó külső Buildroot fa:

```text
buildroot-external/
├── external.desc
├── Config.in
├── external.mk
└── package/
    ├── tinyalsa-custom/
    │   ├── Config.in
    │   └── tinyalsa-custom.mk
    ├── minimp3/
    │   ├── Config.in
    │   └── minimp3.mk
    └── hangd/
        ├── Config.in
        └── hangd.mk
```

A `build-firmware.sh` javasolt bekötése (még nem alkalmazott diff):

```diff
 cd "$SDK_DIR"
+export BR2_EXTERNAL="$ROOT_DIR/buildroot-external"
 exec ./build.sh all
```

A külső fa `external.desc` fájljában egy stabil, ASCII azonosítót kell használni; a `Config.in` a saját csomagok Kconfig fájljait source-olja, az `external.mk` pedig betölti a csomagok make receptjeit. A csomagok a Buildroot target toolchainjét és staging sysrootját használják, nem külön toolchaint.

#### TinyALSA pontos forráscommit ellenőrzése

A `tinyalsa/tinyalsa` repositoryban a korábban rögzített rövid commit azonosító teljes SHA-ja:
`a7cd26a17fe2add2ff38d2f281ed0b919187a068`.

A commit 2026-10-23-i, üzenete: `tinycap: Support WoV PCM capture`.

A commitban ellenőrzött Meson fájlok:
- `meson.build`: a TinyALSA könyvtár fordítása mellett a `utils` opció bekapcsolásakor belép a `utils/` alkönyvtárba;
- `meson_options.txt`: létezik a `utils` feature opció;
- `utils/meson.build`: a négy segédprogramot építi: `tinyplay`, `tinycap`, `tinymix`, `tinypcminfo`.

A mi igényünk a négy eszközből háromra terjed ki: `tinyplay`, `tinymix`, `tinypcminfo`. A `tinycap` opcionálisan szintén telepíthető, de nem része a jelenlegi hét bináris listának. A pontos commit tehát tartalmazza a szükséges eszközöket, és a Buildroot saját Meson infrastruktúrájával külső csomagként építhető. A csomag receptjében explicit `-Dutils=enabled` beállítás szükséges; a forrásletöltés/hash és a tényleges target fordítás még hátravan.

#### Mosquitto verziódöntés

A meglévő Buildroot 2023.02.6 natív Mosquitto receptje a korábbi ellenőrzés szerint 2.0.18-at épít. A meglévő `external/bin` Mosquitto 2.0.20-as.

Első körben a Buildroot natív csomagjának használata javasolt, mert egyetlen forrásbuildből adja a brokert és a `mosquitto_pub/sub` klienseket, és kezeli a target függőségeket. A 2.0.18 és 2.0.20 közötti eltérés tudatosan dokumentálandó; ha a hangrendszer vagy más kliens működése miatt szükséges a pontos 2.0.20, akkor külön, verziórögzített külső csomag vagy ellenőrzött Buildroot receptfrissítés kell. A döntés és a funkcionális kompatibilitás még nyitott.

#### A következő buildbekötési diff tartalma

Jóváhagyásra előkészítendő, de még nem módosított elemek:
1. `build-firmware.sh`: abszolút `BR2_EXTERNAL` útvonal exportja, a külső fa létezésének és kötelező fájljainak ellenőrzése.
2. `buildroot-external/`: `external.desc`, `Config.in`, `external.mk`.
3. Saját TinyALSA csomag a rögzített `a7cd26a17fe2add2ff38d2f281ed0b919187a068` commitból, Meson utils engedélyezéssel.
4. Saját minimp3 header csomag vagy ellenőrzött forrásletöltési lépés a rögzített `48e3a08` commitból, checksum-ellenőrzéssel.
5. Saját `hangd` csomag a jelenlegi `external/hangd` forrásból.
6. Mosquitto első körben a Buildroot natív 2.0.18 receptjéből, broker + pub/sub engedélyezéssel.
7. Külön export lépés a Buildroot target rootfsből a hét futtatható program `build/external-bin/` könyvtárba másolására.

**Munkastátusz:** a vendor make-hívás lánca forráskódból ellenőrizve; a `BR2_EXTERNAL` környezeti változó átadásának megoldása megalapozott, de buildpróbával még nem igazolt. Egyetlen SDK-, Buildroot-, script- vagy csomagfájl sem módosult ebben a vizsgálatban.


#### Mbed TLS recipe és minimp3 commit – pontosítás

A Buildroot 2023.02.6 `package/mbedtls/mbedtls.mk` receptje:
- Mbed TLS verzió: 2.28.5;
- CMake alapú build;
- staging telepítés engedélyezett;
- a target konfigurációban a thread támogatást a Buildroot toolchain thread opciói alapján kapcsolja be.

A `hangd` forrás a PSA Crypto API-t, valamint az Mbed TLS entropy, CTR-DRBG, SSL és X.509 API-jait használja. A 2.28.5 és a korábban használt 3.6.2 közötti teljes forráskompatibilitást nem bizonyítottuk. A következő helyes lépés a fordítási próba a 2.28.5 staging headerekkel; ha fordítási vagy futásidejű eltérés jelentkezik, rögzített 3.6.2 külső csomagot kell készíteni. A régi `external/sdk/mbed_arm/*.o` objektumok továbbra sem használhatók végleges build bemenetként.

A `lieff/minimp3` repo `48e3a08` commitjának teljes SHA-ja:
`48e3a085f0e1a99446b34614e1e7f17f09dc2e82`.

A commitban a szükséges `minimp3.h` fájl létezik, és a fájl fejléce a CC0-1.0 public-domain dedication licencet jelöli. A hangd csomaghoz ezt a konkrét commitot kell rögzíteni; a teljes SHA ismert, de a Buildroot letöltési archívum checksumját még elő kell állítani/ellenőrizni.

#### Mosquitto – upstream recept és telepítési eltérés

A Buildroot 2023.02.6 `package/mosquitto/mosquitto.mk` receptjének részletes ellenőrzése:
- 2.0.18 verzió;
- `WITH_TLS=yes` csak akkor, ha `BR2_PACKAGE_OPENSSL=y`, egyébként `WITH_TLS=no`;
- `WITH_CJSON` a Buildroot CJSON opciójától függ;
- a broker a `src` könyvtár fordításával kerül be, ha `BR2_PACKAGE_MOSQUITTO_BROKER=y`;
- a targeten a broker és a kliensek települnek;
- a `mosquitto_passwd` segédprogramot a recept host eszközként fordítja, nem a target rootfsbe telepíti.

**Fontos hitelesítési megjegyzés:** a `external/mosquitto/mosquitto.conf` jelenlegi kommentje azt állítja, hogy TLS nélkül a `password_file` sima `felhasznalo:jelszo` formátumú. Ez az upstream Mosquitto működésére nem helyes általános szabály: a TLS ki-/bekapcsolása nem teszi plaintext formátumúvá a `password_file` fájlt. Az upstream `mosquitto_passwd` által létrehozott hash-elt fájlformátummal kell számolni. A jelenlegi, eszközön használt egyedi bináris és jelszófájl tényleges viselkedését még nem vizsgáltuk, ezért a meglévő éles fájlt nem szabad automatikusan lecserélni; külön kompatibilitási próba és átállítási terv szükséges.

**Init-script ütközés:** a Buildroot natív Mosquitto broker csomagja SysV init esetén `/etc/init.d/S50mosquitto` fájlt telepít. A projekt `external/mosquitto/S94mosquitto` szkriptje ezzel szemben a `/userdata/bin/mosquitto` binárist indítja, `/userdata/mosquitto/mosquitto.conf` konfigurációval, és saját újraindító felügyelőt futtat. A kettő változtatás nélküli együttes telepítése két brokerindítási kísérletet és portütközést okozhat. A végleges csomagolásnál egyetlen indítási útvonalat kell kiválasztani; a jelenlegi supervisor megtartása esetén a Buildroot `S50mosquitto` indítószkriptet ki kell váltani vagy el kell távolítani, és a bináris/config útvonalakat egységesíteni kell.

#### Külső binárisok és rootfs – telepítési határ

A jelenlegi telepítési dokumentáció szerint az alkalmazásbinárisok a `/userdata/bin` könyvtárba kerülnek, a hangd/Mosquitto konfigurációk és a két saját init script külön települ. Ez nem azonos a Buildroot szokásos `/usr/bin`, `/usr/sbin`, `/etc/init.d` telepítési helyeivel.

A Buildroot package-ekből származó binárisok exportja ezért külön feladat: a hét programot a Buildroot target/staging kimenetéből a projekt `build/external-bin/` könyvtárába kell másolni, majd a meglévő Pico feltöltő/telepítő folyamatnak kell a megfelelő `/userdata/bin` helyre juttatnia. A rootfsbe telepített natív Mosquitto init script és a külső S94 supervisor ütközését a végleges tervben rendezni kell. Nem szabad automatikusan a jelenlegi `external/bin` fájlokat a rootfs overlaybe másolni.

**Munkastátusz:** a Mosquitto, Mbed TLS és minimp3 forrás/recept eltérések pontosítása dokumentálva; forrásfájl, buildscript, Buildroot konfiguráció vagy telepítőszkript nem módosult.


## BR2_EXTERNAL és külső programok forrásbuildje – megvalósítási állapot 2026-12-08

A felhasználó jóváhagyta a saját Buildroot external tree és a build-wrapper bekötését. A módosítások a `main` ágon elkészültek.

### Elkészült fájlok

```text
buildroot-external/
├── external.desc
├── Config.in
├── external.mk
└── package/
    ├── tinyalsa-custom/
    │   ├── Config.in
    │   └── tinyalsa-custom.mk
    ├── minimp3/
    │   ├── Config.in
    │   └── minimp3.mk
    └── hangd/
        ├── Config.in
        └── hangd.mk
```

- External tree neve: `TESZT`; a Buildroot által generált make változó: `BR2_EXTERNAL_TESZT_PATH`.
- `external.mk` betölti a saját csomagok make receptjeit.
- `Config.in` betölti a három saját csomag Kconfig definícióját.

### Build script bekötése

A `scripts/build-firmware.sh`:
1. ellenőrzi az SDK buildscriptet és a board configot;
2. ellenőrzi az external tree három kötelező fájlját;
3. abszolút útvonallal exportálja a `BR2_EXTERNAL` változót;
4. futtatja a vendor `./build.sh all` folyamatot;
5. sikeres firmware build után meghívja a bináris exportáló szkriptet.

A vendor buildlánc a Buildroot defconfig, source és teljes build hívásai között örökíti a környezeti változót. A Buildroot első konfigurációs hívásakor rögzíti a külső fa útvonalát. Ez a bekötés forráskód alapján megalapozott; tiszta SDK-ban végzett Buildroot-konfigurációs próba még nem történt.

### Saját csomagok

**tinyalsa-custom**
- Git forrás: `https://github.com/tinyalsa/tinyalsa.git`
- rögzített commit: `a7cd26a17fe2add2ff38d2f281ed0b919187a068`
- Buildroot Meson package.
- `-Dutils=enabled`, docs és examples tiltva.
- staging és target telepítés.
- A forrás Meson buildje négy utilt tartalmazhat: tinyplay, tinycap, tinymix, tinypcminfo. Az export jelenleg a három kért eszközt veszi át; tinycap nem része a hét binárisnak.

**minimp3**
- Git forrás: `https://github.com/lieff/minimp3.git`
- rögzített commit: `48e3a085f0e1a99446b34614e1e7f17f09dc2e82`
- header-only generic package.
- A `minimp3.h` a staging sysroot `usr/include` könyvtárába kerül; target binárist nem készít.

**hangd**
- helyi forrás: `external/hangd` (Buildroot local site method).
- verzió: 0.5.1.
- függőségek: tinyalsa-custom, minimp3, mbedtls.
- target compilerrel fordít, linkeli a tinyalsa, mbedtls, mbedx509, mbedcrypto, pthread és libm könyvtárakat.
- target telepítési út: `/usr/bin/hangd`.
- A projekt forrásfájában nincs licencfájl; a recept ezt nem állítja MIT-nek, licencadatként Unknown szerepel.

A saját defconfigba bekerült: `BR2_PACKAGE_HANGD=y`. A Kconfig függőségei kiválasztják a TinyALSA, minimp3 és Mbed TLS csomagokat. A Buildroot natív Mosquitto 2.0.18 broker + kliens opciói változatlanul engedélyezettek.

### Bináris export

Új szkript: `scripts/export-external-bin.sh`.

Forrása a Buildroot `output/target` könyvtára:
`sysdrv/source/buildroot/buildroot-2023.02.6/output/target`.

A szkript előbb ellenőrzi mind a hét végrehajtható állomány meglétét, és csak utána másolja őket a `build/external-bin/` könyvtárba:
- hangd
- mosquitto
- mosquitto_pub
- mosquitto_sub
- tinyplay
- tinymix
- tinypcminfo

A `VERZIOK.txt` rögzíti a Buildroot, SDK, toolchain és upstream forrásverziókat. A régi `external/bin` fájlok nem bemenetek, nem íródnak felül. A CA bundle és WAV tesztfájl nem fordítási eredmény.

### Előzetes ellenőrzés

- A két shell szkript szintaxisa `bash -n` ellenőrzéssel sikeres.
- A Buildroot 2023.02.6 TinyALSA receptje megerősíti, hogy a natív csomag alapértelmezésben `-Dutils=disabled`; a saját csomag ezt bekapcsolja.
- A Buildroot Mbed TLS Config.in-ben a `BR2_PACKAGE_MBEDTLS` opció létezik, nincs további Kconfig-függősége.
- A Buildroot Mosquitto recept a broker binárist `/usr/sbin`, a klienseket `/usr/bin` alá telepíti.
- Teljes Buildroot konfigurációs próba, csomagfordítás, firmware build és hardveres teszt még nem történt.

### Nyitott integrációs kockázatok

1. **Mosquitto init-script ütközés:** a Buildroot csomag `/etc/init.d/S50mosquitto` fájlt telepít, míg a külső alkalmazáscsomag jelenlegi supervisorja `S94mosquitto` néven indítja a `/userdata/bin/mosquitto` programot. A két útvonal változtatás nélküli együttes használata portütközést okozhat. Még nincs kiválasztva, melyik init útvonal maradjon; a rootfs build előtt ezt rendezni kell.
2. **Mosquitto password_file:** a TLS nélküli build nem jelenti azt, hogy a password_file plaintext lehet. A jelenlegi userdata jelszófájl tényleges kompatibilitását tesztelni kell, és hash-elt fájlra átállás előtt mentés/rollback kell.
3. **Mbed TLS API:** a hangd eredetileg 3.6.2-vel készült, a Buildroot 2.28.5-öt ad. A fordítási kompatibilitás ismeretlen, ezt a csomag build fogja eldönteni.
4. **Buildroot kimeneti útvonal:** az export szkript a vendor SDK szokásos Buildroot `output/target` útvonalát használja; ezt az első teljes build után ellenőrizni kell.
5. **Rootfs méret:** a hangd, TinyALSA, Mosquitto és függőségeik méretét az UBIFS image-ben mérni kell.

### Releváns commitok

- `b890b98` – external.desc
- `077f592` – external.mk
- `22fda0e` – TinyALSA package
- `955ec94` – minimp3 package
- `e3f09c6` – hangd package
- `72a4cce` – BR2_EXTERNAL export a build wrapperben
- `bcfe361` – hangd engedélyezése a defconfigban
- `55575c6` – külső bináris export szkript
- `08e3cd6` / `7d97797` – export lépés integrálása a firmware build wrapperbe


## Izolált külső csomagfordítási próba

Új szkript: `scripts/test-external-packages.sh`.

A szkript nem a vendor teljes firmware buildjét futtatja, hanem külön Buildroot output könyvtárban (`output-external-test`) teszteli a külső csomagokat:
1. ellenőrzi az SDK, Buildroot, defconfig és external tree fájlokat;
2. a projekt saját Luckfox defconfigjával létrehozza az izolált Buildroot konfigurációt;
3. átadja a `BR2_EXTERNAL` abszolút útvonalát;
4. futtatja a `tinyalsa-custom`, `minimp3` és `hangd` csomagcélokat külön-külön.

A szkript nem írja felül a meglévő teszt outputot: ha abban már van `.config`, leáll. Másik kimeneti útvonal a `BR2_TEST_OUTPUT` környezeti változóval adható meg.

Futtatás a projekt gyökeréből:

```bash
bash scripts/test-external-packages.sh
```

Az SDK és Buildroot alapértelmezett helye a projekt `work/luckfox-pico` könyvtára. Eltérő SDK elérési út esetén:

```bash
SDK_DIR=/abszolut/ut/luckfox-pico bash scripts/test-external-packages.sh
```

**Fontos:** a tesztet a felhasználó gépén kell futtatni, mert az SDK és az ARM toolchain nem része a GitHub repónak, és a jelenlegi ChatGPT futtatókörnyezetben nincs jelen a `/projekt/luckfox-pico` checkout. A szkript elkészítése nem jelent buildsikert. A teljes firmware, UBIFS méret és hardveres teszt továbbra is külön lépés.


### Tesztelőszkript biztonsági pontosítása

A `scripts/test-external-packages.sh` most már nem használja és nem módosítja a vendor által használt eredeti Buildroot forráskönyvtárat. A vendor `sysdrv/Makefile` `buildroot_create` célja előbb rekurzívan törli a `buildroot-2023.02.6` könyvtárat, ezért ezt a teszthez nem szabad meghívni.

A tesztszkript ehelyett a SDK-ban található eredeti Buildroot tarballból külön forrásfát készít: `sysdrv/source/buildroot/buildroot-2023.02.6-external-test`, külön `output` könyvtárral. A repo saját defconfigját használja, és ellenőrzi a külső toolchain GCC binárisát. Így a konfigurációs és csomagfordítási próba nem írja felül a vendor Buildroot forrást vagy annak korábbi outputját.

A szkriptet továbbra is a felhasználó gépén kell futtatni, mert a rögzített SDK és ARM toolchain nem áll rendelkezésre ebben a futtatókörnyezetben. Eddigi státusz: a szkript elkészült, a tényleges `defconfig` és csomagbuild még nem futott.


### Felhasználói bootstrap eredmény – 2026-12-08

A felhasználó lefuttatta a `./scripts/bootstrap-sdk.sh` szkriptet a `/projekt/teszt` projektgyökérből. A futás sikeres volt:
- az SDK klónozása a `/projekt/teszt/work/luckfox-pico` útvonalra befejeződött;
- a checkout a rögzített `824b817f889c2cbff1d48fcdb18ab494a68f69d1` commiton áll;
- a `0001-rv1103-pico-plus-enable-i2c3-m1-400khz.patch` és `0002-rv1103-pico-plus-enable-watchdog.patch` patch-ek alkalmazása sikeres;
- a saját board config és Buildroot defconfig bemásolása sikeres.

Ez a bootstrap lépést igazolja, nem a Buildroot konfigurációt, csomagfordítást, teljes firmware buildet vagy hardveres működést. Következő lépés az izolált külső csomagteszt futtatása: `SDK_DIR=/projekt/teszt/work/luckfox-pico bash scripts/test-external-packages.sh` a projekt gyökeréből.


### Izolált Buildroot teszt első futása – toolchain útvonalhiba

A felhasználó lefuttatta az `SDK_DIR=/projekt/teszt/work/luckfox-pico bash scripts/test-external-packages.sh` parancsot. A szkript az előzetes fájlellenőrzésnél leállt, mert nem találta az előre feltételezett GCC útvonalat: `sysdrv/tools/linux/toolchain/arm-rockchip830-linux-uclibcgnueabihf/bin/arm-rockchip830-linux-uclibcgnueabihf-gcc`.

Ez jelenleg csak a tesztelőszkript toolchain-útvonal feltevésének hibáját jelenti; nem bizonyítja, hogy az SDK-ból hiányzik a toolchain, és Buildroot konfiguráció vagy fordítás még nem indult. Következő lépés a tényleges GCC bináris helyének felderítése az SDK-ban, majd a tesztszkript útvonal-ellenőrzésének javítása a bizonyított elérési úthoz.


### Toolchain útvonalhiba javítása – 2026-12-08

A felhasználó által futtatott `find` parancs igazolta, hogy az ARM GCC tényleges helye a SDK gyökeréhez képest `tools/linux/toolchain/...`, nem pedig `sysdrv/tools/linux/toolchain/...`. A fordító létezik a következő útvonalon: `/projekt/teszt/work/luckfox-pico/tools/linux/toolchain/arm-rockchip830-linux-uclibcgnueabihf/bin/arm-rockchip830-linux-uclibcgnueabihf-gcc`.

A `scripts/test-external-packages.sh` TOOLCHAIN_GCC változóját ennek megfelelően javítottuk. A hiba kizárólag a szkriptben szereplő hibás útvonal volt; Buildroot konfiguráció és csomagfordítás továbbra sem történt meg.

### Izolált Buildroot teszt – hiányos forráskönyvtár – 2026-12-08

A toolchain útvonalának javítása után a felhasználó újraindította a scripts/test-external-packages.sh szkriptet. A szkript most ezt jelezte:

```text
HIBA: a Buildroot tesztforrás könyvtár már létezik, de hiányos: /projekt/teszt/work/luckfox-pico/sysdrv/source/buildroot/buildroot-2023.02.6-external-test
Biztonsági okból nem törlöm és nem bontom ki újra.
```

A szkript a könyvtárat csak akkor tekinti kibontott Buildroot forrásfának, ha benne megtalálható a Makefile. A könyvtár létezik, de ez a feltétel nem teljesül. Ez arra utal, hogy egy korábbi kibontási kísérlet félbemaradt vagy hibával megszakadt; a pontos ok (például megszakítás, tárhely vagy archívumhiba) a jelenlegi kimenetből nem állapítható meg.

A szkript helyesen nem törölte automatikusan a meglévő könyvtárat. A Buildroot konfiguráció és a csomagfordítás nem indult el.

Következő lépés: a meglévő könyvtár, a tarball olvashatósága és a szabad tárhely csak olvasási műveletekkel ellenőrizendő. Alternatív megoldásként egy új, egyedi BR2_TEST_SOURCE és hozzá tartozó BR2_TEST_OUTPUT útvonal adható meg; így a hiányos könyvtár érintetlen marad.
### Buildroot kibontási útvonal – a hiba oka azonosítva – 2026-12-08

A felhasználó ellenőrzése alapján:
- a Buildroot archívum (`buildroot-2023.02.6.tar.gz`) `tar -tzf` ellenőrzése sikeres, exit code 0;
- az archívum mérete körülbelül 7,3 MiB;
- a tesztforrás könyvtár 77 MiB;
- a fájlrendszeren 2,8 GiB szabad hely áll rendelkezésre;
- a kibontott Buildroot Makefile létezik, de egy szinttel beljebb: `buildroot-2023.02.6-external-test/buildroot-2023.02.6/Makefile`;
- a teszt output könyvtár a külső tesztkönyvtárban külön megvan.

A tesztszkript azért állt le, mert a `BR2_DIR` gyökérben keresi a Makefile-t, miközben az archívum kibontott tartalma a `buildroot-2023.02.6/` alkönyvtárba került. Az archívum sérülése és a tárhelyhiány a felhasználó által elvégzett ellenőrzések alapján nem valószínű; a konkrét kibontási könyvtárstruktúra viszont egyértelmű.

Javasolt javítás: a tesztszkript ismerje fel a közvetlen és az egy szinttel mélyebb Buildroot forrásgyökeret, és az utóbbit használja `make -C` célként, miközben a külön `output` könyvtár maradjon a jelenlegi helyén. A már kibontott forrásfát nem kell törölni vagy újrakibontani. A javítás még nem került alkalmazásra; a következő lépés a szkript diffjének bemutatása és jóváhagyása.

A Buildroot defconfig és a csomagfordítás még nem indult el.

### Izolált Buildroot tesztszkript javítása és futtatható mód – 2026-12-08

A felhasználó jóváhagyta a tesztszkript javítását és kérte, hogy a fájl futtatható jogosultságú legyen.

Módosítások a main ágon:
- a szkript felismeri, ha a Buildroot Makefile közvetlenül a tesztforrás gyökerében van;
- felismeri a jelenlegi archívumból kibontott, egy szinttel mélyebb elrendezést is: buildroot-2023.02.6/Makefile;
- friss kibontás után ugyanezt a két elrendezést ellenőrzi;
- minden Buildroot make hívás a felismert BR2_SOURCE_DIR könyvtárat használja;
- a külön output könyvtár helye változatlanul a BR2_DIR/output marad, és a már meglévő forrásfát nem törli;
- a scripts/test-external-packages.sh Git fájlmódja 100755 (futtatható).

A változtatás GitHubon rögzített; a helyi gépen a git pull után a fájl végrehajtható bitjének ellenőrzése: stat -c '%A %a %n' scripts/test-external-packages.sh. A tényleges shell futás, Buildroot defconfig és csomagfordítás a felhasználó gépén még nem történt meg.


### Első izolált Buildroot tesztfuttatás – 2026-12-08

A felhasználó jelezte, hogy a javított `scripts/test-external-packages.sh` szkriptet lefuttatta. A futás teljes terminálkimenete és kilépési kódja még nem érkezett meg, ezért egyelőre nem tekinthető igazoltnak sem a Buildroot konfiguráció, sem a TinyALSA, minimp3 és hangd csomagok sikeres fordítása. A következő lépés a teljes kimenet kiértékelése; csak annak alapján frissíthető a tesztek státusza.


### Izolált teszt kimeneti fájlok helye – 2026-12-08

A teszt Buildroot output könyvtára alapértelmezésben:
`/projekt/teszt/work/luckfox-pico/sysdrv/source/buildroot/buildroot-2023.02.6-external-test/output`

Fontos helyek:
- `output/build/`: csomagok fordítási munkakönyvtárai és állapotjelzői;
- `output/target/`: a target rootfs fájljai, köztük a telepített programok;
- `output/staging/`: cross-compile sysroot, fejlécek és fejlesztői könyvtárak;
- `output/.config`: az izolált Buildroot konfiguráció.

A tesztszkript jelenlegi változata nem menti automatikusan a teljes terminálkimenetet külön logfájlba. A Buildroot csomagokhoz tartozó fordítási fájlok a `output/build/` alatt keresendők. A teszt konkrét sikeressége továbbra is a terminálkimenet vagy a csomagok build-státuszának ellenőrzése után állapítható meg.


### Izolált Buildroot teszt – hiányzó target binárisok, 2026-12-08

A felhasználó ellenőrizte az izolált teszt output könyvtárát:
`/projekt/teszt/work/luckfox-pico/sysdrv/source/buildroot/buildroot-2023.02.6-external-test/output`

A következő fájlok nem találhatók a várt helyen:
- `target/usr/bin/hangd`
- `target/usr/bin/tinyplay`
- `target/usr/bin/tinymix`
- `target/usr/bin/tinypcminfo`

Az `output/build/` könyvtár listázott részletében host oldali Buildroot előkészítő csomagok látszanak (autoconf, automake, expat, libffi, meson, ninja, python-setuptools, toolchain-external stb.). Ez önmagában nem mutatja meg, hogy a saját target csomagok fordítása elkezdődött-e vagy hol állt meg. A teszt sikeressége nem igazolt.

Következő diagnosztika: a Buildroot konfigurációs kapcsolók, a target/staging könyvtárak létezése és a három csomag buildkönyvtárának ellenőrzése. Újrafuttatás vagy output törlése előtt az aktuális állapotot meg kell őrizni és a hibát azonosítani.


### Buildroot diagnosztika – csomagok engedélyezve, de nem fordultak le (2026-12-08)

A felhasználó által futtatott ellenőrzés eredménye:
- `BR2_PACKAGE_MBEDTLS=y`
- `BR2_PACKAGE_TINYALSA_CUSTOM=y`
- `BR2_PACKAGE_MINIMP3=y`
- `BR2_PACKAGE_HANGD=y`
- `output/target/` létezik.
- `output/staging/` nem létezik.
- Az `output/build/` közvetlen alkönyvtárai között nem található `tinyalsa-custom`, `minimp3` vagy `hangd` nevű buildkönyvtár.
- Az output teljes mérete 578 MB.

Következtetés: a csomagok Kconfig engedélyezése igazolt, de egyik saját csomag fordítása/telepítése sincs igazolva. Az output mérete nem bizonyít build sikert. A staging hiányának okát a következő ellenőrzés tisztázza; nem szabad előre feltételezni, hogy az önmagában a hiba oka.

Következő lépés: az output könyvtár struktúrájának, a host toolchain sysrootjának, a Buildroot make targeteknek és az esetleges config/build logoknak rövid, célzott lekérdezése. Az outputot nem töröljük és a teljes buildet nem indítjuk újra, amíg az elakadás oka nem ismert.


### Buildroot forrásútvonal és toolchain sysroot – 2026-12-08

A felhasználó diagnosztikai kimenete alapján:
- Az izolált output tartalmazza a `host/arm-buildroot-linux-uclibcgnueabihf/sysroot` könyvtárat, tehát a külső toolchain sysroot előkészítése megtörtént.
- Az `output/staging` könyvtár nem létezik; ezt külön kell vizsgálni, de önmagában még nem magyarázza a saját csomagok hiányát.
- A Buildroot forrás Makefile ellenőrzése hibás útvonalon történt: a parancs a `.../buildroot-2023.02.6/Makefile` helyet kereste a tesztforrás szülőkönyvtárában, miközben a tesztszkript az extra belső könyvtáras elrendezést is támogatja: `.../buildroot-2023.02.6-external-test/buildroot-2023.02.6/Makefile`.
- Ezért a Makefile célok elérhetőségéről még nincs adat.

Következő diagnosztika: a tényleges belső Buildroot forráskönyvtár Makefile-jának és az output által generált Makefile-nak ellenőrzése; a külső csomagok make céljainak lekérdezése dry-run módban. Nincs ok az output törlésére vagy teljes újrafuttatására.


### Buildroot wrapper Makefile ellenőrzés – 2026-12-08

A felhasználó megerősítette:
- A tényleges Buildroot forrásfában megvan a `Makefile` és a `package/pkg-generic.mk`.
- Az `output/Makefile` létezik, de csak 791 bájt.
- A saját csomagokra végzett `grep` ezen az output wrapper Makefile-on nem adott találatot.
- Az `output/staging` továbbra sem létezik, miközben az ARM toolchain sysroot könyvtára megvan.

A repo `scripts/test-external-packages.sh` szkriptjének ellenőrzése alapján a három csomag buildelését helyesen a valódi Buildroot forráskönyvtárból hívja:
`make -C "$BR2_SOURCE_DIR" O="$OUT_DIR" BR2_EXTERNAL="$BR2_EXTERNAL" "$package"`.
Tehát a felhasználó által futtatott grep nem azt a Makefile-t vizsgálta, amely a csomagcélokat regisztrálja; a hiányzó grep-találat nem bizonyítja, hogy a targetek nincsenek.

Következő célzott diagnosztika:
- az `output/.br2-external.mk` tartalma és az output Makefile wrapper tartalma;
- a Buildroot `.config`-ban rögzített BR2_EXTERNAL érték;
- a valódi Buildroot Makefile adatbázisából (`make -qp`) a `tinyalsa-custom`, `minimp3`, `hangd` célok megléte.
A buildet nem szabad újraindítani vagy az outputot törölni a célregisztráció ellenőrzése előtt.


### BR2_EXTERNAL és csomagcélok igazolva – 2026-12-08

A felhasználó által futtatott Buildroot diagnosztika eredménye:
- `output/.br2-external.mk` betölti a `TESZT` külső fát.
- A generált konfiguráció a `/root/pico2/teszt/buildroot-external` útvonalat használja, és az `external.mk` fájlt is felsorolja.
- A konfigurációban `BR2_PACKAGE_TINYALSA_CUSTOM=y`, `BR2_PACKAGE_MINIMP3=y`, `BR2_PACKAGE_HANGD=y`.
- A valódi Buildroot Makefile adatbázisában mindhárom cél létezik:
  - `tinyalsa-custom`
  - `minimp3`
  - `hangd`

Következtetés: a BR2_EXTERNAL betöltése és a saját csomagcélok regisztrációja igazolt. A korábbi grep az output wrapper Makefile-ján ezért volt félrevezető. A csomagok tényleges fordítása továbbra sincs igazolva; a következő lépés egyetlen csomag, a `tinyalsa-custom` célzott dry-run/fordítási naplózása.

Útvonal-ellenőrzés még szükséges: a Buildroot által rögzített `/root/pico2/teszt/buildroot-external` és a repo/SDK által használt `/projekt/teszt/buildroot-external` kanonikus útvonalának összevetése. A felhasználó többször megszakította a `make -qp` futását Ctrl-C-vel, de végül a célok kimenete megjelent; a lekérdezés nem módosította a csomagforrásokat.


### BR2_EXTERNAL és csomagcélok igazolva – folytatás – 2026-12-08

A felhasználó által futtatott Buildroot vizsgálat további részletei:
- A .br2-external.mk szerint a TESZT külső fa betöltődött.
- A ténylegesen rögzített külső útvonal: /root/pico2/teszt/buildroot-external.
- Az output wrapper Makefile a tényleges Buildroot forrásfára mutat, és a wrapper normálisan a forrás Makefile-t hívja.
- A make -qp kimenetében a tinyalsa-custom, minimp3 és hangd célok megjelentek.
- Az output/host/arm-buildroot-linux-uclibcgnueabihf/sysroot létezik, de az output/staging symlink hiányzik.

Következtetés: a BR2_EXTERNAL betöltés és a három csomagcél regisztrációja igazolt. A grep hiánya az output wrapper Makefile-ban nem hiba. A staging hiánya önállóan még nem magyarázza a csomagok elmaradását; a Buildroot csomagcélok tényleges futásának naplója szükséges.

Következő lépés:
1. Ellenőrizni kell, hogy a /root/pico2/teszt/buildroot-external és a /projekt/teszt/buildroot-external ugyanarra a könyvtárra oldódik-e fel, illetve az előbbi létezik-e.
2. Ezután a tinyalsa-custom csomagot kell elsőként futtatni naplófájlba irányítva, hogy az első konkrét hiba megmaradjon. A teljes csomagtesztet és az output törlését addig nem szabad megismételni.


### Izolált Buildroot csomagpróba – a cross-compiler nem indítható – 2026-12-08

A felhasználó lefuttatta a tinyalsa-custom célt naplózva. Az external útvonalak ellenőrzése igazolta, hogy `/root/pico2/teszt/buildroot-external` és `/projekt/teszt/buildroot-external` ugyanarra a könyvtárra oldódik fel; az external.mk mindkét útvonalon elérhető.

A csomagbuild a `toolchain-external-custom` konfigurálásánál állt le, még a TinyALSA fordításának megkezdése előtt. A Buildroot ezt a fordítót próbálta indítani:
`/root/pico2/teszt/work/luckfox-pico/sysdrv/tools/linux/toolchain/arm-rockchip830-linux-uclibcgnueabihf/bin/arm-rockchip830-linux-uclibceabihf-gcc`
A naplóban szereplő pontos binárisnév helyesen: `arm-rockchip830-linux-uclibcgnueabihf-gcc`; a parancs `-v` futtatásakor a shell/Buildroot sikertelen végrehajtást jelzett. A make kilépési kódja 2, a hiba a `toolchain-external-custom/.stamp_configured` lépésnél történt.

Ezért jelenleg nem állapítható meg, hogy a fordító hiányzik, hibás jogosultságú, noexec fájlrendszeren van, vagy a host rendszerből hiányzik a futtatásához szükséges ELF interpreter/dinamikus könyvtár. A korábbi SDK-keresés a toolchaint a SDK gyökeréhez viszonyított `tools/linux/toolchain/...` helyen találta; a Buildroot által használt `sysdrv/tools/linux/toolchain/...` útvonalat most külön össze kell vetni.

Következő lépés: read-only ellenőrzés a két lehetséges GCC útvonalon (`ls -l`, `file`, `readelf -l`, `ldd`) és a fájlrendszer mount opcióin. Ne módosítsuk még a defconfigot, toolchain fájlokat vagy teszt outputot.


### Toolchain hiba oka – izolált teszt eltérő Buildroot forrásmélysége – 2026-12-08

A felhasználó által lefuttatott ellenőrzés igazolta:
- A GCC létezik és végrehajtható jogosultságú a `$SDK_DIR/tools/linux/toolchain/arm-rockchip830-linux-uclibcgnueabihf/bin/` könyvtárban.
- A GCC x86-64 ELF, dinamikus interpretere `/lib64/ld-linux-x86-64.so.2`.
- A `sysdrv/tools/linux/toolchain/...` alatti párja nem létezik.
- Az SDK-t tartalmazó fájlrendszer ext4, `rw,relatime`; `noexec` nincs a mount opciók között.

A repo `config/buildroot/luckfox_pico_defconfig` fájljában jelenleg:
`BR2_TOOLCHAIN_EXTERNAL_PATH="../../../../tools/linux/toolchain/arm-rockchip830-linux-uclibcgnueabihf"`

Ez a relatív útvonal a normál vendor Buildroot forrásfához van igazítva: `$SDK/sysdrv/source/buildroot/buildroot-2023.02.6`. Az izolált tesztben viszont a Buildroot forrás egy extra könyvtárszinttel mélyebben van: `$SDK/sysdrv/source/buildroot/buildroot-2023.02.6-external-test/buildroot-2023.02.6`. Emiatt ugyanaz a négy szintű relatív útvonal a `$SDK/sysdrv/tools/...` helyre oldódik fel, nem a `$SDK/tools/...` helyre. Ez magyarázza a `toolchain-external-custom` konfigurációs hibát; a GCC önmagában nem hibás és nem hiányzik.

Fontos: a normál vendor buildhez tartozó defconfig relatív útvonalát nem szabad globálisan egy szinttel módosítani, mert az eredeti SDK Buildroot elrendezésében a négy szint a helyes. A javításnak kizárólag az izolált tesztszkriptben kell történnie: a teszt számára előállított ideiglenes/teszt defconfigban a toolchain útvonalat az aktuális SDK abszolút GCC/toolchain könyvtárára kell átállítani, vagy a teszt Buildroot forrásfájának útvonalához megfelelő öt szintre kell igazítani. A konfigurációmódosítás előtt diffet és felhasználói jóváhagyást kell kérni.

A csomagfordítás még nem indult el; a következő javítás után újra kell futtatni a toolchain ellenőrzést és csak ezután a TinyALSA csomagot.


### Izolált Buildroot toolchain útvonaljavítása – 2026-12-08

A felhasználó jóváhagyta, hogy a toolchain útvonalhibát kizárólag az izolált tesztszkriptben javítsuk; a normál firmware-build defconfigja változatlan marad.

A `scripts/test-external-packages.sh` módosítása a main ágon:
- a szkript ellenőrzi, hogy a forrás defconfig pontosan egy `BR2_TOOLCHAIN_EXTERNAL_PATH` sort tartalmaz;
- létrehozza az output könyvtárban a `test_defconfig` fájlt az eredeti defconfigból;
- ebben kizárólag a toolchain relatív útvonalát állítja át öt szintű `../` útvonalra, amely az izolált teszt Buildroot forrásfájából a SDK gyökerében lévő `tools/linux/toolchain/...` könyvtárra mutat;
- a `defconfig` cél ezt a tesztpéldányt használja, az eredeti `config/buildroot/luckfox_pico_defconfig` nem módosul;
- az `olddefconfig` és a három saját csomag buildelési lépése változatlan.

Commit: `44104541ccc618aeeffc0c7144199dfb3526a08c` (`Fix isolated Buildroot toolchain relative path`). A módosítás GitHubon a `main` ágra került. A szkript tényleges újrafuttatása és a cross-compiler konfiguráció sikeressége még nincs igazolva. Következő lépés a friss main lehúzása és az izolált csomagteszt újrafuttatása; a korábbi output könyvtárban már van `.config`, ezért azt nem szabad felülírni. Új, külön `BR2_TEST_OUTPUT` útvonalat kell megadni, vagy a régi output megőrzése mellett külön új tesztforrás/output könyvtárat kell választani.


### Izolált Buildroot csomagfordítások sikeresek – 2026-12-08

A felhasználó visszajelzése alapján a javított `scripts/test-external-packages.sh` futása sikeresen befejeződött. A három saját Buildroot csomag fordítása sikeres:

- `tinyalsa-custom`
- `minimp3`
- `hangd`

A használt, elkülönített Buildroot output könyvtár:
`/projekt/teszt/work/luckfox-pico/sysdrv/source/buildroot/buildroot-2023.02.6-external-test2/output`

Ez a siker igazolja az izolált tesztkörnyezetben:
- a javított, teszt-defconfigban használt külső toolchain relatív útvonal működését;
- a `BR2_EXTERNAL` külső csomagfa betöltését és a saját csomagcélok elérését;
- a TinyALSA, minimp3 és hangd csomagok sikeres Buildroot fordítását.

A felhasználó kifejezetten megerősítette, hogy a teljes firmware és a hardveres működés ettől még nincs tesztelve. Ennek megfelelően a következőket továbbra sem tekintjük igazoltnak:
- a teljes vendor SDK / firmware build;
- a végleges rootfs és UBIFS image elkészülte;
- a rootfs/UBIFS méret illeszkedése a 85 MB-os rootfs partícióhoz;
- SPI NAND flash-elés és boot;
- Ethernet, SSH, Mosquitto, MC, I²C3, watchdog és hangkimenet runtime működése a saját firmware-rel;
- a hangd és a többi program tényleges működése a Luckfox Pico Plus hardveren.

Fontos: ez csomagszintű, izolált Buildroot teszt; nem azonos a teljes firmware elkészítésével. A további lépések előtt érdemes a sikeres outputban ellenőrizni a telepített target fájlokat, a staging tartalmat és a csomagok build-stampjeit, majd külön lépésként előkészíteni a teljes SDK buildet. A meglévő teszt outputot meg kell őrizni; a korábbi, másik tesztútvonal outputját nem szabad felülírni.


### Következő ellenőrzés – sikeres csomagbuild outputjának vizsgálata – 2026-12-08

A három saját csomag sikeres izolált fordítása után a következő lépés kizárólag az elkészült output tartalmának read-only ellenőrzése. A vizsgálandó output:
`/projekt/teszt/work/luckfox-pico/sysdrv/source/buildroot/buildroot-2023.02.6-external-test2/output`

A korábbi tesztoutputokat és a normál vendor Buildroot könyvtárat meg kell őrizni. Nem kell újra futtatni a teljes tesztszkriptet, nem kell törölni vagy felülírni a meglévő outputot, és ebben a lépésben semmilyen konfiguráció- vagy forrásmódosítás nem történik.

Ellenőrizendő:
- a `target/usr/bin/hangd`, `target/usr/bin/tinyplay`, `target/usr/bin/tinymix`, `target/usr/bin/tinypcminfo` fájlok megléte és fájltípusa;
- a TinyALSA és minimp3 staging fejlécek/könyvtárak jelenléte;
- a három csomag `output/build/` könyvtára és build-stampjei;
- a `.config` releváns opciói és a target rootfs mérete.

Ezek az ellenőrzések még nem történtek meg. A teljes firmware build, UBIFS méretellenőrzés, flash-elés és hardveres teszt továbbra is nyitott.


### Izolált Buildroot output – a telepített programok üresek – 2026-12-08

A felhasználó ellenőrizte a következő outputot:
`/projekt/teszt/work/luckfox-pico/sysdrv/source/buildroot/buildroot-2023.02.6-external-test2/output`

Megfigyelések:
- A `target/usr/bin/hangd`, `tinyplay`, `tinymix` és `tinypcminfo` fájlok léteznek, végrehajtható jogosultságúak, de mind a négy **0 bájtos**. A `file` mindegyikre `empty` eredményt adott.
- A felhasználó által futtatott staging fejléc-keresés nem adott találatot. Ez még nem zárja ki, hogy a staging sysroot máshol vagy symlinkként van; a tényleges `output/staging` és `output/host/.../sysroot` elrendezést célzottan ellenőrizni kell.
- Mindhárom csomag buildkönyvtára létezik, és mindháromnál vannak build/install stamp fájlok. A hangd és TinyALSA esetében `.stamp_target_installed` is látható; minimp3 esetében `.stamp_staging_installed` és `.stamp_target_installed` is látható.
- A buildkönyvtárak/stamp fájlok megléte a Buildroot lépések lefutását jelzi, de **nem bizonyítja**, hogy a telepített fájlok érvényes binárisok vagy fejlécek.
- A `du` szerint az output target könyvtár 20 MiB, a build könyvtár 488 MiB. Ez nem végleges rootfs/UBIFS méret, és nem hasonlítható közvetlenül a 85 MB-os partícióhoz.
- A parancs bemásolt része a 4. pont után összecsúszott; emiatt az 5. konfigurációs grep és a további staging/target ellenőrzés kimenete nem tekinthető érvényesnek. A `.config` releváns opciói ebből a futásból nem igazoltak.

Következtetés: a korábbi „sikeres csomagfordítás” státuszt pontosítani kell. A Buildroot csomagcélok lefutottak és telepítési stampjeik létrejöttek, de a négy telepített program 0 bájtos, ezért jelen állapotban használhatatlanok. A hiba okát még nem ismerjük; lehet hibás buildkimenet, hibás install forrás, vagy a tesztelés/telepítés során létrejött üres fájl. Nem szabad teljes firmware buildet indítani, amíg a forrás build artefaktumait és a staging sysrootot nem ellenőriztük.

Következő lépés: read-only vizsgálat a csomag buildkönyvtárakban lévő eredeti `hangd` és TinyALSA utility fájlokra, a minimp3 fejléc forrására, a staging symlink/sysroot tényleges helyére, valamint a target fájlok inode/méret/típus adataira. A meglévő outputot meg kell őrizni; új build vagy módosítás csak a hiba azonosítása és külön jóváhagyás után.


### Izolált Buildroot output – a fordítások jók, a target telepítés üres – 2026-12-08

A felhasználó további read-only vizsgálata pontosította az előző megállapításokat:

- A `output/build/hangd-0.5.1/hangd` ténylegesen elkészült: 131 792 bájtos, ARM 32-bit EABI5 PIE ELF, dinamikus interpreterrel `/lib/ld-uClibc.so.0`.
- A TinyALSA négy utility-je a csomag buildkönyvtárában tényleges ARM ELF bináris: `build/utils/tinyplay` kb. 22 KiB, `tinymix` kb. 22 KiB, `tinycap` kb. 17 KiB, `tinypcminfo` kb. 13 KiB.
- A minimp3 80 KiB-os `minimp3.h` fejléc megvan a csomag buildkönyvtárában.
- A Buildroot target sysroot tényleges helyén, `output/host/arm-buildroot-linux-uclibcgnueabihf/sysroot/usr/` alatt megvannak a `tinyalsa/asoundlib.h`, `minimp3.h` és `lib/libtinyalsa.so` fájlok. Tehát a korábbi staging keresés azért nem adott találatot, mert a vizsgált `output/staging` útvonal nem létezik; a tényleges sysrootban a staging fájlok megvannak.
- Az `output/staging` nem létezik. A `readlink -f` kimenete a `/root/pico2/.../output/staging` útvonalat írta ki, de nem igazolta, hogy ez létező symlink vagy működő staging útvonal. Ezt külön kell tisztázni.
- Ezzel szemben a `output/target/usr/bin/hangd`, `tinyplay`, `tinymix`, `tinypcminfo` továbbra is 0 bájtosak. A buildkönyvtári eredeti binárisok tehát nem üresek; a hiba a target telepítés/target könyvtár környezetében keletkezik, vagy a target könyvtárat utólag valami felülírta. A pontos ok még nincs azonosítva.
- A `.config` lekérdezés kimenete nem jelent meg, mert a felhasználó által bemásolt parancs vége összecsúszott. A konfigurációs kapcsolók aktuális értékét ezért még nem rögzítjük.

Következtetés: a csomagok forrásletöltése, konfigurálása, fordítása, valamint a fejlécek és TinyALSA staging library telepítése bizonyított. A hangd és TinyALSA target binárisok buildtermékei érvényes ARM ELF fájlok, de a Buildroot target fájlrendszerbe telepített példányok 0 bájtosak. A korábbi „sikeres csomagfordítás” állítás tehát fordítási szintig helyes, de a target install jelenleg hibás/ellentmondásos. Teljes firmware build továbbra sem indítható.

Következő lépés: a Buildroot package install lépésének és a target könyvtár pontos útvonalának read-only vizsgálata. Külön ellenőrizendő a `TARGET_DIR` és `STAGING_DIR` feloldása, a target fájlok inode-ja/típusa, a Buildroot csomag telepítési parancsainak dry-run vagy naplónyoma, valamint az, hogy a target fájlok nulla bájtos állapota a csomag install után vagy más folyamatból származik-e. Az outputot meg kell őrizni; javítás és újrafuttatás csak a hiba okának azonosítása és felhasználói jóváhagyás után.


### Izolált Buildroot target telepítési útvonal – azonos build/target fájlok helyett külön inode-ok – 2026-12-08

A legutóbbi kimenet alapján:
- A buildkönyvtárban lévő négy program érvényes, nem üres ARM ELF, míg a target példányok 0 bájtosak és SHA256 értékük az üres fájl SHA256 értékével egyezik.
- A build és target fájlok inode-ja eltér, tehát nem hardlinkek; a target példányok külön üres fájlok.
- `output/target` könyvtár a megadott `/projekt/...` útvonalon létezik, normál könyvtárként jelenik meg. A `readlink -v` „Invalid argument” üzenete önmagában nem bizonyít symlinket; a `readlink -f` viszont a `/root/pico2/teszt/.../output/target` kanonikus útvonalat adta. Ez arra utal, hogy a két útvonal ugyanarra a feloldott helyre mutathat (pl. bind mount vagy útvonal alias), de ezt `stat -Lc` és `findmnt` nélkül nem szabad biztosra venni.
- A `make ... printvars VARS="TARGET_DIR STAGING_DIR HOST_DIR"` csak `HOST_DIR`-t írt ki. A TARGET_DIR/STAGING_DIR változó hiánya ebből a parancsból nem bizonyított, mert a printvars hívás/Buildroot változó-export viselkedése és a konfigurációs állapot nincs tisztázva.
- A felhasználó által bemásolt parancs vége ismét összecsúszott; a konfigurációs grep kimenete hiányzik. A `.config` opciók továbbra sincsenek igazolva.
- A `.stamp_target_installed` fájlok 0 bájtosak, ami a Buildroot stamp fájlok szokásos működése; a stamp megléte nem bizonyítja a telepített fájl tartalmát.

A pontos ok továbbra sem ismert. Különösen ellenőrizendő, hogy a tesztelőszkript vagy Buildroot `TARGET_DIR` nem egy másik outputra/útvonalra oldódik-e fel, illetve hogy a target üres fájlokat melyik művelet hozta létre. Következő lépés: ellenőrizni a `/projekt` és `/root/pico2` útvonalak mount/realpath azonosságát, a Buildroot `.config` meglétét, a `TARGET_DIR`/`STAGING_DIR` make változók pontos értékét, valamint a package install parancsokat a Buildroot `make -n` dry-run kimenetében. Nem szabad új buildet vagy fájlmódosítást végezni, amíg a diagnosztika nem azonosítja az okot.


### Izolált Buildroot output – a .config üres, a dry-run célok nem érhetők el – 2026-12-08

A felhasználó legutóbbi read-only diagnosztikája alapján:

- A `realpath` szerint a `/projekt/teszt/...` és a tényleges `/root/pico2/teszt/...` útvonal ugyanarra az output könyvtárra oldódik fel. A `findmnt -T` szerint az output az ext4 `/dev/sda2` gyökérfájlrendszeren van; külön mount nem látszik.
- Az `output/.config` fájl **0 bájtos** (módosítási idő: 2026-12-08 10:59). Ez a legfontosabb új megállapítás: az outputban jelenleg nincs érvényes Buildroot konfiguráció.
- Emiatt a korábbi `make printvars` futás csak `BASE_DIR` és `HOST_DIR` változókat adott vissza; `TARGET_DIR` és `STAGING_DIR` nem jelent meg. A konfigurációs grep sem adott találatot.
- A `make -n ... hangd-reinstall tinyalsa-custom-reinstall` nem talált `hangd-reinstall` szabályt. A parancs nem hajtott végre telepítést; a hiba önmagában nem bizonyít csomag- vagy install hibát, mert az output .config üres, és a hívásból a korábban használt BR2_EXTERNAL környezet is hiányzott.
- A korábban ellenőrzött build artefaktumok továbbra is érvényes ARM ELF fájlok, míg a target példányok 0 bájtosak. A build/target tartalmi eltérés igazolt, de az üres target fájlok keletkezésének oka továbbra sem ismert.

Következtetés:
A `buildroot-2023.02.6-external-test2/output` könyvtár jelenlegi állapota konfiguráció szempontjából sérült vagy legalábbis hiányos: a .config üres. A korábbi build stampjei és a buildkönyvtárban maradt binárisok nem elegendők ahhoz, hogy az outputot érvényes, újrafelhasználható Buildroot buildállapotnak tekintsük. Nem szabad erre az outputra teljes firmware buildet alapozni.

A következő lépés még nem a konfiguráció újragenerálása. Előbb read-only módon meg kell vizsgálni:
1. a `scripts/test-external-packages.sh` aktuális main verziójában, hogy milyen feltételek mellett hozza létre és tölti fel a .config fájlt;
2. a `test_defconfig` és az output .config fájlok méretét, idejét és tartalmát;
3. a Buildroot `.br2-external.mk` fájlt, illetve a wrapper Makefile-t;
4. hogy a tesztelőszkript melyik parancs vagy megszakítás után hagyhatta a .config fájlt 0 bájtosan.

Ne futtassunk `defconfig`, `olddefconfig`, package reinstall/rebuild, clean vagy teljes build célokat, és ne töröljük az outputot, amíg a .config kiürülésének oka nem tisztázott. A javítási tervet és diffet külön jóváhagyásra kell bemutatni.


### Izolált Buildroot .config anomália – a teszt-defconfig és BR2_EXTERNAL épek – 2026-12-08

A felhasználó további read-only vizsgálata:

- A helyi `scripts/test-external-packages.sh` releváns részei szerint:
  - ha az outputban már létezik `.config`, a szkript leáll (47. sor környéke);
  - a szkript exportálja/beadja a `BR2_EXTERNAL` útvonalat;
  - a `test_defconfig` fájlt az eredeti defconfigból állítja elő;
  - `defconfig`, majd `olddefconfig` futtatásával generálja a konfigurációt;
  - a csomagcélokat külön make hívásokkal indítja.
- Az output `test_defconfig` fájlja 2255 bájtos, 2026-12-08 10:49:22 időbélyeggel, és tartalmazza a teszt Buildroot forrásmélységéhez javított, ötszintű toolchain relatív útvonalat.
- Az output `.config` fájlja 0 bájtos, időbélyege 2026-12-08 10:59:54.
- Az output `.br2-external.mk` fájlja 457 bájtos, 11:03-as időbélyeggel; a `TESZT` external fát és a `/projekt/teszt/buildroot-external` útvonalat helyesen regisztrálja.
- Az output wrapper Makefile a tényleges Buildroot forrásfára mutat, a wrapper önmagában normálisan delegálja a célokat a forrás Makefile-nak.

Következtetés:
A teszt-defconfig és a BR2_EXTERNAL regisztráció megvan. A .config 0 bájtos állapota a teszt-konfiguráció generálása után, később keletkezett; a pontos kiváltó parancs/művelet nem ismert. A szkript meglévő .config esetén történő védelmi leállása miatt a jelenlegi outputot nem szabad a tesztelőszkripttel újraindítani vagy felülírni.

Következő lépés: kizárólag read-only módon ellenőrizni a szkript teljes 35–90. sorát, a fájlok pontos időbélyegét, és ha rendelkezésre áll, a shell history 10:49–11:03 közötti releváns parancsait. Ne futtassunk defconfig/olddefconfig, reinstall/rebuild, clean vagy build célokat, és ne írjuk a .config fájlt. A helyreállítás előtt azonosítani kell, mi ürítette ki a konfigurációt; szükség esetén külön, új output könyvtár használata lehet a biztonságos út, de erről előbb tervet kell bemutatni.


### .config kiürülésének időablaka pontosítva – 2026-12-08

A felhasználó további vizsgálata:

- A `.config` birth time: 2026-12-08 10:49:25.367; módosítási és ctime: 10:59:54.039; méret: 0 bájt.
- A `test_defconfig` 10:49:22-kor jött létre, 2255 bájt, ép.
- A `.br2-external.mk` 10:49:22-kor jött létre, majd 11:03:22-kor módosult; továbbra is a helyes `/projekt/teszt/buildroot-external` external fát regisztrálja.
- A tesztelőszkript 67–72. sora a `defconfig`, majd `olddefconfig` parancsot futtatja; a 78–83. sor a három csomagot fordítja. A 47–52. sor a meglévő `.config` puszta létezése esetén leáll.
- A csomag stamp idők szerint a hangd telepítési stampje 10:54-kor, a TinyALSA target install stampje 10:53-kor készült; a `.config` kiürülésének időpontja ezek után van.
- A szűrt shell history nem mutatott olyan releváns parancsot, amely egyértelműen kiürítené a fájlt. A history parancs csak grep-pel szűrt kivonat volt, így ebből nem bizonyítható, hogy nem történt ilyen művelet.
- A `lsattr` mindkét konfigurációs fájlnál csak a szokásos extents (`e`) attribútumot jelezte; immutable attribútum nincs.
- A parancs futásakor megjelent `bash: c: command not found` üzenet külön shell parancshiba; a bemutatott kimenet alapján nem magyarázza a korábban, 10:59:54-kor történt .config módosítást.

Következtetés:
A .config a konfigurálás után és a csomagfordítások után, 10:59:54-kor vált 0 bájtossá. A konkrét kiváltó parancs továbbra sem azonosított. A legjobb következő read-only vizsgálat a bash history nem szűrt, időbélyeges lekérése a 10:49–11:03 időablakra (ha a shell history tárol timestampet), például `HISTTIMEFORMAT='%F %T ' history` vagy `fc -ln` releváns parancsszámokkal. Ha nincs timestamp vagy nincs megőrzött előzmény, az ok utólag nem bizonyítható. Ne módosítsuk a jelenlegi outputot; új, külön output könyvtár használata lehet majd a biztonságos újratesztelés, előzetes terv és felhasználói jóváhagyás után.


### A .config kiürülésének oka azonosítva – 2026-12-08

A felhasználó időbélyeges Bash historyja egyértelműen megmutatta az okot. A 2331. history-bejegyzés 2026-12-08 10:59:54-kor:

```bash
grep -E '^(BR2_PACKAGE_(TINYALSA_CUSTOM|MINIMP3|HANGD|MBEDTLS)=|BR2_TOOLCHAIN_EXTERNAL_PATH=)' > "$OUT/.config"
```

A parancs végén a `>` shell átirányítás a `$OUT/.config` fájlt kimenetként nyitja meg, és azonnal nullára csonkolja. Ez pontosan megegyezik a fájl statisztikájában szereplő 10:59:54.039 módosítási idővel. A Buildroot nem ürítette ki a konfigurációt; egy ellenőrző grep parancs hibás kimeneti átirányítása okozta.

Helyes, csak olvasó parancs:

```bash
grep -E '^(BR2_PACKAGE_(TINYALSA_CUSTOM|MINIMP3|HANGD|MBEDTLS)=|BR2_TOOLCHAIN_EXTERNAL_PATH=)' "$OUT/.config"
```

Következmény: a korábban elkészült buildtermékek és telepített target fájlok ettől nem törlődtek; a Buildroot konfigurációs fájl viszont elveszett. A korábbi csomagfordítások sikerességét a tényleges ARM ELF buildtermékek igazolják, de a konfigurációs állapot jelenleg nem állítható helyre pusztán a 0 bájtos `.config`-ból. A következő teszthez külön új output könyvtár javasolt; a meglévő outputot meg kell őrizni. Új konfigurálást/buildet csak előzetes felhasználói jóváhagyás után szabad indítani.


### Újrateszt jóváhagyva – external-test3 – 2026-12-08

A felhasználó jóváhagyta az új, elkülönített Buildroot tesztfutást. A sérült `external-test2/output` és a teljes `external-test2` forrásfa megőrzendő; ezekre semmilyen törlő, konfiguráló vagy build művelet nem futhat.

A main ági `scripts/test-external-packages.sh` támogatja a két szükséges felülírást:
- `BR2_TEST_SOURCE`: izolált Buildroot forrásfája
- `BR2_TEST_OUTPUT`: külön output könyvtár

Az engedélyezett új célútvonalak:
- Forrás: `/projekt/teszt/work/luckfox-pico/sysdrv/source/buildroot/buildroot-2023.02.6-external-test3`
- Output: `/projekt/teszt/work/luckfox-pico/sysdrv/source/buildroot/buildroot-2023.02.6-external-test3/output`

A tesztet a felhasználó helyi Linux terminálján kell elindítani, mert az asszisztens nem rendelkezik hozzáféréssel a `root@sun` gép shelljéhez. Indítás előtt ellenőrizni kell, hogy a két új útvonal még nem létezik; ha bármelyik már létezik, meg kell állni, nem szabad felülírni.

Jóváhagyott futtatási paraméterezés:
```bash
BR2_TEST_SOURCE="$SDK/sysdrv/source/buildroot/buildroot-2023.02.6-external-test3" \
BR2_TEST_OUTPUT="$SDK/sysdrv/source/buildroot/buildroot-2023.02.6-external-test3/output" \
bash scripts/test-external-packages.sh
```

A szkript új forrásfát bont ki, a saját toolchain-útvonallal létrehozza a tesztkonfigurációt, majd lefordítja a `tinyalsa-custom`, `minimp3` és `hangd` csomagokat. Teljes firmware buildet vagy hardveres tesztet ez nem jelent. Az eredmény csak a felhasználó futtatása és a kimenet visszaküldése után rögzíthető.


## GitHub Actions teljes firmware build – 2026-12-08

A felhasználó kérésére a tesztelés a GitHub Actions rendszerbe került. A `main` ágra került workflow:
- fájl: `.github/workflows/firmware.yml`
- commit: `b2cf73ec5033786d5ce7f0613c2d7661aebafad8`
- workflow run: `48037512144`
- futás URL: https://github.com/kohalmi666/teszt/actions/runs/48037512144
- első trigger: `push` a `main` ágra, 2026-12-08 10:13:45 UTC
- aktuális rögzített állapot a jegyzet frissítésekor: futás `in_progress`, a runner setup és checkout sikeres, a tárhely-előkészítő lépés folyamatban. Teljes fordítási eredmény még nincs.

A workflow:
- Ubuntu 22.04 x86_64 runneren fut (Luckfox SDK támogatott buildkörnyezete);
- push és pull request esetén automatikusan, továbbá kézzel `workflow_dispatch` útján is elindítható;
- telepíti a vendor buildhez szükséges host csomagokat;
- letölti a rögzített SDK commitot;
- alkalmazza a saját board/Buildroot konfigurációt és kernel patcheket;
- meghívja a `scripts/build-firmware.sh` szkriptet, amely a vendor `./build.sh all` teljes folyamatát futtatja (U-Boot, kernel, Buildroot, média/app komponensek és firmware image csomagolás);
- ellenőrzi a `update.img`, `rootfs.img`, `oem.img`, `userdata.img` képeket, valamint a hét exportált program ARM ELF architektúráját;
- feltölti a firmware képeket, a hét programot és SHA256 manifestet a futás artifactjai közé.

A workflow commitja előtti előkészítő commitok:
- `2002180a0a579865b60cd3bc36c6eebce27f885d`: bootstrap javítások;
- `8303aa2308d77e20ada77ef0df1d90c4613d735a`: README CI leírás;
- `60cc5abfda6150692ba743edfde1d30ac77f3c7e`: teljes build és helyi reprodukálás dokumentációja.

### Bootstrap hibajavítás

A vizsgálat a vendor rögzített `project/build.sh` forrásában igazolta, hogy a `.BoardConfig.mk` tartalmat csak akkor tölti be, ha a fájl szimbolikus link (`[ -L "$BOARD_CONFIG" ]`). A korábbi bootstrap közönséges fájlként másolta oda, ezért a friss SDK checkout buildje nem töltötte volna be a board változóit.

A javított `scripts/bootstrap-sdk.sh`:
- a teljes SDK történet klónozása helyett a rögzített commitra végez `git fetch --depth 1` műveletet;
- a saját board configot a vendor `project/cfg/BoardConfig_IPC/` könyvtárába másolja;
- a vendor által várt relatív `.BoardConfig.mk` symlinket hozza létre;
- változatlanul ellenőrzi és alkalmazza mindkét kernel patch-et;
- a saját Buildroot defconfigot a vendor által használt helyre másolja.

### Buildelési korlát

A GitHub-hosted nyilvános Ubuntu runner dokumentált standard erőforrása 4 CPU, 16 GB RAM és 14 GB SSD. A workflow eltávolít néhány buildhez nem szükséges előre telepített nagy SDK-t, de a teljes Luckfox SDK build még így is elérheti a tárhelykorlátot. Ezt a tényleges futás dönti el; az eredményig a teljes build nem tekinthető igazoltnak. A fizikai panel bootolása/perifériatesztje GitHub Actions-ben nem végezhető el.

A workflow action-verziók a létrehozáskor elérhető aktuális stabil verziókra vannak állítva: `actions/checkout@v7.0.1`, `actions/upload-artifact@v7.0.2`.


### CI futás – bootstrap sikeres, teljes fordítás folyamatban

A workflow run `48037512144` állapotfrissítése a GitHub Jobs API alapján:
- runner setup: sikeres;
- projekt checkout: sikeres;
- runner tárhely-előkészítés: sikeres;
- host függőségek telepítése: sikeres;
- bash szintaktikai ellenőrzés: sikeres;
- rögzített SDK shallow fetch + konfiguráció bootstrap: sikeres;
- teljes `./scripts/build-firmware.sh` / vendor `./build.sh all`: folyamatban;
- image és ARM ELF ellenőrzés: még nem indult;
- artifact feltöltés: még nem indult.

A teljes build még nem tekinthető sikeresnek. A build step logja a futás közben a GitHub log letöltő API-n keresztül még nem volt elérhető (404, a futó stephez nincs lezárt log artifact). A következő mérvadó ellenőrzés a run végállapota, a job step-ek és a feltöltött artifactok.


## Teljes GitHub Actions firmware build – SIKERES – 2026-12-08

A korábban folyamatban lévő GitHub Actions futás befejeződött, és a teljes firmware build sikeres.

### Futtatás

- Workflow: `Luckfox Pico Plus firmware`
- Run ID: `48037512144`
- URL: https://github.com/kohalmi666/teszt/actions/runs/48037512144
- Állapot: `completed`
- Eredmény: `success`
- Build commit: `b2cf73ec5033786d5ce7f0613c2d7661aebafad8`
- Build idő: 2026-12-08 11:01:49 UTC
- Workflow frissítve/befejezve: 2026-12-08 11:01:57 UTC
- Runner: Ubuntu 22.04 x86_64
- SDK commit: `824b817f889c2cbff1d48fcdb18ab494a68f69d1`
- Buildroot: 2023.02.6
- Toolchain: `arm-rockchip830-linux-uclibcgnueabihf`, GCC 8.3.0

A GitHub Jobs API szerint a teljes kilenc munkalépés mindegyike `success`, különösen:
- SDK bootstrap;
- U-Boot, kernel, Buildroot és firmware build;
- firmware image-ek és ARM ELF binárisok ellenőrzése;
- artifact feltöltése.

### Artifact

- Artifact ID: `16161450908`
- Név: `luckfox-pico-plus-firmware-b2cf73ec5033786d5ce7f0613c2d7661aebafad8`
- Méret: 174,564,504 bájt (kb. 166.5 MiB)
- GitHub artifact SHA256 digest: `4c27d209191192a08423d12c7f576fd1162f5f1ea31462733254e2dd34f70709`
- Lejárat: 2027-01-07 11:01:50 UTC
- A felhasználó által letöltött ellenőrző példány a munkakörnyezetben: `/mnt/data/luckfox-pico-plus-firmware.zip`.

Az artifact 18 fájlt tartalmaz, ebből:
- 9 firmware/image bináris: `update.img`, `rootfs.img`, `oem.img`, `userdata.img`, `boot.img`, `uboot.img`, `idblock.img`, `env.img`, `download.bin`;
- `BUILD_MANIFEST.txt`;
- a 7 saját program: `hangd`, `mosquitto`, `mosquitto_pub`, `mosquitto_sub`, `tinyplay`, `tinymix`, `tinypcminfo`;
- `VERZIOK.txt`.

### Image méretek a letöltött artifactban

| Fájl | Méret |
|---|---:|
| `update.img` | 87,163,466 bájt |
| `rootfs.img` | 60,293,120 bájt |
| `oem.img` | 19,922,944 bájt |
| `userdata.img` | 1,966,080 bájt |
| `boot.img` | 3,723,776 bájt |
| `uboot.img` | 262,144 bájt |
| `env.img` | 262,144 bájt |
| `idblock.img` | 188,416 bájt |
| `download.bin` | 268,736 bájt |

### Független artifact ellenőrzés

A GitHub által előállított artifactot letöltöttem és a ZIP tartalmát helyben átnéztem. A `BUILD_MANIFEST.txt` minden felsorolt fájljára újraszámolt SHA256 hash egyezett: **17/17 ellenőrzés sikeres**. A ZIP-ben mind a kilenc firmware/image bináris és mind a hét exportált program valóban jelen van.

A workflow által futtatott ellenőrzés igazolta:
- a négy fő image (`update.img`, `rootfs.img`, `oem.img`, `userdata.img`) nem üres;
- a hét exportált program végrehajtható;
- mind a hét program ARM ELF architektúrájú.

### Verziók

- hangd: 0.5.1
- minimp3: `48e3a085f0e1a99446b34614e1e7f17f09dc2e82`
- TinyALSA: `a7cd26a17fe2add2ff38d2f281ed0b919187a068`
- Mosquitto: Buildroot 2.0.18
- Mbed TLS: Buildroot 2.28.5

### Értelmezés / még hátralévő hardveres ellenőrzések

A CI teljes fordítási és csomag-ellenőrzési szakasza sikeres. Ez még nem igazolja, hogy a kész image a fizikai Luckfox Pico Plus panelen bootol, illetve hogy Ethernet, I²C3, watchdog és hang megfelelően működik. Ezekhez a panelen végzett teszt szükséges. A rootfs image 60,293,120 bájt méretű, ami kisebb a 85 MB-os rootfs partíció határánál; a végső gyári flashing/boot teszt előtt a pontos partíció- és image-kezelést is ellenőrizni kell.


## Telepítési útmutató – SPI NAND, Luckfox Pico Plus – 2026-12-08

A CI artifact teljes csomagja:
`luckfox-pico-plus-firmware.zip`.

A firmware-t tartalmazó csomag belső útvonala:
`work/luckfox-pico/output/image/update.img`.

Az artifact további különálló image-eket is tartalmaz (`boot.img`, `idblock.img`, `uboot.img`, `rootfs.img`, `oem.img`, `userdata.img`, `env.img`, `download.bin`), de a normál teljes firmware telepítéshez a Rockchip csomagolt `update.img` fájlt kell használni; a többi image-et nem szabad kézzel, önkényes címekre írni.

### Windows – SocToolKit, teljes firmware-frissítés

A Luckfox Pico Plus hivatalos Flash Image leírása szerint SPI NAND-ra a SocToolKit teljes image upgrade használható:
1. RK Driver Assistant telepítése, Windows újraindítása.
2. SocToolKit megnyitása rendszergazdaként.
3. A firmware ZIP kibontása, majd a belső `work/luckfox-pico/output/image/update.img` kiválasztása.
4. A board flash módba helyezése: BOOT gomb nyomva tartása USB Type-C adatkábel PC-hez csatlakoztatásakor, majd felengedés, amikor a SocToolKit Loader vagy MaskRom eszközt jelez.
5. A SocToolKit Firmware funkciójában a `update.img` kiválasztása, majd Upgrade.

A Luckfox Pico Plus modelloldala szerint a BOOT gomb letöltési módba teszi az eszközt. A Pico Plus Flash Image útmutató a Windows SocToolKit-ben a `RV1106` platform kiválasztását írja elő a SPI NAND frissítéshez; a hardver maga RV1103. Ez a vendor eszköz/útmutató platformválasztása, nem a panel típusának átnevezése.

Hivatalos leírás: https://wiki.luckfox.com/Luckfox-Pico-Plus-Mini/Flash-image/

### Linux – Ubuntu 22.04 x86_64, upgrade_tool

A Luckfox leírás a standalone `upgrade_tool` eljárást Ubuntu 22.04 x86_64 környezetben dokumentálja:
```bash
unzip upgrade_tool_v2.17.zip
cd upgrade_tool_v2.17_for_linux
sudo install -m 0755 upgrade_tool /usr/local/bin/upgrade_tool
sudo upgrade_tool -v
```

A boardot ugyanúgy flash módba kell tenni BOOT gomb + USB Type-C adatkapcsolat használatával. Ezután:
```bash
sudo upgrade_tool uf /path/to/update.img
```

A sikeres végállapot a tool kimenetében: `Upgrade firmware ok.`.

### Fontos óvintézkedések

- Ez SPI NAND teljes firmware update, nem MicroSD-kártyára írandó image.
- A normál teljes frissítéshez `update.img` kell, ne a `rootfs.img` vagy a többi önálló image.
- A teljes firmware frissítés felülírhatja a meglévő SPI NAND partíciókat, a régi `/userdata` tartalma is elveszhet. Előtte mentsd ki a fontos konfigurációkat és adatokat.
- A flash folyamat alatt ne húzd ki az USB-kábelt és ne kapcsold le a tápot.
- Sikertelen vagy megszakadt írás után ne kísérletezz külön image-ek véletlenszerű írásával; először a flash mód és a Rockchip eszköz kapcsolatát kell ellenőrizni.
- A sikeres flash még nem hardveres validáció: első boot után ellenőrizendő az Ethernet, SSH, I²C3, watchdog és hangkimenet.

Az elkészült `update.img` SHA256:
`26c70c0566748061202a780dbf90a350464aedf2001a2bd8f751d78484eb475f`.


## Végleges fordítási és telepítési leírás – 2026-12-08

A felhasználó kérésére külön, részletes dokumentáció készült mindkét telepítési platformra, valamint a reprodukálható teljes fordításra. Minden dokumentáció a `main` ágra került commitolásra.

### Új telepítési dokumentum – Windows és Linux

Fájl: `docs/INSTALL.md`  
Commit: `b2078a3649916c85fbb780c1c49be72c863d0071`

Tartalom:
- az Actions artifact letöltése és kibontása;
- a megfelelő `work/luckfox-pico/output/image/update.img` kiválasztása;
- az aktuális image SHA-256 hash ellenőrzése;
- Windows 10/11: RK Driver Assistant, SocToolKit v1.98, BOOT + USB flash mód, Firmware / Upgrade;
- Linux: Ubuntu 22.04 x86_64, upgrade_tool v2.17 telepítése és `upgrade_tool uf update.img`;
- első indítás, hardveres ellenőrzések és hibaelhárítás;
- figyelmeztetés az adatok mentésére és a teljes firmware frissítésére.

A Windows eljárás a Luckfox Pico Plus hivatalos Flash Image oldalát követi. A vendor leírása SocToolKit platformként RV1106-ot ír elő; a fizikai panel és a projekt célja továbbra is RV1103 Pico Plus. A Linux eljárás a vendor által dokumentált Ubuntu 22.04 x86_64 + upgrade_tool folyamat.

Hivatalos források:
- https://wiki.luckfox.com/Luckfox-Pico-Plus-Mini/Flash-image/
- https://files.luckfox.com/wiki/Luckfox-Pico/Software/SocToolKit_v1.98_20240705_01_win.zip
- https://wiki.luckfox.com/assets/files/upgrade_tool_v2.17-bfd48dcdba9fd8013872ca2abff19a8d.zip

### Teljes fordítási útmutató

Fájl: `docs/BUILD.md`  
Commit: `7efd63f77111472042b897563853885e1a5dee25`

Tartalom:
- Ubuntu 22.04 x86_64 host és a CI-vel egyező apt függőségek;
- tiszta `main` klónozás;
- `scripts/bootstrap-sdk.sh` működése, rögzített SDK commit, board symlink, defconfig és kernel patchek;
- `scripts/build-firmware.sh` és a teljes vendor `./build.sh all` folyamat;
- a három saját Buildroot-csomag fordításának helye a buildfolyamatban;
- kimeneti könyvtárak, image-ek, programok és GitHub Actions artifact;
- sikeres CI futás commitja, méretek és SHA-256;
- igazolt és hardveres próbát még igénylő funkciók.

### README frissítés

A főoldal rövid, végrehajtható clone/bootstrap/build parancsokat, valamint a telepítési és fordítási útmutatókra mutató linkeket kapott.
- első README dokumentációs commit: `1c2f80d75d761331306d0209e7d02287cb6c2cfe`
- linkek végső egyszerűsítése: `008fa366ec29355b36bd20a789fec608c71000a0`

### Artifact ZIP ellenőrzése

A letöltött `luckfox-pico-plus-firmware.zip` archívum tartalmát helyben is listáztuk:
- 9 firmware/image bináris: `update.img`, `rootfs.img`, `oem.img`, `userdata.img`, `boot.img`, `uboot.img`, `idblock.img`, `env.img`, `download.bin`;
- `BUILD_MANIFEST.txt`;
- 7 program: `hangd`, `mosquitto`, `mosquitto_pub`, `mosquitto_sub`, `tinyplay`, `tinymix`, `tinypcminfo`;
- `VERZIOK.txt`.

Az artifactban szereplő 17 SHA-256 bejegyzés egyezik az archívumban levő fájlok újraszámolt hash-eivel. A teljes `update.img` hash:
`26c70c0566748061202a780dbf90a350464aedf2001a2bd8f751d78484eb475f`.

A jelenlegi dokumentáció nem állítja, hogy a fizikai panelre már felírtuk a firmware-t; ez a telepítési lépés és az első boot/perifériateszt továbbra is a felhasználó hardverén végzendő.


## Video stack és CMA memória audit – a 2026-12-08-i CI firmware NINCS kitakarítva

A felhasználó rákérdezett, hogy a videós részek és a videónak fenntartott memória kikerültek-e a kész image-ből. A válasz: **nem**. A build konfigurációja és a már elkészült CI artifact konkrét ellenőrzése egyaránt bizonyítja, hogy a kamera/video/ISP stack továbbra is benne maradt, és a 24 MiB CMA heap beállítás sem változott.

Érintett firmware build:
- Project commit: `b2cf73ec5033786d5ce7f0613c2d7661aebafad8`
- Artifact: `luckfox-pico-plus-firmware-b2cf73ec5033786d5ce7f0613c2d7661aebafad8`
- Run: https://github.com/kohalmi666/teszt/actions/runs/48037512144

### 1. Közvetlen bizonyíték az elkészült image-ből

A CI artifact ZIP-et letöltöttem és a benne lévő image-eket vizsgáltam.

Az `env.img` strings kimenete:
```text
mtdparts=spi-nand0:256K(env),256K@256K(idblock),512K(uboot),4M(boot),30M(oem),6M(userdata),85M(rootfs)
sys_bootargs= ubi.mtd=6 root=ubi0:rootfs rootfstype=ubifs rk_dma_heap_cma=24M
```

Ez azt igazolja, hogy a ténylegesen csomagolt firmware bootargumentumai között a `rk_dma_heap_cma=24M` továbbra is szerepel.

Az `oem.img` UBI image nyers tartalmából keresett videó/ISP strings:
- `librockchip_mpp.so.1`
- `rkaiq_tool_server`
- `RK_MPI_VI_QueryChnStatus`
- `RK_MPI_VENC_GetChnAttr`
- `sample_demo_dual_camera`
- `rk_mpi_rgn_test`

Ezek közvetlen jelek arra, hogy az OEM image video/camera/ISP felhasználói stackből származó programot vagy könyvtárat tartalmaz. Ez több egyszerű Buildroot config-szimbólumnál: ténylegesen ellenőrzött build artifact.

### 2. Buildroot video csomagok

A `config/buildroot/luckfox_pico_defconfig` fájlban továbbra is:
```make
BR2_PACKAGE_LIBDRM=y
BR2_PACKAGE_LIBV4L=y
BR2_PACKAGE_LIBV4L_UTILS=y
```

### 3. Kernel camera/video/ISP modulok

A pinned SDK `sysdrv/source/kernel/arch/arm/configs/luckfox_rv1106_linux_defconfig` configban:
```make
CONFIG_CMA=y
CONFIG_MEDIA_SUPPORT=y
CONFIG_VIDEOBUF2_CMA_SG=y
CONFIG_V4L_PLATFORM_DRIVERS=y
CONFIG_VIDEO_ROCKCHIP_CIF=m
CONFIG_VIDEO_ROCKCHIP_ISP=m
CONFIG_VIDEO_IMX415=m
CONFIG_VIDEO_MIS5001=m
CONFIG_VIDEO_MIA1321=m
CONFIG_VIDEO_SC3336=m
CONFIG_ROCKCHIP_MULTI_RGA=m
CONFIG_DMABUF_HEAPS_ROCKCHIP_CMA_HEAP=y
CONFIG_DMA_CMA=y
```

Tehát a kamera capture, ISP, szenzor és RGA modulok fordítása sincs kikapcsolva.

### 4. Vendor media build és kamera fájlok

A projekt board config:
```make
export RK_BOOTARGS_CMA_SIZE="24M"
export RK_CAMERA_SENSOR_IQFILES="sc4336_OT01_40IRC_F16.json sc3336_CMK-OT2119-PC1_30IRC-F16.json"
export RK_CAMERA_SENSOR_CAC_BIN="CAC_sc4336_OT01_40IRC_F16"
export RK_BUILD_APP_TO_OEM_PARTITION=y
export RK_ENABLE_ROCKCHIP_TEST=y
```

A pinned vendor `project/build.sh`:
- a `build_all()` futás során meghívja a `build_media` és `build_app` szakaszt;
- `build_media()` a vendor media tree Makefile-ját építi;
- a rootfs csomagolása bemásolja a `$RK_PROJECT_PATH_MEDIA/root` tartalmat;
- az OEM csomagolás a vendor OEM resource tartalmat csomagolja;
- a board kamera IQ/CAC beállításait átadja a meta build folyamatnak, ha a meta méret be van állítva.

A `RK_ENABLE_ROCKCHIP_TEST=y` és az IQ/CAC beállítások tehát nincsenek kikapcsolva.

### 5. A 24 MiB CMA foglalás pontos működése

A board config `RK_BOOTARGS_CMA_SIZE=24M` változóját a pinned vendor `project/build.sh` a kernel bootargs-ba így illeszti:
```bash
SYS_BOOTARGS="$SYS_BOOTARGS rk_dma_heap_cma=$RK_BOOTARGS_CMA_SIZE"
```

A pinned SDK kernel forrása:
`sysdrv/source/kernel/drivers/dma-buf/rk_heaps/rk-dma-cma.c`
- korai kernelparaméterként regisztrálja a `rk_dma_heap_cma` értéket;
- ebből `cma_declare_contiguous(..., "rk-dma-heap-cma", ...)` hívással CMA területet hoz létre a Rockchip DMA heap számára;
- ha a paraméter nincs megadva vagy 0, a driver default értéke `SZ_32M`.

Ezért:
- a jelenlegi 24 MiB CMA heap valóban megmaradt;
- az üres/eltávolított kernelparaméter nem eredményez 0 MiB-ot, hanem a driver alapértelmezett 32 MiB értékét hozná;
- a Luckfox fórumokon a kamera nélküli, több RAM-ot igénylő felhasználáshoz a `RK_BOOTARGS_CMA_SIZE="1M"` értéket javasolták kiindulásként;
- 1 MiB-ra csökkentés előtt meg kell győződni róla, hogy más megtartott DMA használó – például audio vagy egyéb hardveres blokk – nem igényel ennél többet.

Források:
- pinned SDK kernel `rk-dma-cma.c` (rögzített commit: `824b817f889c2cbff1d48fcdb18ab494a68f69d1`);
- Rockchip kernel implementáció: https://github.com/rockchip-linux/kernel/blob/develop-6.1/drivers/dma-buf/rk_heaps/rk-dma-cma.c
- Luckfox fejlesztői válasz a 24M-ről 1M-ra csökkentésről: https://github.com/LuckfoxTECH/luckfox-pico/issues/79

### 6. Következő munkaterv – kód még nem módosult

A jelenlegi firmware eltér a kívánt "videó nélkül, több szabad RAM-mal" állapottól. A biztonságos eltávolítás külön függőségi vizsgálatot igényel, hogy az I²S/ACODEC hang, az Ethernet, I²C, watchdog és a szükséges boot/USB funkciók megmaradjanak.

Javasolt feladatok:
1. Kernel camera/video/ISP/RGA modulok és azok függőségeinek áttekintése; csak a szükségtelen elemek kikapcsolása.
2. Buildroot `libv4l`, `libv4l-utils`, `libdrm` szükségességének vizsgálata, majd szükség esetén eltávolítása.
3. Vendor media tree, camera IQ/CAC fájlok, kamera/MPP/ISP tesztprogramok telepítésének letiltása az OEM/rootfs csomagolásban.
4. `RK_ENABLE_ROCKCHIP_TEST` kamera/video funkciókhoz kötött részeinek eltávolítása, más szükséges tesztfunkciók vizsgálata után.
5. `RK_BOOTARGS_CMA_SIZE` 24M-ről tesztként 1M-ra csökkentése; a paramétert nem szabad üresre hagyni, mert a pinned driver 32M defaultot használ.
6. Új GitHub Actions build, majd `env.img`, kernel config, rootfs/OEM tartalom és manifest ellenőrzése.
7. Fizikai panel első boot után `cat /proc/cmdline`, `grep -E 'MemTotal|MemAvailable|CmaTotal|CmaFree' /proc/meminfo`, majd audio/ethernet/I²C/watchdog teszt.

**A mostani körben kizárólag az audit dokumentációját frissítettem.** A Buildroot defconfig, board config, kernel defconfig, DTS és vendor SDK fájlok változatlanok; az image-et nem építettem újra. Bármilyen eltávolító kód/config patch előtt diffet és függőségi indoklást kell mutatni.


## Folytatás – vendor buildlánc ellenőrzése videó eltávolításához (2026-12-08)

A GitHub `main` ág aktuális állapotát és a rögzített upstream Luckfox SDK-t ismét ellenőriztem. Aktuális projekt HEAD az audit után: `81abd11d0488abc35d7d390521c6833eccbb746c`. A saját repo továbbra is az igazságforrás; a vendor SDK csak a `bootstrap-sdk.sh` által rögzített `824b817f889c2cbff1d48fcdb18ab494a68f69d1` commiton használható.

### Saját projekt konfigurációjából közvetlenül igazolt tények

A `config/board/BoardConfig-SPI_NAND-Buildroot-RV1103_Luckfox_Pico_Plus-IPC.mk` jelenleg:
- `RK_BOOTARGS_CMA_SIZE="24M"`;
- `RK_CAMERA_SENSOR_IQFILES` két kamerás IQ fájlt nevez meg;
- `RK_CAMERA_SENSOR_CAC_BIN` kamera CAC binárist nevez meg;
- `RK_BUILD_APP_TO_OEM_PARTITION=y`;
- `RK_ENABLE_ROCKCHIP_TEST=y`;
- `RK_PRE_BUILD_OEM_SCRIPT=luckfox-buildroot-oem-pre.sh`;
- `RK_APP_TYPE=RKIPC_RV1103`.

A Buildroot defconfigban továbbra is engedélyezett:
- `BR2_PACKAGE_LIBDRM=y`;
- `BR2_PACKAGE_LIBV4L=y`;
- `BR2_PACKAGE_LIBV4L_UTILS=y`.

A bootstrap jelenleg csak a saját board configot, Buildroot defconfigot másolja be, és két DTS patch-et alkalmaz (I²C3 M1/400 kHz és watchdog). Kernel config patch jelenleg nincs.

### Rögzített vendor SDK buildláncából igazolt tények

A vendor `project/build.sh` `build_all()` függvénye sorrendben és feltétel nélkül meghívja:
1. `build_sysdrv`;
2. `build_media`;
3. `build_app`;
4. `build_firmware`.

A `build_media()` a teljes vendor `media/Makefile`-t futtatja. A `media/Makefile` minden, saját Makefile-lal rendelkező média-alkönyvtárat lefordít (a `samples/` kivételével), majd a mintaprogramokat is buildeli, és a csomagokat a media outputba másolja.

A `build_app()` a `RK_APP_TYPE` alapján vendor alkalmazásokat fordít; a meta exportot a media outputra hivatkozva futtatja.

A `build_firmware()` csomagoláskor:
- a vendor app `root/` tartalmát a rootfs-be másolja;
- a vendor media `root/` tartalmát a rootfs-be másolja;
- a vendor `external/` könyvtárat is bemásolja;
- az OEM könyvtárat külön image-ként csomagolja, ha `RK_BUILD_APP_TO_OEM_PARTITION=y`;
- a board által megadott OEM előkészítő scriptet futtatja.

Ezért önmagában a Buildroot `libv4l` kikapcsolása nem távolítaná el a vendor media/OEM image-be kerülő MPP/AIQ/video komponenseket.

A vendor `__GET_BOOTARGS_FROM_BOARD_CFG()` kizárólag akkor fűzi hozzá a `rk_dma_heap_cma=...` paramétert, ha a `RK_BOOTARGS_CMA_SIZE` nem üres. A kernel `rk-dma-cma.c` forrásában:
- `RK_DMA_HEAP_CMA_DEFAULT_SIZE = SZ_32M`;
- a hiányzó vagy nulla méret a 32 MiB defaultot választja;
- explicit méret esetén azt a `rk_dma_heap_cma` paraméterből olvassa;
- a területet `cma_declare_contiguous(..., "rk-dma-heap-cma", ...)` hívással deklarálja.

Következmény: a paramétert nem szabad üresre hagyni. A 24 MiB csökkentése csak explicit, nem nulla értékkel történhet; az 1 MiB egyelőre csak tesztjelölt, nem igazolt végleges érték.

### Megőrzendő funkciók és jelenlegi kernel konfiguráció

A pinned kernel defconfigban a hangútvonalhoz tartozó beállítások külön szerepelnek:
- `CONFIG_SOUND=y`;
- `CONFIG_SND=y`;
- `CONFIG_SND_SOC=y`;
- `CONFIG_SND_SOC_ROCKCHIP=y`;
- `CONFIG_SND_SOC_ROCKCHIP_I2S_TDM=y`;
- `CONFIG_SND_SOC_RV1106=y`;
- `CONFIG_SND_SIMPLE_CARD=y`.

A hálózati Ethernethez `CONFIG_STMMAC_ETH=y`, I²C userspace-hez `CONFIG_I2C_CHARDEV=y` és a Rockchip I²C driver, watchdoghoz `CONFIG_WATCHDOG=y` és `CONFIG_DW_WATCHDOG=y` szerepel. Ezeket a videó eltávolításakor meg kell tartani.

A kamera/video konfigurációban jelenleg többek között:
- `CONFIG_MEDIA_SUPPORT=y`;
- `CONFIG_VIDEOBUF2_CMA_SG=y`;
- `CONFIG_V4L_PLATFORM_DRIVERS=y`;
- `CONFIG_VIDEO_ROCKCHIP_CIF=m`;
- `CONFIG_VIDEO_ROCKCHIP_ISP=m`;
- `CONFIG_VIDEO_IMX415=m`, `CONFIG_VIDEO_MIS5001=m`, `CONFIG_VIDEO_MIA1321=m`, `CONFIG_VIDEO_SC3336=m`;
- `CONFIG_ROCKCHIP_MULTI_RGA=m`;
- `CONFIG_DMABUF_HEAPS_ROCKCHIP_CMA_HEAP=y`;
- `CONFIG_DMA_CMA=y`.

A `CONFIG_CMA`, `CONFIG_DMA_CMA` és Rockchip DMA heap teljes eltávolítása még nem tekinthető biztonságosnak: a kernelben külön NPU DMA heap opció is szerepel (`CONFIG_ROCKCHIP_RKNPU_DMA_HEAP=y)), és a megtartandó hardveres blokkok DMA-igényét külön ellenőrizni kell. A videós CMA heap csökkentése/eltávolítása és az általános CMA infrastruktúra kikapcsolása nem azonos művelet.

### Következő ellenőrzési feladat – módosítás előtt

1. A vendor `media/Makefile.param`, média-alkönyvtárak és telepített `root/` fájlok tételes vizsgálata, különös tekintettel arra, hogy tartalmaz-e megtartandó audio komponenst.
2. A vendor `project/app` telepített root/OEM fájljainak és az `S21appinit` / `RkLunch.sh` indítási láncnak a vizsgálata. A teljes vendor app build kikapcsolása előtt az indítószkripteket is kezelni kell.
3. A kamera/ISP/V4L/RGA modulok függőségeinek ellenőrzése a pinned kernel Kconfigban; a DRM/display és RGA elemeket nem szabad pusztán név alapján eltávolítani.
4. A megtartandó audio útvonal igazolása a kernel ASoC + DTS + Buildroot TinyALSA kombinációval.
5. Csak ezután készülhet javasolt patch/diff. A patch-et előbb bemutatom indoklással; konfigurációs vagy SDK módosítást és firmware buildet jóváhagyás előtt nem végzek.

### Módosítási státusz

Ebben a folytatási körben csak forrásvizsgálat történt. A board config, Buildroot defconfig, kernel defconfig, DTS, vendor buildszkriptek és a kész firmware image **nem változtak**. Nincs új firmware build, és nincs állítás arról, hogy a videó már eltűnt volna.


## Folytatás – audio, vendor kameraalkalmazás, Ethernet és CMA függőségek – 2026-12-08

A vizsgálat továbbra is kizárólag a saját repo `main` ágára és a `scripts/bootstrap-sdk.sh` által rögzített Luckfox SDK commitra támaszkodik.

- Saját repo HEAD az ellenőrzéskor: `ae829bcc602d0a52dc8cfef9452a1a082a221f29`.
- Pinned vendor SDK: `824b817f889c2cbff1d48fcdb18ab494a68f69d1`.
- A következő bejegyzés audit eredményeket rögzít; nem tartalmaz firmware- vagy konfigurációmódosítást.

### 1. A megtartandó hangkimenet nem függ a vendor videó stacktől

A saját projekt hanglánca:
- kernel: ALSA SoC + Rockchip I²S0 + RV1103 ACODEC;
- DTS: `simple-audio-card`, CPU DAI `i2s0_8ch`, codec DAI `acodec`;
- userspace: saját Buildroot `tinyalsa-custom` csomag;
- alkalmazás: `hangd`, amely a `tinyalsa-custom` csomagtól függ és `-ltinyalsa`-val linkel.

A pinned vendor `media/cfg/cfg.mk` fájlban a `CONFIG_ALSA_LIB` ki van kommentelve. A vendor `media/alsa-lib/Makefile` csak `CONFIG_ALSA_LIB=y` esetén fordít ALSA-libet. A saját TinyALSA csomag ettől külön Buildroot csomag, ezért a vendor `media` cél teljes kihagyása önmagában nem kapcsolja ki a saját hangkimenetet.

A vendor `media/common_algorithm` alatt léteznek Rockchip audio algoritmusok (AEC, beamforming, hangfeldolgozás), és a kameraalkalmazás `rkipc` ezeket linkeli. Ez nem ugyanaz, mint az alap I²S0/ACODEC lejátszási útvonal. A kamerás `rkipc` alkalmazás eltávolítása ezért nem indokolja a kernel ASoC audio beállításainak vagy a saját TinyALSA/hangd csomagoknak az eltávolítását.

A `S60micinit` csak akkor futtat `amixer` parancsokat, ha az `amixer` elérhető; ez ADC/mikrofon beállítás, nem a saját TinyALSA hangd lejátszási függősége. A scriptet egyelőre nem töröljük.

### 2. A vendor `RKIPC_RV1103` alkalmazás bizonyítottan kamerás IPC stack

A pinned SDK fájljaiban:
- `project/app/Makefile` az összes, saját Makefile-lal rendelkező app alkönyvtárat buildeli;
- a `project/app/rkipc/Makefile` a `RK_APP_TYPE=RKIPC_RV1103` értéknél `COMPILE_FOR_RV1103_IPC=ON` opcióval fordít;
- `project/app/rkipc/rkipc/src/rv1103_ipc/CMakeLists.txt` video, ISP, RTSP, RTMP, OSD és kameraalkalmazás forrásokat buildel, továbbá többek között `rockit`, `rockchip_mpp`, `rkaiq`, `rga`, `rknnmrt` és Rockchip audio-algoritmus könyvtárakat linkel;
- a lefordított app telepíti az `rkipc`, `RkLunch.sh` és `RkLunch-stop.sh` programokat;
- a `RkLunch.sh` szenzormodulokat keres (`sc530ai`, `sc4336`, `sc3336`), IQ fájlokat kezel, majd elindítja az `rkipc` kameraalkalmazást.

A vendor app build teljes kihagyása tehát indokolt jelölt a kameraalkalmazás eltávolítására, de a teljes `build_app` szakasz más app alkönyvtárakat is buildel. Ezért a buildlánc külön kapcsolójával kell kihagyni, nem a forráskönyvtárak törlésével.

### 3. A firmware csomagolás automatikusan elindítaná a megmaradt kameraappot

A pinned `project/build.sh` csomagolási függvényei alapján:
- `__PACKAGE_ROOTFS()` az APP `root/` és MEDIA `root/` fájlokat a rootfs-be másolja;
- `__PACKAGE_RESOURCES()` a kernel modulokat, APP `bin/lib/share/usr/etc` és MEDIA `bin/lib/share/usr` tartalmat az OEM image-be másolja;
- ugyanitt kerülnek be a board configban megadott kamera IQ/CAC fájlok;
- `__PACKAGE_OEM()` létrehozza a rootfs `/etc/init.d/S21appinit` scriptet;
- az `S21appinit` induláskor meghívja az `/oem/usr/bin/RkLunch.sh` fájlt.

Ezért nem elég csak a media/app fordítását kihagyni. A firmware csomagolása után az `S21appinit` is megpróbálná elindítani a hiányzó kameraappot. A javasolt saját OEM előkészítő scriptnek ezt az init belépési pontot kell kezelnie, miközben a külön `S20linkmount` partíció- és mountkezelő scriptet változatlanul hagyjuk.

### 4. Ethernet DHCP – van Buildroot oldali alternatíva, de image-ellenőrzés szükséges

A vendor `RkLunch.sh` jelenlegi `network_init()` függvénye `eth0`-t felhozza és `udhcpc`-t indít. Ezt a vendor kameraapp init-lánc eltávolításakor nem szabad észrevétlenül elveszíteni.

A saját Buildroot defconfigban `BR2_PACKAGE_DHCPCD=y) szerepel. A használt Buildroot 2023.02.6 hivatalos forrásában:
- `package/dhcpcd/dhcpcd.mk` a SysV init rendszernél telepíti az `/etc/init.d/S41dhcpcd` scriptet, ha nincs NetworkManager;
- az `S41dhcpcd` a `dhcpcd` daemon indítását végzi;
- az init script csak akkor indul el ténylegesen, ha létezik az `/etc/dhcpcd.conf` konfigurációs fájl.

Forrás: https://raw.githubusercontent.com/buildroot/buildroot/2023.02.6/package/dhcpcd/S41dhcpcd és https://raw.githubusercontent.com/buildroot/buildroot/2023.02.6/package/dhcpcd/dhcpcd.mk

Következtetés: a `dhcpcd` csomag engedélyezése jó alap az Ethernet DHCP külön indítására, de a következő build artifactban ellenőrizni kell az `S41dhcpcd` és `/etc/dhcpcd.conf` tényleges jelenlétét, továbbá első boot után az IP-címet. A vendor `RkLunch.sh` ezen kívül `/data/ethaddr.txt` alapján MAC címet is visszaállíthat; ennek a funkciónak a szükségességéről még nincs mérés, ezért nem szabad automatikusan törölni, amíg a gyári rendszer MAC-kezelését nem ellenőriztük.

### 5. CMA / NPU: miért nem szabad automatikusan elvenni a 24 MiB-ot

A pinned kernel `drivers/rknpu/Kconfig` fájljában:
- `ROCKCHIP_RKNPU` a `DRM || DMABUF_HEAPS_ROCKCHIP_CMA_HEAP` egyikét igényli;
- a jelenlegi `ROCKCHIP_RKNPU_DMA_HEAP` választás kifejezetten függ a `DMABUF_HEAPS_ROCKCHIP_CMA_HEAP` opciótól;
- alternatív NPU memóriaút a `ROCKCHIP_RKNPU_DRM_GEM`, amely a DRM-t igényli.

A jelenlegi defconfigban `CONFIG_ROCKCHIP_RKNPU=m` és `CONFIG_ROCKCHIP_RKNPU_DMA_HEAP=y`, ezért a Rockchip CMA heap nem kizárólag a kamerás MPP/ISP kód lehetséges fogyasztója. A CMA heap kikapcsolása esetén az NPU beállítását is át kell állítani: vagy az NPU drivert kell kikapcsolni, vagy külön meg kell vizsgálni a DRM GEM alternatívát.

A `rk_dma_heap_cma=24M` paramétert a pinned `rk-dma-cma.c` 24 MiB-os Rockchip CMA régióként használja. Ha a paraméter nincs megadva vagy nulla, a driver 32 MiB defaultot választ. Következésképpen a paraméter egyszerű törlése rosszabb eredményt adhat. Az 1 MiB-os érték sem tekinthető bizonyítottan biztonságosnak, amíg az NPU heap használatát nem rendeztük.

**Fontos különbség:** a kamera/video stack eltávolítása és a 24 MiB-os CMA heap teljes felszabadítása két külön feladat. A videós komponensek eltávolítása után a CMA heap akkor is megmarad, ha az NPU-t továbbra is ezen keresztül használjuk.

### 6. Saját overlay útvonal

A repo `overlay/README.md` szerint az `overlay/` könyvtár saját rootfs fájlok helye, de a jelenlegi bootstrap nem másolja ezt be a vendor board overlay könyvtárába, és a Buildroot defconfig sem állítja be a `BR2_ROOTFS_OVERLAY` értéket. A vendor `post_overlay()` a board config melletti `project/cfg/BoardConfig_IPC/overlay/<név>` útvonalakról másol.

Tehát a repo saját `overlay/` könyvtára jelenleg nem tekinthető a firmware-be biztosan bekerülő overlay-nek. A javasolt init-script módosítást csak a bootstrap és overlay bekötésének rendezésével szabad bevezetni.

### 7. Javasolt, még nem alkalmazott módosítási sorrend

1. **Vendor buildszakaszok:** új, board-specifikus kapcsolókkal kihagyni a `build_media` és `build_app` lépést a vendor `build_all()` függvényéből. A `build_sysdrv` és `build_firmware` megmarad.
2. **OEM boot:** a generált `S21appinit` kameraapp indítását megszüntetni, de a `S20linkmount` és a rendszer többi init scriptje megmaradjon.
3. **Ethernet:** Buildroot `S41dhcpcd` + `/etc/dhcpcd.conf` indulását a rootfs-ben ellenőrizni; a gyári MAC-cím visszaállítás külön ellenőrzése.
4. **Kamera IQ/CAC:** a board configból a kamera IQ/CAC listát kivenni, és az OEM image-ben igazolni, hogy nem kerülnek be.
5. **Kernel kamera/video:** a CIF, ISP, V4L2, UVC és szenzor modulok kikapcsolásának pontos Kconfig diffje; a hang, Ethernet, I²C és watchdog beállítások explicit megőrzése.
6. **Buildroot userspace:** `libv4l` és `libv4l-utils` eltávolítása; `libdrm` csak az NPU/DRM döntés után.
7. **CMA döntés:** NPU megtartásával a 24 MiB heapet első körben megtartani; a heap visszavételéről csak akkor dönteni, ha az NPU memóriaútvonalat külön jóváhagytuk és ellenőriztük.

### Módosítási státusz

Ebben a körben csak forrásaudit és dokumentációfrissítés történt. Nem változott:
- board config;
- Buildroot defconfig;
- kernel defconfig vagy DTS;
- vendor SDK forrás;
- OEM/rootfs csomagolási script;
- kész firmware image.

Nincs új firmware build. A következő kódmódosítás előtt a konkrét patch-diffet és az összes érintett függőséget be kell mutatni.


## Ellenőrzés – tényleges firmware image: videó és CMA állapot (2026-12-08)

A videó eltávolítását nem csak a konfiguráció, hanem a legutóbbi sikeres GitHub Actions build tényleges artifactja alapján is ellenőriztem.

### Vizsgált build

- GitHub Actions run: [48037512144](https://github.com/kohalmi666/teszt/actions/runs/48037512144)
- Build commit: `b2cf73ec5033786d5ce7f0613c2d7661aebafad8`
- Build időpontja: 2026-12-08 11:01:49 UTC
- Eredmény: sikeres
- Artifact mérete: 174,564,504 bájt
- Az artifactban külön `boot.img`, `env.img`, `rootfs.img` és `oem.img` található.

### Közvetlen bizonyíték az image-ből

Az artifact `env.img` fájljában a következő boot argument szerepel:

```
sys_bootargs= ubi.mtd=6 root=ubi0:rootfs rootfstype=ubifs rk_dma_heap_cma=24M
```

Ez igazolja, hogy a ténylegesen előállított image 24 MiB méretű Rockchip DMA CMA heapet foglal le.

Az `oem.img` UBI image tartalmának szöveges vizsgálatakor többek között ezek azonosíthatók:

- `rkipc`
- `RkLunch.sh` és `RkLunch-stop.sh`
- `librockchip_mpp.so` és verziózott változatai
- `librkaiq.so`
- kamera/ISP/V4L2 komponensek
- számos kamera- és videóteszt-program, például `sample_vi`, `sample_venc_stresstest`, `sample_demo_multi_camera_eptz`

A `rootfs.img` és `oem.img` UBI image-ek; a vizsgálat a képfájlokban található karakterláncokon alapult, a fájlrendszer teljes kibontása nem történt meg. Az OEM image-ből származó találatok azonban egyértelműen mutatják, hogy a kamera/video userspace stack még belekerült.

### A build óta történt változások

A build commit (`b2cf73e`) és a jelenlegi `main` HEAD (`e9ed1e4394e8900b3fe981823dc82f581c6d255c`) összehasonlítása 15 későbbi commitot mutat. Ezek kizárólag Markdown dokumentációt módosítottak:

- `LUCKFOX_BUILD_NOTES.md`
- `README.md`
- `docs/BUILD.md`
- `docs/HARDWARE.md`
- `docs/INSTALL.md`
- `docs/PACKAGES.md`

Sem a board config, sem a Buildroot defconfig, sem a bootstrap/build script, sem kernel patch nem változott a build óta. A firmware workflow a Markdown fájlokat a `paths-ignore: "**/*.md"` szabály miatt nem is fordítja újra. Ezért a jelenlegi `main` ághoz az ellenőrzés időpontjában nem tartozik új, videómentes firmware image.

### Forrásoldali megerősítés

A jelenlegi board config továbbra is ezt állítja be:

- `RK_APP_TYPE=RKIPC_RV1103`
- `RK_BOOTARGS_CMA_SIZE="24M"`
- kamera IQ fájlok és CAC bináris
- `RK_BUILD_APP_TO_OEM_PARTITION=y`

A Buildroot defconfigban továbbra is engedélyezett a `BR2_PACKAGE_LIBV4L` és a `BR2_PACKAGE_LIBV4L_UTILS`.

A pinned vendor SDK `project/build.sh` fájljában a `build_all()` jelenleg feltétel nélkül meghívja a `build_sysdrv`, `build_media`, `build_app` és `build_firmware` lépéseket. A firmware csomagoló függvény ezen felül az APP és MEDIA bin/lib/share könyvtárait az OEM image-be másolja, valamint az OEM indítóscriptben meghívja a `/oem/usr/bin/RkLunch.sh` fájlt. Ezért a media/app fordítás kihagyása önmagában nem elegendő: a csomagolási és indítási útvonalat is kezelni kell.

### CMA értelmezése

A `rk_dma_heap_cma=24M` a Rockchip DMA heap számára fenntartott régiót jelöli. Nem bizonyított, hogy ezt a 24 MiB-ot kizárólag a videó használja. A korábbi kernel Kconfig audit szerint a jelenlegi `CONFIG_ROCKCHIP_RKNPU_DMA_HEAP=y` beállítás is függ ettől a CMA heap útvonaltól.

A paraméter egyszerű törlése nem biztonságos: a pinned kernel driver hiányzó vagy nulla érték esetén 32 MiB-os alapértelmezett méretet választ. A videó userspace eltávolítása és a CMA memória felszabadítása ezért két külön döntés.

### Következő módosítási terv – még nem alkalmazva

1. A boardhoz kötött vendor buildkapcsolóval kihagyni a kamera/media és kameraalkalmazás buildjét, de a kernel/Buildroot/firmware lépéseket megtartani.
2. A firmware csomagolásban kifejezetten kihagyni az APP/MEDIA video tartalmakat, a kamera IQ/CAC fájlokat és az ezekhez tartozó OEM állományokat.
3. Megszüntetni a kameraalkalmazást indító OEM init belépési pontot; a partíció-mountolás és Ethernet DHCP külön indítása maradjon meg.
4. A kernel kamera/ISP/V4L2/szenzor moduljainak eltávolítását függőségi alapon elvégezni, a kijelző és egyéb megtartandó driverek vizsgálata után.
5. Külön dönteni az NPU-ról. Ha az NPU-t meg kell tartani, a CMA heap eltávolítása nem tekinthető biztonságosnak. Ha az NPU sem szükséges, a DMA heap és a hozzá tartozó CMA útvonal is felülvizsgálható.
6. Minden esetben megőrizni az I²S0 + RV1103 ACODEC, TinyALSA és `hangd` hangláncot, továbbá az Ethernetet, I²C-t és watchdogot.
7. A módosítások után új firmware-t fordítani, majd az új `oem.img` és `env.img` tartalmát ugyanilyen módon ellenőrizni.

### Státusz

**A videó jelenleg nincs eltávolítva a firmware image-ből. A CMA foglalás jelenleg 24 MiB.** Ebben az ellenőrzési körben csak a tényleges CI artifact elemzése és a dokumentáció frissítése történt. Forráskód-, konfiguráció- és firmware-módosítás nem történt.


## Módosítás – vendor video userspace első fázis (2026-12-08)

A felhasználó jóváhagyta a vendor userspace videókomponensek elkülönített eltávolítását. A módosítás board-specifikus kapcsolóval készül, a pinned Luckfox SDK commitra alkalmazott patch formájában.

### Saját board / Buildroot változások

- A board configban `RK_DISABLE_VIDEO_STACK=y` került be.
- A kamera IQ fájl- és CAC listát üres értékre állítottam.
- A `RK_POST_OVERLAY` listához hozzáadtam az `overlay-luckfox-video-disabled` overlayt.
- A Buildroot defconfigból kivettem a `BR2_PACKAGE_LIBV4L` és `BR2_PACKAGE_LIBV4L_UTILS` opciókat.
- A `BR2_PACKAGE_DHCPCD=y` és `BR2_PACKAGE_LIBDRM=y` változatlanul megmaradt.

### Vendor patch

Új patch: `patches/vendor/0001-disable-vendor-video-stack.patch`.

A patch a rögzített upstream `824b817f889c2cbff1d48fcdb18ab494a68f69d1` SDK-ben:

1. Kihagyja a `media` buildet és kitörli a korábbi media output könyvtárat.
2. Törli a korábbi app outputot, hogy korábbi `rkipc` bináris ne maradhasson a csomagban.
3. A `project/app/Makefile` buildlistájából kiszűri a kamera/video appokat: `ipcweb`, `rk_smart_door`, `rkipc`, `uvc_app_tiny`.
4. Megtartja a `wifi_app` buildet és a vendor app buildszakaszt.
5. Nem másolja be a media bin/lib/share/usr, kamera IQ/CAC fájlok és media rootfs/userdata tartalmat.
6. Az OEM `S21appinit` csak akkor hívja a `RkLunch.sh`-t vagy stop párját, ha az adott script valóban létezik.

### Ethernet megtartása

Az overlay:
- `/etc/dhcpcd.conf`: csak az `eth0` interfészt engedélyezi a dhcpcd számára;
- `/etc/init.d/S30ethmac`: a korábbi `RkLunch.sh` MAC-cím-visszaállítási viselkedését külön scriptbe teszi át. A régi `/data/ethaddr.txt` helyet először megpróbálja olvasni, majd a tartós `/userdata/ethaddr.txt` fájlba migrálja az értéket. A S20linkmount után, a dhcpcd S41 indulása előtt fut.

A saját overlayt a bootstrap másolja a vendor board overlay könyvtárába. A bootstrap a két meglévő kernel patch mellett előbb ellenőrzi, majd alkalmazza az új vendor patch-et is.

A `scripts/verify-video-disabled.sh` a build végén ellenőrzi, hogy a vendor media output üres/nem létező, az app outputban pedig nem maradt `rkipc`, `RkLunch.sh`, MPP, RkAIQ vagy Rockit bináris/könyvtár.

### Kifejezetten megőrzött funkciók

- Buildroot DHCP kliens: `dhcpcd` (korábbi vendor privát `udhcpc` indítás helyett);
- Wi-Fi alkalmazások és firmware overlay;
- Ethernet MAC-cím helyreállítás;
- kernel ASoC/I²S0/RV1103 ACODEC beállítások;
- saját TinyALSA és `hangd`;
- I²C3 és i2c-dev;
- hardveres watchdog;
- SSH és Mosquitto csomagok.

### Amit ez a fázis NEM távolít el

- A kernel `CONFIG_MEDIA_SUPPORT`, CIF/ISP/V4L2 és szenzor moduljait;
- a `CONFIG_DMA_CMA` / Rockchip DMA heap infrastruktúrát;
- a `rk_dma_heap_cma=24M` bootargumentumot;
- a Rockchip NPU drivert és annak jelenlegi CMA heap függőségét.

A 24 MiB CMA terület csökkentése nem történt meg. A jelenlegi NPU Kconfig szerint `CONFIG_ROCKCHIP_RKNPU_DMA_HEAP=y` a Rockchip CMA heapet igényli, ezért a kamera userspace eltávolításából nem következik automatikusan, hogy a 24 MiB teljes egészében felszabadítható. A következő kernel fázis előtt külön döntés szükséges arról, hogy az NPU-t meg kell-e tartani.

### Ellenőrzési státusz

Ebben a commitban a forrás- és buildpipeline módosítások kerülnek a repóba. A firmware még nem épült újra ezzel az új patch-csel. A következő CI buildnek igazolnia kell:
- a vendor patch tiszta alkalmazását a rögzített SDK-n;
- az app/media output szűrésének sikerét;
- a rootfs/OEM image létrejöttét;
- a meglévő hangprogramok ARM binárisainak exportját.

Fizikai panelen még ellenőrizendő az Ethernet DHCP, a Wi-Fi, a hangkimenet, I²C és watchdog. A kernel video modulok és a CMA 24 MiB külön második fázis.
