# E05 · Vrstvy pod dnem

[Výsledky a omezení](../../docs/protokoly/Vrstvy-v33.md) · [Zastávky](../../docs/protokoly/vrstvy/summary.csv) · [Porovnání nastavení](../../docs/protokoly/vrstvy/profiles.csv)

Z kořene repozitáře lze bez Unreal Enginu ověřit uložená data. Použij Python 3.10+, CMake 3.20+ a C++17.

```sh
python3 Lab/Layers/series.py --audit
python3 Tools/verify.py
```

Test `FluidJenda.Pressure.Clearance` kontroluje posun jedné částice pod dnem, reakci na nádobu, vstřikování, neměnnou mez u podlahy a odmítnutí neplatných hodnot. `FluidJenda.Layers.Fresh` přepočítá začátek pohybu při obou poloměrech. `FluidJenda.Layers.Archive` ověřuje čas, trajektorii, bilanci sil a objemu, statistiku vrstev a návaznost obou prodloužených zastávek. Původní plnění porovná s v32.

## Nový výpočet a přehrávač

```sh
python3 Lab/Layers/series.py
python3 Lab/Layers/series.py --check
python3 Lab/Layers/web.py
python3 Lab/Layers/check_web.py
python3 Lab/Layers/movie.py
```

Nový výpočet může trvat desítky minut na jednom procesoru. Vytvoří CSV a řezy částic v `build/layers/series`. Příkaz s přepínačem `--check` jen ověří místní CSV a přepočítá souhrny. Pro výrobu přehrávače jsou potřeba i řezy. Kontrola webu používá Playwright pro Python a Chromium jako `chromium`. Výroba videa navíc vyžaduje FFmpeg s libx264. Výstupy najdeš v `build/layers`.

## Jednotlivé běhy

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target LayerScan FillRuns
build/core/LayerScan build/core/scan.csv 15 48 50
build/core/LayerScan build/core/hold.csv 15 48 50 14 144
build/core/FillRuns build/core/fill.csv 10 756 180 480 half 38 144
```

Na Windows se spustitelné soubory mohou nacházet v `build/core/Release` s příponou `.exe`. U `LayerScan` následují za cestou k souboru rozteč v mm, poloměr ve setinách rozteče a příspěvek stěny v procentech. Volitelně lze určit počet pohybů do zastavení a počet dalších snímků čekání při 60 Hz. `FillRuns` přijímá rozteč, dávku v ml, průtok v ml/s, frekvenci kroků a typ stěny. Poslední dva argumenty přidávají nastavení poloměru a dalších snímků čekání. Původní příkazy z v30 fungují beze změny.

`ParticleSettings::contactRadius` je bezrozměrné číslo větší než nula a nejvýše 0,5. Výchozí hodnota 0,48 zachovává původní chování. Poloměr v metrech vrací `ParticleLiquid::ContactRadius()`. Změna se projeví také v mezích pohybu těles a předávání částic zpět na mřížku, pokud uživatel změní nastavení i pro takovou simulaci. Tady měříme jen uzavřenou nádrž. Odstup od šesti stěn nádrže zůstává 0,48 rozteče.

V CSV je první snímek bez předchozího časového intervalu a má nulové síly. `water_N` je svislá síla za uplynulou 1/60 s. Při předepsaném pohybu ji tvoří příspěvek hustoty a přímý kontakt s plochou dna, zaoblením a zbývajícím povrchem. `below_ml` počítá středy pod půdorysem nádoby, `inner_ml` jen pod středovými 90 × 90 mm. Sloupce `z0` až `z59` udávají počty částic v této středové oblasti v pásmech širokých 1 mm od podlahy. `min_gap_mm` je nejmenší vzdálenost středu od roviny vnějšího dna pod jeho půdorysem. `order` měří pravidelnost vrstev podle vzorce v protokolu.
