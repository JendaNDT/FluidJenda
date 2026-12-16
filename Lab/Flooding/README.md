# E05 · Zaplavování bez postrčení

[Výsledky a omezení](../../docs/protokoly/Zaplaveni-v34.md) · [Tabulka pokusů](../../docs/protokoly/zaplaveni/summary.csv)

V kořeni repozitáře spusť následující příkazy. Potřebuješ Python 3.10+, CMake 3.20+ a C++17. Unreal Engine není potřeba.

```sh
python3 Lab/Flooding/series.py --audit
python3 Tools/verify.py
```

První příkaz přepočítá z archivu souhrny, bilanci, polohu hladiny a ponořené objemy. Druhý spustí i testy C++. Test `FluidJenda.Tilt.Displacement` ověřuje vnější objem při různých náklonech. `FluidJenda.Flooding.Fresh` simuluje krátké plnění a porovná analytický výpočet v C++ s nezávislým ořezem mnohoúhelníku v Pythonu. `FluidJenda.Flooding.Archive` provede stejné porovnání pro celý archiv a ověří všechna původní pole prvních 8,1 s proti v33.

## Opakování celé série

```sh
python3 Lab/Flooding/series.py
python3 Lab/Flooding/web.py
python3 Lab/Flooding/check_web.py
python3 Lab/Flooding/movie.py
```

Časově náročný první krok sestaví oba programy a vytvoří číselné záznamy i řezy částic v `build/flooding/series`. Přepínač `--check` jen zkontroluje místní CSV a znovu spočítá odvozená data. Pro přehrávač jsou potřeba i řezy z nového výpočtu. Webová kontrola vyžaduje Playwright pro Python a Chromium jako `chromium`. Výroba videa navíc vyžaduje FFmpeg s libx264. Výstupy najdeš v `build/flooding`.

## Jednotlivý běh

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target FillRuns FloodReference
build/core/FillRuns build/core/fill-38.csv 10 756 180 480 half 38 858 balance
```

Na Windows se soubory mohou nacházet v `build/core/Release` s příponou `.exe`. U `FillRuns` následují za cestou k souboru rozteč v mm, dávka v ml, průtok v ml/s, frekvence kroků, typ stěny, poloměr ve setinách rozteče a počet snímků navíc při 60 Hz. Pro původní odstup zaměň 38 za 48. Režim `balance` předpokládá rozteč 10 mm, kdy jedna částice představuje 1 ml.

Program `FloodReference` čte ze standardního vstupu čtyři čísla na řádek. Jsou to výška středu dna v mm, úhel v radiánech, objem vody mimo dutinu v ml a odhad hladiny podle částic v mm. Vrací výšku klidové hladiny v mm, ponořený vnější objem a objem ponořené části pláště v ml při této hladině a ponořený vnější objem v ml při odhadu z částic. Používá rozměry nádrže a nádoby z tohoto experimentu.

## Data

V `fill-48.csv` a `fill-38.csv` jsou původní sloupce v33 a doplňková měření při 60 Hz. `entered_ml` a `left_ml` jsou hrubé přechody do dutiny a z dutiny od minulého snímku. Dávkování se do nich nezapočítává. Počítají se i opakované změny u okraje ve stejném snímku. Identita částic je zachována pořadím v poli. `central_ml` počítá středy ve svislém hranolu 100 × 100 mm pod středem vnějšího dna. `far_ml` je voda v okrajovém pásu nádrže mimo středový čtverec 210 × 210 mm. `far_mean_z_mm` je průměrná výška těchto středů. `velocity_mm_s` měří svislou rychlost pláště, `rms_mm_s` kvadratický průměr velikosti rychlostí všech částic.

`balance-48.csv` a `balance-38.csv` obsahují odvozená data. `level_mm` je výška ekvivalentní klidové hladiny. `far_mm` používá dvojnásobek střední výšky částic v okrajovém pásu. `far_count_mm` je druhý odhad z objemu v pásu a jeho plochy 45 000 mm². `far_error_mm` porovnává první odhad s klidovým výpočtem. `far_volume_error_ml` je rozdíl mezi geometricky dostupným vnějším prostorem pod prvním odhadem hladiny a skutečným množstvím vody vně dutiny. `central_error_ml` porovnává počet středů s geometrickým objemem středového hranolu. Tyto prostorové odhady ovlivňují vlny, nerovnoměrná hustota a hrubá rozteč. Nesmí se zaměňovat za bilanci všech částic.

`upper_limit_N` je statická svislá síla po odečtení tíhy při maximálním vytlačení vody a aktuální náplni. `static_net_N` používá skutečný ponořený vnější objem při ekvivalentní klidové hladině. V `summary.csv` jsou u vybraných časů okamžité hodnoty a údaje za předchozí sekundu. `dh_mm` je změna výšky středu dna. `mean_water_N` a `mean_static_water_N` jsou síla vody na plášť ze simulace a její klidový odhad. `mean_force_error_N` je jejich rozdíl. `mean_no_inflow_upper_N` uvádí teoretickou horní mez výsledné síly pro samotnou dávku bez dalšího přítoku.
