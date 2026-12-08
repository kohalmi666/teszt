# Csomagterv

A csomagok Buildroot 2023.02.6 konfigurációs szimbólumait és függőségeit a rögzített upstream forrásban ellenőriztük. A felhasználó jóváhagyásával a Mosquitto broker, Midnight Commander és i2c-tools bekerült a saját defconfigba. A végleges rootfs méretet build után kell igazolni.

| Funkció | Cél | Állapot |
|---|---|---|
| BusyBox | Alap rendszereszközök | Már engedélyezett |
| OpenSSH | SSH szerver | Már engedélyezett |
| Mosquitto | MQTT broker | **Engedélyezve**: `BR2_PACKAGE_MOSQUITTO=y`, `BR2_PACKAGE_MOSQUITTO_BROKER=y`. Dinamikus linkelés és MMU szükséges. |
| Midnight Commander | `mc` fájlkezelő | **Engedélyezve**: `BR2_PACKAGE_MC=y`. WCHAR, threads és MMU szükséges; a jelenlegi konfigurációban ezek várhatóan teljesülnek. |
| i2c-tools | `i2cdetect`, `i2cget`, `i2cset`, `i2cdump` | **Engedélyezve**: `BR2_PACKAGE_I2C_TOOLS=y`; a BusyBox függőség teljesül. |
| I²C kernel chardev | `/dev/i2c-*` userspace interfész | `CONFIG_I2C_CHARDEV=y`; I²C3 M1 DTS patch elkészült és bootstrapből alkalmazandó. Build/runtime ellenőrzés még kell. |
| Ethernet | Hálózati kapcsolat | Board/kernel/userspace ellenőrzendő |
| Watchdog | `/dev/watchdog` | Kernel driver engedélyezett, a watchdog DTS node engedélyezésére külön patch készült. Build/runtime teszt még kell. |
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


## A csomagok tényleges függőségi lánca

A Buildroot 2023.02.6 `*.mk` fájljai alapján:

### Midnight Commander

A `BR2_PACKAGE_MC=y` nem csak az mc binárist hozza:
- kötelező `libglib2`;
- ha nincs külön engedélyezve ncurses, az mc Config.in a S-Langot választja;
- a libglib2 további függőségei: libffi, PCRE (nem PCRE2), zlib, valamint a toolchain WCHAR + threads + MMU képessége;
- NLS esetén a megfelelő gettext/NLS függőségek is számítanak.

A jelenlegi defconfigban PCRE2 szerepel, de PCRE1 nincs explicit bekapcsolva; az mc által kiválasztott libglib2 a PCRE1 csomagot választja ki. Ezért az mc rootfs-költsége nagyobb lehet, mint maga az mc program. Build után a tényleges méretet kell mérni.

### Mosquitto

A Mosquitto 2.0.18 Buildroot receptje:
- alapból a broker és a kliens programok is készülnek, ha a broker opciót engedélyezzük;
- a TLS csak akkor épül be, ha `BR2_PACKAGE_OPENSSL=y`;
- cJSON, c-ares és libwebsockets csak külön bekapcsolás esetén kerül függőségként hozzá;
- a broker MMU-t és dinamikus library-ket igényel.

A jelenlegi defconfig GNUTLS-t tartalmaz, de OpenSSL-t nem. A Mosquitto receptje kifejezetten az OpenSSL opciót vizsgálja TLS-hez; a GNUTLS megléte önmagában nem kapcsolja be a Mosquitto TLS-t. Ha a brokernek titkosított MQTT kapcsolatokra is szüksége lesz, ezt külön kell megtervezni és méretmérni. Jelenleg a felhasználói követelmény csak MQTT brokert nevezett meg, ezért OpenSSL-t nem adunk hozzá automatikusan.

### i2c-tools

A `BR2_PACKAGE_I2C_TOOLS=y` a szokásos I²C segédprogramokat telepíti. Mivel a jelenlegi defconfigban Python3 is engedélyezett, a Buildroot recept a py-smbus Python modult is lefordítja és telepíti. Ez a csomag kis segédprogramjain túl további Python fájlokat jelenthet; build után ellenőrizendő.

## Jelenlegi döntési állapot

A három csomag szimbóluma és függőségi útja ellenőrzött, és a felhasználó jóváhagyásával bekerültek a defconfigba. A csomagok végleges rootfs mérete csak a build eredményéből állapítható meg.


## Saját Buildroot external csomagok

A projekt `buildroot-external/` fája három saját csomagot tartalmaz:
- `tinyalsa-custom`: a rögzített TinyALSA commitból fordít, a parancssori eszközökkel együtt;
- `minimp3`: rögzített commitból staging header telepítés;
- `hangd`: az `external/hangd` forrás fordítása a Buildroot cross-toolchainnel, TinyALSA és Mbed TLS függőségekkel.

A `BR2_PACKAGE_HANGD=y` a saját defconfigban engedélyezett. A Mosquitto broker és kliensek a Buildroot natív 2.0.18 csomagjából készülnek. A régi binárisok nem részei a buildnek.

A `scripts/build-firmware.sh` exportálja a `BR2_EXTERNAL` változót, majd sikeres firmware build után a `scripts/export-external-bin.sh` a Buildroot target rootfsből a hét programot a `build/external-bin/` könyvtárba másolja.

**Még nem igazolt:** teljes Buildroot konfiguráció, hangd fordítás Mbed TLS 2.28.5-tel, Mosquitto init-script együttélés, rootfs méret és hardveres futás. A Buildroot által telepített `S50mosquitto` és a jelenlegi `S94mosquitto` külső supervisor ütközését a telepítés előtt rendezni kell.
