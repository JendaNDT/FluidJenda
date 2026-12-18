# Laboratoř kapalin · Blender 4.3.2

[Hotové soubory a protokol](../../docs/protokoly/Makro-v56.md)

Použili jsme oficiální Blender 4.3.2 s Cycles a vestavěným Pythonem, Linux x86-64, CMake, GCC a samostatný Python 3.12 s NumPy, SciPy, scikit-image a Pillow. Pro videa a jejich kontrolu je potřeba FFmpeg s libx264, ffprobe a písmo Noto Sans. Příkazy spouštěj v kořeni repozitáře s prázdným výstupním adresářem. Na Windows s generátorem Visual Studio doplň u sestavení --config Release a použij spustitelné soubory v podadresáři Release.

## Záznam poloh

```sh
cmake -S . -B build/core -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --parallel 2 --target CapillarityRun ViscosityRun
mkdir -p build/macro
build/core/CapillarityRun build/macro/drops
build/core/ViscosityRun build/macro/flow xyz
```

Volba xyz zapisuje `flow.xyz.bin` se třemi souřadnicemi místo staršího XZ. Na řádek CSV připadá 400 trojic uint16 v pořadí little-endian. Odečtením 2 000 a vynásobením 0,1 získáš milimetry. Formát výchozího režimu zůstává stejný. Místo obou výpočtů můžeš rozbalit zdrojové soubory drops.* a flow.* z [archivu](https://github.com/JendaNDT/FluidJenda/releases/download/v56/Makro-data.zip) přímo do build/macro.

## Sítě, scény, kontrola a přehrávač

```sh
python3 Lab/Macro/surface.py build/macro
for title in Kapky Prelevani
do
    blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Lab/Macro/studio.py -- build/macro "$title"
    for mode in check film stills
    do
        blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Lab/Macro/render.py -- build/macro "$title" "$mode"
    done
done
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Lab/Macro/optics.py -- build/macro
python3 Lab/Macro/movie.py build/macro
python3 Lab/Macro/gallery.py build/macro
python3 Lab/Macro/check.py build/macro
```

Záznamy se číslují od 0, časová osa Blenderu od 1. Soubory film a stills se při opakovaném běhu využijí znovu, po změně scény zvol čistý adresář. Pro jinou cestu k písmům předej movie.py jako druhý argument adresář s NotoSans-Regular.ttf a NotoSans-Bold.ttf. Výsledný Makro.html obsahuje obě videa i obrázky lokálně.

## Volitelná kontrola FLIP

```sh
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Lab/Macro/flip.py -- build/macro 60
```

Pokus vyžaduje sestavení s Mantaflow. Použij dosud neexistující cestu pro cache flip-60. Výstup flip-60.csv obsahuje prvních 21 snímků včetně objemu uzavřené sítě a jeho části pod rovinou v 80 mm. Jde o diagnostiku neúspěšného pokusu popsaného v protokolu. Nepoužívá se k výrobě animací.
