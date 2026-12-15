# Potok · opakování zkoušky

Pro otevření [hotového souboru](https://github.com/JendaNDT/FluidJenda/releases/download/v21/FluidJenda-Potok.blend) stačí Blender. [Výsledky, návod a meze porovnání](../../docs/protokoly/Potok-v21.md) · [Import do UE](IMPORT.md)

## Sestavení z čistého repozitáře

Ověřeno na Linuxu x86-64 s oficiálním Blenderem 4.3.2, jeho vestavěným Pythonem a NumPy, CMake 3.31 a kompilátorem C++17. Prostorová simulace vyžaduje sestavení Blenderu s Mantaflow, pro soubory ABC také s Alembicem. Systémové sestavení z Debianu 13 zde při spuštění Mantaflow selhalo. Použij oficiální distribuci Blenderu. Příkazy níže předpokládají `blender` v PATH. V macOS lze místo něj použít `/Applications/Blender.app/Contents/MacOS/Blender`.

Spusť z kořene repozitáře. Použij prázdný výstupní adresář. Pro další běh zvol nový adresář ve všech příkazech, aby se nesmíchaly různé sady dat. Výpočet FLIP odmítne použít stávající složku s mezipamětí.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target BrookRun
build/core/BrookRun build/brook
blender -b --factory-startup --disable-autoexec --python-exit-code 1 --python Lab/Blender/bake.py -- build/brook 112
blender -b --factory-startup --disable-autoexec --python-exit-code 1 --python Lab/Blender/make.py -- build/brook
blender -b --factory-startup --disable-autoexec --python-exit-code 1 --python Lab/Blender/cache.py -- build/brook
blender -b --factory-startup --disable-autoexec --python-exit-code 1 --python Lab/Blender/check.py -- build/brook
blender -b --factory-startup --disable-autoexec --python-exit-code 1 --python Lab/Blender/render.py -- build/brook 75 12
```

U generátoru Visual Studio leží program s výpočtem v `build/core/Release/BrookRun.exe`. Cíl `FluidJenda.Brook` v CTest kontroluje bez Blenderu časy vzorků, nezáporné hloubky, průchod vlny a zachování objemu. Kontrola `check.py` vyžaduje vytvořené soubory ABC, GLB i původní mezivýsledky a zapíše `shot.json` a `levels.csv`. Hotová scéna tyto soubory ke spuštění nepotřebuje.

## Telefon

Pro video a HTML jsou navíc potřeba Python 3.10+, FFmpeg s libass, libwebp a libx264 a písmo Noto Sans. Kamera má ve videu stejný výřez jako na obrázcích. Pro rychlejší výpočet používá nižší rozlišení, méně vzorků a odrazů. Skript pro video používá existující snímky v adresářích `FJ` a `FLIP`, takže po přerušení může pokračovat.

```sh
blender -b --factory-startup --disable-autoexec --python-exit-code 1 --python Lab/Blender/movie.py -- build/brook
python3 Lab/Blender/preview.py build/brook
```

Šablona `compare.html` získá data a obrazy až při sestavení. Prohlížeč otevírá výsledný soubor `build/brook/Potok.html`. Video `Potok.mp4` používá šest skutečně vypočtených stavů za sekundu. Každý se zobrazí čtyřikrát.

## Původ dat

Všechny modely a materiály vznikají v těchto skriptech bez externích modelů, fotografií nebo placených služeb. Koryto a středový kámen jsou vypočteny v `BrookBed.h`. Dekorace mají pevné náhodné semeno. Do sítě GLB se přenášejí jednoduché materiály se základní barvou. FLIP i Cycles mohou na jiném zařízení vrátit trochu odlišné výsledky. Porovnání se týká konkrétního uloženého běhu.

Volitelná kontrola `python3 Lab/Blender/test_preview.py build/brook` vyžaduje Playwright, Chromium a ffprobe. Zkouší dotykové ovládání, volbu měrky, přehrávání, všechny obrazy HTML bez sítě a parametry výsledného videa.
