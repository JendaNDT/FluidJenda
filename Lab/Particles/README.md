# FluidJenda 3D · sestavení experimentu

[Výsledky v22](../../docs/protokoly/Castice-v22.md) · [Stažení hotových souborů](https://github.com/JendaNDT/FluidJenda/releases/tag/v22)

Všechny příkazy kromě instalace knihoven spouštěj z kořene repozitáře. Příklady jsou pro Linux nebo macOS s jednou konfigurací CMake. U generátoru Visual Studio leží programy v podadresáři `Release` a pro CTest přidej `-C Release`. Pro samotné jádro stačí CMake 3.20+ a C++17.

## Jádro a přelévání

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/core --config Release --target ParticleTests ParticleBrook
ctest --test-dir build/core -R Particles -V
```

`ParticleLiquid` z `FluidJenda/Particles.h` pracuje v metrech a sekundách. Předávej polohy podle středu částic v malém lokálním souřadném systému. Vnější kvádr je uzavřený. Volitelné rozhraní `ParticleBoundary::Project` dostane polohu a kontaktní poloměr. Musí vrátit přípustnou polohu uvnitř kvádru. Při neúspěchu se krok nepotvrdí. Zmenšení kroku pomáhá při příliš velkém posunu, nevyřeší shodné polohy částic ani chybnou geometrii. Převod na centimetry a vazba na Chaos jsou úkolem pro integraci UE.

Pro prohlížeč je potřeba Python s balíčkem `ziglang==0.14.1`. Z rozhraní `Web.cpp` a stejného `Particles.cpp` vznikne WebAssembly vložený přímo do `build/pbf/Prelevani.html`. Šablona `jug.html` sama výpočet neobsahuje.

```sh
python3 -m pip install ziglang==0.14.1
python3 Lab/Particles/web.py
```

Volitelná kontrola a záznam vyžadují Playwright a Chromium v PATH nebo prohlížeč nainstalovaný příkazem `python3 -m playwright install chromium`. Pro MP4 je potřeba FFmpeg s libx264.

```sh
python3 -m pip install playwright
python3 Lab/Particles/check_web.py
python3 Lab/Particles/movie.py
```

## Záznam potoka a měření

Použité knihovny byly ověřeny v samostatném prostředí Pythonu 3.12 na Linuxu x86-64. Pro nový běh použij prázdný výstupní adresář. Složky `20`, `32` a `32x8` označují 20 částic na metr se 4 iteracemi, 32 se 4 a 32 s 8 iteracemi.

```sh
python3 -m pip install numpy==2.2.4 scipy==1.18.1 scikit-image==0.25.2
build/core/ParticleBrook build/pbf/20 20 4
build/core/ParticleBrook build/pbf/32 32 4
build/core/ParticleBrook build/pbf/32x8 32 8
for run in 20 32 32x8
do
    python3 Lab/Particles/surface.py "build/pbf/$run"
done
python3 Lab/Particles/compare.py build/pbf
```

`particles.csv` uvádí počet částic, čas, objem, kinetickou energii, nejvyšší rychlost ve snímku a počty kroků. `xyz.f32` je binární proud bez hlavičky, na podporovaných platformách little-endian float32. Pořadí je snímek, částice, souřadnice XYZ v metrech. Identita částice je její index a pořadí se nemění. `Castice-data.zip` obsahuje běh `32x8`. Po rozbalení do `build/pbf` lze rovnou spustit `surface.py build/pbf/32x8` a sestavit samotnou scénu bez opakování simulace.

`compare.py` vytvoří v `build/pbf/report` tabulky pro [protokol](../../docs/protokoly/castice). Standardně načte uložené odečty v21 z repozitáře. Při práci s nově vypočteným FLIP použij volbu `--reference build/brook`, aby graf odpovídal právě přehrávaným snímkům.

## Blender, přehrávač a export

Pro scénu stačí [soubor Blenderu v21](https://github.com/JendaNDT/FluidJenda/releases/download/v21/FluidJenda-Potok.blend) uložený jako `build/brook/FluidJenda-Potok.blend`, výstupy `surface.py` a oficiální Blender 4.3.2. V macOS lze místo `blender` použít `/Applications/Blender.app/Contents/MacOS/Blender`.

```sh
blender -b --factory-startup --disable-autoexec --python-exit-code 1 --python Lab/Particles/scene.py -- build/brook/FluidJenda-Potok.blend build/pbf/32x8
blender -b --factory-startup --disable-autoexec --python-exit-code 1 --python Lab/Particles/render.py -- build/pbf/32x8
blender -b --factory-startup --disable-autoexec --python-exit-code 1 --python Lab/Blender/cache.py -- build/pbf/32x8 --pbf
```

První skript po uložení znovu otevře `FluidJenda-Potok-3D.blend`, zkontroluje výběr snímků, vrcholy a všech 196 průsečíků. Druhý vytvoří obrázek a sekvenci v adresáři `PBF`. Při opakování vykreslování přeskočí hotové snímky. Třetí exportuje `Voda-PBF.abc`, načte jej zpět a ověří každý snímek.

Pro přehrávač a balíček UE nejprve vytvoř také [výstupy v21](../Blender/README.md) včetně obou sekvencí obrázků, GLB, ABC a nastavení kamery. Ověř v protokolu nové výsledky, protože FLIP se může na jiném zařízení mírně lišit.

```sh
python3 Lab/Particles/compare.py build/pbf --reference build/brook
python3 Lab/Blender/preview.py build/brook --particles build/pbf
python3 Lab/Blender/test_preview.py build/pbf/report
python3 Lab/Particles/archive.py build/brook build/pbf
```

Přehrávač a video jsou v `build/pbf/report` jako `Potok.html` a `Potok.mp4`. Ve vydání mají příponu názvu `-3D`. V `build/pbf/release` vznikne archiv s daty a [balíček pro UE](../Blender/IMPORT.md).
