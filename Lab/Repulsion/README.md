# E05 · Odpuzování částic

[Výsledky a omezení](../../docs/protokoly/Odpuzovani-v32.md) · [Tabulka pokusů](../../docs/protokoly/odpuzovani/summary.csv)

V kořeni repozitáře lze bez Unrealu ověřit archiv a spustit celou sadu testů. Použij Python 3.10+, CMake 3.20+ a C++17.

```sh
python3 Lab/Repulsion/series.py --audit
python3 Tools/verify.py
```

Test `FluidJenda.Particles.Separation` kontroluje posun dvojice, symetrii, zachování objemu, odmítnutí neplatných nastavení a funkci tlaku při vypnutém odpuzování. Test `FluidJenda.Repulsion.Archive` přepočítá souhrny, porovná původní variantu s v31, ověří složky sil, svislou hybnost, časové osy, velikost dávky, objem a důvody předčasného ukončení. Nekontroluje znovu polohy všech částic. To dělá C++ při opakování experimentu.

## Nový výpočet a přehrávač

```sh
python3 Lab/Repulsion/series.py
python3 Lab/Repulsion/series.py --check
python3 Lab/Repulsion/web.py
python3 Lab/Repulsion/check_web.py
python3 Lab/Repulsion/movie.py
```

První příkaz sestaví program a vytvoří CSV a řezy částic v `build/repulsion/series`. Výpočet trvá několik minut. Kontrola webu vyžaduje Playwright a Chromium dostupné jako `chromium`. K výrobě videa je navíc potřeba FFmpeg s libx264. Výstupy najdeš v `build/repulsion`. Samotný archiv CSV stačí pro kontrolu čísel, řezy pro přehrávání vznikají při simulaci.

## Jednotlivé případy

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --target RepulsionProbe --config Release
build/core/RepulsionProbe build/core 60 base short off
build/core/RepulsionProbe build/core 405 base ten one soft short off
build/core/RepulsionProbe build/core 756 initial
build/core/RepulsionProbe build/core 756 gentle
```

Na Windows hledej program také v `build/core/Release` s příponou `.exe`. První argument je existující výstupní složka. Druhý je výška obratu 60 nebo 40 mm, případně náplň 405 nebo 756 ml. Zbývající argumenty určují variantu podle [protokolu](../../docs/protokoly/Odpuzovani-v32.md). Režimy `initial` a `gentle` se spouštějí samostatně. V názvu CSV je poslední číslo přírůstek rychlosti nádoby dolů v mm/s.

`water_N` je průměrná svislá síla vody za uplynulou 1/60 s. První snímek má síly nulové. U předepsané výšky se reakce rozpadá na příspěvek hustoty `density_N` a přímý kontakt s plochou dna, zaoblením a zbytkem povrchu v `flat_N`, `corner_N`, `side_N`. U pohyblivé nádoby se poslední tři sloupce kontaktu nepoužívají a obsahují nuly. `stop_N` je oddělená reakce pomocného dorazu. `below_ml` označuje objem přiřazený středům pod půdorysem nádoby, `delta_below_ml` jeho čistou změnu od prvního do posledního vzorku. Zahrnuje pohyb hranice této oblasti. `feed_ml` a `bath_ml` rozlišují původ částic v dutině.

`closest_mm` je nejmenší rozestup středů v celé nádrži. `peak_ratio` je nejvyšší součet vah jádra Poly6 ze skutečných částic po uzavření kroku dělený součtem v pravidelné kubické mřížce. Nezapočítává zrcadlení ani stěny. `rms_mm_s` je kvadratický průměr rychlostí. V bězích se stavem `stopped` se koncový průměr síly a chyba nevyplňují.
