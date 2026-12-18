# Teplo a voda v63

[Protokol a meze](../../docs/protokoly/Teplo-v63.md) · [Stažení](https://github.com/JendaNDT/FluidJenda/releases/tag/v63)

## Jádro C++17

V kořeni repozitáře spusť následující příkazy. Ve Visual Studiu bývá program v podadresáři Release.

```sh
cmake -S . -B build/heat -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/heat --config Release --target ThermalTests ThermalLab --parallel 2
ctest --test-dir build/heat -C Release -R 'Thermal[.]' --output-on-failure
build/heat/ThermalLab data
build/heat/ThermalLab data --check
```

Program zopakuje šest minutových pokusů při 20 a 40 Hz. Vstupy jsou v Cases.h. Přepínač `--check` načte každý stav ve 30 s, pokračuje do 60 s a porovná s koncovým stavem. Pro srovnání nezávislých běhů použij `python3 Lab/Thermal/compare.py data druha-sada`. Celou sadu včetně inventáře spustí `python3 Tools/verify.py --inventory --profile-smoke`.

| Soubor | Obsah |
|---|---|
| series.csv | Vzorky po 0,1 s. Teploty v K, hmotnosti v g kromě chyby v kg, výšky v mm, hustota v kg/m³, viskozita v Pa·s, energie v J. rh je poměr koncentrace páry u hladiny k nasycení. |
| events.csv | Potvrzené události s časem, pořadím, hmotností v kg, energií v J a impulzem dopadu v N·s. |
| half.fjht, end.fjht | Snímek ve 30 a 60 s. Formát FJHT 1 má 312 bajtů little endian, 64bitová čísla, mapu 6301 a kontrolní součet FNV-1a. |

Hodnoty evap_g, boil_g, dew_g, return_g a exit_g se sčítají od začátku. Zásobu v komoře tvoří ice_g + liquid_g + vapor_g + film_g + mist_g. near_g a far_g jsou části vapor_g. Vypařené množství může po návratu kapek znovu vstoupit do oběhu.

## Přehrávač, Blender a video

Stačí rozbalit Teplo-data.zip a následující příkazy spustit v rozbalené složce. První příkaz lze vynechat, protože snímek led.png je přiložený. K vytvoření samotného HTML stačí Python 3.10+ bez dalších knihoven. Vydání vzniklo s Blenderem 4.3.2, Pythonem 3.12, Playwrightem, Chromiem a FFmpeg s libx264.

```sh
blender -b -t 2 -noaudio --python-exit-code 1 -P Lab/Thermal/blender.py -- data
python3 Lab/Thermal/view.py data
python3 Lab/Thermal/check.py data /usr/bin/chromium
python3 Lab/Thermal/movie.py data /usr/bin/chromium
```

V Teplo.blend nastav pohled kamery a spusť časovou osu od snímku 1. Tři řezy vedle sebe čtou ve stejném snímku časy t, t + 15 s a t + 30 s pokusu winter20. Rozsah t je 0 až 30 s. Výšky se mění podle C++ záznamu, Blender je pouze vykresluje.
