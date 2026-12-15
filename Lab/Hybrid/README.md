# Přenos vody mezi plošným a prostorovým výpočtem

[Výsledky v23](../../docs/protokoly/Prenos-v23.md) · [Hotová ukázka, video a měření](https://github.com/JendaNDT/FluidJenda/releases/tag/v23)

## Sestavení bez Unreal Enginu

Spusť z kořene repozitáře. Stačí CMake 3.20+ a C++17. Následující příkazy jsou pro Linux nebo macOS s jednou konfigurací CMake. U generátoru Visual Studio jsou programy v podadresáři `Release` a pro CTest přidej `-C Release`.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/core --config Release --target ParticleFlume CarryRuns SurfaceExchangeTests ParticleTests
ctest --test-dir build/core -R 'Exchange|Particles' --output-on-failure
build/core/ParticleFlume build/hybrid/results
build/core/CarryRuns build/hybrid/results
```

Bez parametru spustí `ParticleFlume` rychlou kontrolu delší vlny na hrubší síti. S adresářem spočítá všech osm běhů. Vznikne `flume.csv` s výsledky a `trace.csv` s časovými řadami. `CarryRuns` uloží do `carry.csv` osm variant přenosu a po každém běhu vytiskne největší objem mimo nádrže a nádobu. V CSV je záznam každého desátého kroku. Maxima chyb se sledují v každém kroku. Výstupy v repozitáři jsou v [docs/protokoly/vymena](../../docs/protokoly/vymena).

## Rozhraní jádra

[`SurfaceExchange.h`](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/SurfaceExchange.h) pracuje v metrech, sekundách a kilogramech. Souřadné osy obou prostorů mají stejnou orientaci. Argument konstruktoru udává polohu levého dolního rohu první buňky v nulové výšce v prostoru částic.

1. Naplň `Flow`. Pro prázdnou prostorovou oblast zavolej `ParticleLiquid::Prepare(settings)`, pro existující částice `Reset(settings, samples)`. Synchronizuj časy na nejvýše 1 ns. `Flow::Advance` očekává cílový čas, `ParticleLiquid::Step` délku kroku.
2. Pro `Take` předej středy ponořených vzorků. Každý spotřebuje objem `spacing³` ve své buňce. Střed musí ležet v místním vodním sloupci a uvnitř výpočetního kvádru. Vybírej pozice s vhodnou roztečí, například středy krychlí o hraně `spacing`. Přidávaná částice nesmí být k jiné blíž než 0,8 rozteče. Geometrii nádoby a její ponoření určuje volající.
3. Postupuj po malých krocích. Po každém kroku vyřaď z kandidátů částice uvnitř nádoby. Přes `Column` zjisti výšku vodní hladiny a při kontaktu předej `Land` indexy dopadajících částic. Použij dostatečně malý krok i pro kontakt se dnem. Stav se kontroluje v jednotlivých okamžicích, průsečík po celé dráze se nehledá.
4. Výsledek `false` znamená, že se neprovedla žádná část daného přenosu. Zůstává i původní `ExchangeReceipt`. Při úspěchu obsahuje kladný přenesený objem a vektor hybnosti v jednotkách kg·m/s. Zbylé částice mají po dopadu stejné pořadí, ale nové indexy. Neuchovávej odkazy na vektory přes změny stavu.
5. Účet celého systému je `grid.Volume() + liquid.Volume()`. Vnitřní převody nevstupují do `Flow::added` ani `Flow::lost`. Síly stěn, gravitaci a pohyb nádoby odlišuj od hybnosti přenesené při převodu. Zpracování přenosu je atomické, běh obou simulátorů mezi převody se musí řídit a kontrolovat zvlášť.

`ParticleSettings::mirrorWalls` zapíná zrcadlené vzorky u šesti stěn kvádru. Každý rozměr musí být alespoň 1,8 rozteče. Výchozí hodnota je vypnuto kvůli kompatibilitě se scénami v22. Zrcadlení neplatí pro další geometrii `ParticleBoundary`. Příklad v `Carry.h` používá skutečné polohy částic a vlastní pohyblivou nádobu s předepsanou dráhou.

## Web a video

Ověřeno na Linuxu x86-64 s Pythonem 3.12. Závislosti instaluj ve virtuálním prostředí. Pro video je třeba FFmpeg s libx264. Pokud nemáš Chromium v PATH, použij `python3 -m playwright install chromium`.

```sh
python3 -m pip install ziglang==0.14.1 playwright
python3 Lab/Hybrid/web.py
python3 Lab/Hybrid/check_web.py
python3 Lab/Hybrid/movie.py
```

Výsledná stránka `build/hybrid/Prenos.html` obsahuje vlastní WebAssembly a uložená měření žlabu. Nepotřebuje síť. `index.html` je šablona. Pro vlastní měření po vyhodnocení zkopíruj nové `flume.csv` a `trace.csv` do složky protokolu a znovu spusť `web.py`. Kontrola grafu ověřuje hodnoty z vydání v23.

Skript pro video vytvoří `Prenos.mp4` a snímek `Prenos.png` v čase 3,30 s simulace. Video používá stejný výpočet jako prohlížeč, 60 stavů na sekundu simulace a přehrávání při 24 snímcích za sekundu. Počáteční a závěrečný stav jsou podrženy pro odečet.
