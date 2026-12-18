# Směsi v62

[Protokol a omezení](../../docs/protokoly/Smesi-v62.md) · [Připravené soubory](https://github.com/JendaNDT/FluidJenda/releases/tag/v62)

## Samostatné jádro

V kořeni repozitáře s CMake a překladačem C++17 spusť následující příkazy. V prostředí s více konfiguracemi bývá program v podadresáři Release.

```sh
cmake -S . -B build/mix -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/mix --config Release --target MixtureTests MixtureLab --parallel 2
ctest --test-dir build/mix -C Release -R 'Mixture[.]' --output-on-failure
build/mix/MixtureLab data
build/mix/MixtureLab data --check
```

Přepínač `--quick` zkrátí běhy na 2 s pro CI. Přehrávač vyžaduje všech 60 s. Uložení v čase 1 s lze načíst přes `--check`, který kontroluje i pokračování do 2 s. Pro dvě sady stejné délky použij `python3 Lab/Mixtures/compare.py data druha-sada`. Úplné ověření jádra a inventáře spustí `python3 Tools/verify.py --inventory --profile-smoke`.

- runs.csv obsahuje souhrn, čas −1 znamená nesplnění meze do konce. cpu_elapsed_s měří uplynulý čas včetně diagnostiky a zápisu.
- series.csv uvádí každých 0,1 s hmotnosti v kg, objemy v ml, výměnný tok v m/s, rozptyl, počet oblastí a průměr v mm. U roztoků je other_kg pouze rozpuštěná část a flux_m_s maximum předepsaného pohybu. Sloupce pro rozhraní u roztoku nepoužíváme.
- slice.bin má pro každý čas n × nz dvojic bajtů v řezu y = n/2. Pořadí odspodu, uvnitř řádku roste x. První bajt je objemový podíl oleje nebo hmotnostní zlomek v roztoku. Druhý je podíl nerozpuštěné části na celkové místní hmotnosti. Dělit 255. Pro bilanci použij CSV nebo FJMX.
- state.fjmx používá pevné 64bitové hodnoty little endian, verzi tabulky, číslo mapy, parametry, čas, tři hmotnosti na buňku a kontrolní součet FNV-1a. Ten detekuje chyby přenosu, pravost dat neověřuje.

## Blender a offline přehrávač

Stačí také rozbalit Smesi-data.zip a následující příkazy spustit v rozbalené složce. Obrázek optika.png v archivu již je, proto lze první příkaz vynechat. Vydání používá Blender 4.3.2, Python 3.12 a pro kontrolu a video Playwright, Chromium a FFmpeg s libx264. Samotné sestavení HTML vyžaduje pouze standardní knihovnu Pythonu 3.10+.

```sh
blender -b -t 2 -noaudio --python-exit-code 1 -P Lab/Mixtures/blender.py -- data
python3 Lab/Mixtures/view.py data
python3 Lab/Mixtures/check.py data /usr/bin/chromium
python3 Lab/Mixtures/movie.py data /usr/bin/chromium
```

## Kompatibilita s v57

Pro kontrolu s původním kódem spusť v čistém checkoutu s historií a štítkem v57 následující příkazy pro Bash a GCC po sestavení výše. Nový test použije dříve sestavené knihovny.

```sh
set -eu
P=Plugins/FluidJenda/Source/FluidJendaCore
V=Source/FluidJendaLab
L=Lab/Mixtures/Legacy.cpp
B=build/mix
mkdir -p "$B/old"
git archive v57 "$P" "$V/Public" "$V/Private/Valley.cpp" "$V/Private/Checkpoint.cpp" | tar x -C "$B/old"
g++ -std=c++17 -DFLUIDJENDACORE_API= -O2 -I$B/old/$P/Public -I$B/old/$V/Public "$L" $B/old/$V/Private/{Valley,Checkpoint}.cpp $B/old/$P/Private/{Flow,Drainage,KnownLevel}.cpp -o $B/v57
$B/v57 write data/valley57.fjv
$B/v57 reject data/oil/state.fjmx
g++ -std=c++17 -DFLUIDJENDACORE_API= -O2 -I$P/Public -I$V/Public "$L" $B/libFluidJendaValley.a $B/libFluidJendaCore.a -o $B/v62
$B/v62 read data/valley57.fjv
```
