# Laboratoř přepadu v61

[Protokol a meze](../../docs/protokoly/Prepad-v61.md) · [Přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v61/Prepad.html) · [Naměřená data](https://github.com/JendaNDT/FluidJenda/releases/download/v61/Prepad-data.zip)

## Reprodukce

Z kořene úplného repozitáře ve verzi v61 spusť s CMake 3.20+, C++17 a Pythonem 3.12 následující příkaz. Pro tuto část není nutný Unreal Engine.

```sh
python Tools/verify.py --inventory --profile-smoke
```

Kontrola sestaví jádro a spustí testy. Nástroj SpillwayLab vytvoří v adresáři `build/preflight/spillway` výsledky tří minutových pokusů. Lze ho sestavit a spustit i samostatně.

```sh
cmake -S . -B build/spill -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/spill --target SpillwayLab AerationTests --config Release
ctest --test-dir build/spill -C Release -R "Aeration[.]" --output-on-failure
build/spill/SpillwayLab build/data
build/spill/SpillwayLab --check build/data
python Lab/Spillway/view.py build/data
```

Při použití generátoru Visual Studio nahraď název programu cestou `build/spill/Release/SpillwayLab.exe`. Parametr `--check` načte šest stavů z disku a pokračuje do čtvrté sekundy. První příkaz s výstupní složkou její záznamy přepíše. Pro ověření dat z vydání použij pouze variantu `--check` nad rozbalenou složkou `data`. Příkaz `python Lab/Spillway/compare.py A B` kontroluje dva nezávislé adresáře a srovná časové řady po 1/30 s.

## Souřadnice a soubory

- Základní pokus 0 používá rozteč 10 mm. Pokus 1 zjemní prostor na 5 mm. Pokus 2 zkrátí pouze časový krok na 1/2 400 s. `runs.csv` má maxima z každého kroku a dobu celého výpočtu včetně zápisu.
- `flow.csv` obsahuje snímky 0–180 prvních šesti sekund a závěr v 60 s. `landed_ml` vyjadřuje změnu objemu spodní nádrže proti 81 l na začátku. `air` je počet vzorků. Jeden vzorek může zastupovat několik bublin.
- `points.csv` uvádí středy a poloměry v metrech. Druh w označuje skutečnou vodu, a vzduch a s kosmetickou tříšť. Počátek je u dolního rohu tůně, Z míří vzhůru. `surface.csv` obsahuje řídké pole pokrytí, zákalu a zesvětlení. Hodnoty pod 10⁻⁶ se v záznamu vynechávají, pokud jsou pod mezí současně pokrytí i zákal. `events.csv` zaznamenává dopady. ID je místní pro vodní částici, zdroj je horní nádrž.
- `pool.fjrg` a `upper.fjrg` jsou dvojice uložené v čase 0,8 s. Parametry pokusu a předepsaný rozvrh budoucích dávek jsou v [Fixture.h](Fixture.h).

## Kontrola obrazu

Volitelné nástroje vyžadují Playwright s Chromium, FFmpeg s libx264 nebo Blender 4.3.2. V příkazech uprav cestu ke spustitelnému souboru Chromium.

```sh
python Lab/Spillway/check.py build/data /usr/bin/chromium
python Lab/Spillway/movie.py build/data /usr/bin/chromium
blender -b -t 2 -noaudio --python-exit-code 1 -P Lab/Spillway/blender.py -- build/data
blender -b build/data/Prepad.blend --python-exit-code 1 -P Lab/Spillway/check_blender.py -- build/data
```

V Blenderu je aktivní kamera **01 Boční řez**. Pro pohled shora vyber kameru **02 Shora** a stiskni Ctrl + numerická 0. Snímek 31 odpovídá 1 s. Animace je uložená přímo ve scéně a pro přehrání nepotřebuje CSV. Dva kontrolní obrázky v archivu měření používají stejné souřadnice. Video ukazuje obě rozteče v poloviční rychlosti.
