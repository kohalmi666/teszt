# Csomagterv

A csomagok Buildroot 2023.02.6 konfigurációs szimbólumait és függőségeit a tényleges forrás checkout után ellenőrizzük. Csak ellenőrzött szimbólum kerülhet a végleges defconfigba.

| Funkció | Cél | Állapot |
|---|---|---|
| BusyBox | Alap rendszereszközök | Már engedélyezett |
| OpenSSH | SSH szerver | Már engedélyezett |
| Mosquitto | MQTT broker | A `BR2_PACKAGE_MOSQUITTO` szimbólum létezik; a broker alopció alapértelmezésben y. Dinamikus linkelés és MMU szükséges. |
| Midnight Commander | `mc` fájlkezelő | A `BR2_PACKAGE_MC` szimbólum létezik; WCHAR, threads és MMU szükséges. A jelenlegi defconfig WCHAR-t engedélyez, a custom uClibc toolchain threads támogatása alapértelmezés szerint y. |
| i2c-tools | `i2cdetect`, `i2cget`, `i2cset`, `i2cdump` | A `BR2_PACKAGE_I2C_TOOLS` szimbólum létezik; a `BR2_PACKAGE_BUSYBOX_SHOW_OTHERS=y` már teljesül. |
| I²C kernel chardev | `/dev/i2c-*` userspace interfész | `CONFIG_I2C_CHARDEV=y` a kernel defconfigban; I²C3 M1 DTS patch elkészült, build/runtime ellenőrzés még kell. |
| Ethernet | Hálózati kapcsolat | Board/kernel/userspace ellenőrzendő |
| Watchdog | `/dev/watchdog` | Driver config engedélyezett; DTS/runtime teszt kell |
| ALSA tools | Hangteszt | A panel alsó részén lévő TP kimenet a gyári Buildroot rendszerrel már használatban van; a gyári audioútvonalat kell megőrizni |
| Natív GCC | C fordítás a panelen | Buildroot 2023.02.6-ban nincs target GCC csomagopció; a GCC host/toolchain opciók nem telepítenek natív fordítót a targetre. Egyedi csomagolás és nagy helyigény lenne szükséges. |
| TCC | Kis méretű C fordító alternatíva | A Buildroot 2023.02.6 upstream ágban nincs `package/tcc/Config.in`; egyedi csomagolás kellene. |
| make + fejlécek | Helyi buildelés | `BR2_PACKAGE_MAKE` létezik; a fejlesztői headerek külön vizsgálandók. |

## Méretkorlát

A rootfs partíció 85 MB. Minden új csomag hozzáadásakor rögzíteni kell:
- a csomag és függőségei méretét;
- a végleges UBIFS image méretét;
- a szabad tartalékot.

A teljes natív GCC toolchain telepítését nem szabad előre megígérni; előbb mérni kell.


## Buildroot 2023.02.6 forrásellenőrzés

A szimbólumokat a pontos upstream `2023.02.6` tag `Config.in` fájljaiban ellenőriztük, nem a legújabb Buildroot dokumentáció alapján.

- `BR2_PACKAGE_MOSQUITTO`: létezik; a broker opció `BR2_PACKAGE_MOSQUITTO_BROKER` alapértelmezés szerint y, ha a csomag engedélyezett. MMU és dinamikus library szükséges.
- `BR2_PACKAGE_MC`: létezik; WCHAR, threads és MMU szükséges. A saját defconfigban WCHAR engedélyezett; a Buildroot custom uClibc external toolchain opciójában a threads alapértelmezése y.
- `BR2_PACKAGE_I2C_TOOLS`: létezik; a már bekapcsolt `BR2_PACKAGE_BUSYBOX_SHOW_OTHERS=y` a függőségét teljesíti.
- `BR2_PACKAGE_MAKE`: létezik.
- `BR2_PACKAGE_BINUTILS`: target binutils telepíthető, WCHAR szükséges.
- A kernel defconfigban `CONFIG_I2C_CHARDEV=y`.
- A Buildroot 2023.02.6 upstream fában nincs `package/tcc/Config.in`, és nincs target GCC csomagkonfiguráció; a `package/gcc/Config.in.host` a host oldali GCC-hez tartozik, nem a target rootfs natív compileréhez.

A csomagok defconfigba történő felvétele még nem történt meg. Előtte ellenőrizni kell a toolchain dinamikus linkelését és az egyes csomagok méretét a tényleges buildben.
