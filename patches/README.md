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
