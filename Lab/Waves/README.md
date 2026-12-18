# Osm pokusů s vlnami · v57

[Přehrávač, výsledky a limity](../../docs/protokoly/Vlny-v57.md)

## Opakování výpočtu

Z kořene repozitáře s CMake, C++17 a Pythonem 3 spusť pro generátor s jednou konfigurací následující příkazy.

```sh
cmake -S . -B build/core -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --parallel 2
ctest --test-dir build/core --output-on-failure
mkdir -p build/waves
build/core/SurfaceWaveRun build/waves/waves > build/waves/summary.txt
python3 Lab/Waves/view.py build/waves
```

U generátoru Visual Studio přidej při sestavení --config Release, u testů -C Release a spusť build/core/Release/SurfaceWaveRun.exe. Samotné testy vln vybereš pomocí -R SurfaceWaves. Archiv měření obsahuje i záznamy. Po rozbalení v jeho kořenovém adresáři stačí `python3 Lab/Waves/view.py .`.

Soubor waves.csv má řádek na snímek, časy v sekundách, délky v metrech a energii v joulech. Depth je výchozí hloubka, u mělčiny hloubka před svahem. Sloupce body_m a body_m_s platí pouze pro plovák. Sloupec centre_m odpovídá středu oblasti. Volitelný měřicí bod v přehrávači leží ve středu vybrané buňky, takže i v nejbližší buňce se údaj může lišit. V souboru waves.bin následuje ve stejném pořadí deset běhů po 121 výškových polích, 96 × 64 vzorků, x roste nejrychleji. Výška v metrech je (uint16 little-endian − 32768) / 4000000. Pro bilanci a energii použij CSV před kvantováním. Přehrávač podporuje prohlížeče s DecompressionStream.

## Další výstupy

```sh
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Lab/Waves/blender.py -- build/waves
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Lab/Waves/blender.py -- build/waves check
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Lab/Waves/blender.py -- build/waves render
python3 Lab/Waves/movie.py build/waves
python3 Lab/Waves/check.py build/waves /usr/bin/chromium
```

Ověřeno v oficiálním Blenderu 4.3.2 s vestavěným Pythonem, NumPy a Cycles. Video potřebuje samostatný Python s NumPy, Pillow a FFmpeg s libx264. Cestu k adresáři s NotoSans-Regular.ttf a NotoSans-Bold.ttf lze předat jako druhý argument movie.py. Kontrola přehrávače používá Playwright a Chromium. Na Windows uprav cestu k prohlížeči nebo využij výchozí instalaci Playwrightu vynecháním posledního argumentu.

## Rozhraní jádra

```cpp
#include "FluidJenda/SurfaceWaves.h"

FluidJenda::SurfaceWaves waves;
FluidJenda::WavePool pool;
FluidJenda::WaveSample probe;
const bool ok = waves.Reset(pool)
    && waves.Impact(.15, .10, .012, .00002)
    && waves.Advance(.05)
    && waves.Sample(.18, .10, probe);
```

Začátek souřadnic je v rohu nádrže. Impulz působí směrem dolů, délky jsou v metrech. Advance přijímá přírůstek času. Sample vrací výchylku, svislou rychlost a oba sklony. Heights vzorkuje síť ve středech buněk. Počet vzorků v každém směru musí být alespoň roven počtu módů v daném směru. Zvol dostatečné rozlišení pro šířku impulzu. Výchylku nepřičítej k bilanci vody jako další přítok.
