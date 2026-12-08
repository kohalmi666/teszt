# Patchek

A patch-eket külön könyvtárba rendezzük:
- `buildroot/`
- `kernel/`
- `uboot/`

Egy patch csak akkor kerülhet ide, ha:
1. az érintett upstream fájl és commit azonosított;
2. a módosítás indokolt és reprodukálható;
3. a patch tisztán alkalmazható a rögzített SDK commitra;
4. a build vagy célhardveres teszt eredménye dokumentált.

## Kernel patchek

- `kernel/0001-rv1103-pico-plus-enable-i2c3-m1-400khz.patch`: a Luckfox Pico Plus I²C3 vezérlőt engedélyezi, és 400 kHz-re állítja. Az M1 pinmuxot a rögzített upstream IPC DTS már hozzárendeli.
- `kernel/0002-rv1103-pico-plus-enable-watchdog.patch`: engedélyezi a SoC DTS-ben alapból letiltott hardveres watchdog node-ot a Pico Plus boardon.
- A `scripts/bootstrap-sdk.sh` előbb mindkét patchre lefuttatja a `git apply --check` ellenőrzést, és csak akkor alkalmazza őket, ha mindkettő tisztán alkalmazható.
