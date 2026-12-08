# Csomagterv

A csomagok Buildroot 2023.02.6 konfigurációs szimbólumait és függőségeit a tényleges forrás checkout után ellenőrizzük. Csak ellenőrzött szimbólum kerülhet a végleges defconfigba.

| Funkció | Cél | Állapot |
|---|---|---|
| BusyBox | Alap rendszereszközök | Már engedélyezett |
| OpenSSH | SSH szerver | Már engedélyezett |
| Mosquitto | MQTT broker | Hozzáadandó, szimbólum ellenőrzendő |
| Midnight Commander | `mc` fájlkezelő | Hozzáadandó, szimbólum ellenőrzendő |
| i2c-tools | `i2cdetect`, `i2cget`, `i2cset`, `i2cdump` | Hozzáadandó; gyári rendszeren az `i2cdetect 3 -y` működik |
| I²C kernel chardev | `/dev/i2c-*` userspace interfész | Kernel config és DTS ellenőrzendő |
| Ethernet | Hálózati kapcsolat | Board/kernel/userspace ellenőrzendő |
| Watchdog | `/dev/watchdog` | Driver config engedélyezett; DTS/runtime teszt kell |
| ALSA tools | Hangteszt | A panel alsó részén lévő TP kimenet a gyári Buildroot rendszerrel már használatban van; a gyári audioútvonalat kell megőrizni |
| Natív GCC | C fordítás a panelen | Méret és Buildroot támogatás vizsgálandó |
| TCC | Kis méretű C fordító alternatíva | Buildroot csomag elérhetősége vizsgálandó |
| make + fejlécek | Helyi buildelés | Függőségek és méret vizsgálandó |

## Méretkorlát

A rootfs partíció 85 MB. Minden új csomag hozzáadásakor rögzíteni kell:
- a csomag és függőségei méretét;
- a végleges UBIFS image méretét;
- a szabad tartalékot.

A teljes natív GCC toolchain telepítését nem szabad előre megígérni; előbb mérni kell.
