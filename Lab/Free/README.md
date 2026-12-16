# E05 · Plnění a volný pohyb

[Protokol a omezení](../../docs/protokoly/Volnost-v29.md) · [Tabulka pokusů](../../docs/protokoly/volnost/summary.csv)

Příkazy se spouštějí v kořeni repozitáře. Pro kontrolu uložených dat stačí Python 3. Pro výpočet je potřeba CMake a kompilátor C++17.

```sh
python3 Lab/Free/series.py --audit
python3 Tools/verify.py
```

Nový výpočet všech 32 pokusů a sestavení přehrávače zabere několik minut. Nejdelší jsou pokusy s roztečí 10 mm. Kontrola webu a video potřebují navíc Python Playwright, Chromium v cestě jako `chromium` a pro video FFmpeg s libx264.

```sh
python3 Lab/Free/series.py
python3 Lab/Free/web.py
python3 Lab/Free/check_web.py
python3 Lab/Free/movie.py
```

Výstupy jsou v `build/free`. Přepínač `--check` obnoví souhrn z místních CSV v `build/free/series`. Příkaz `--audit` čte soubory v repozitáři. Výchozí běh přepíše jen místní výstupy. Jádro používá SI, soubory používají jednotky uvedené v záhlaví. Časové řady mají 60 Hz. Přehrávač bere každý druhý vzorek a vždy poslední vzorek. Binární soubory se generují zároveň s CSV.

## Jednotlivé běhy

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target FillReference FillRuns FreeRuns FreeTests
build/core/FillReference build/core/svisle.csv 432 20 480
build/core/FillRuns build/core/castice.csv 10 432 180 480
build/core/FreeRuns build/core/pad.csv load
```

Na Windows se spustitelné soubory mohou nacházet v `build/core/Release` s příponou `.exe`. U prvních dvou příkazů pro simulaci znamenají poslední tři čísla cíl v ml, průtok v ml/s a převrácenou hodnotu nejdelšího kroku v sekundách. Částicová varianta má navíc rozteč v mm. Volný pohyb má čtyři varianty `dry`, `load`, `swim` a `deck`.

Projekce při plnění používá řez Y = 135 ± 15 mm. Každý vzorek má dvě 16bitová čísla v pořadí od nejnižšího bajtu a jeden bajt hloubky. X a Z mají jednotku 0,1 mm. Bit 13 v X označuje dodanou vodu, 65535 ukončuje snímek. Hloubka 0 až 240 kóduje polohu v řezu. Volný pohyb ukládá celou nádrž, stejný rozsah hloubky tam odpovídá 270 mm. Kvaternion je v pořadí W, X, Y, Z. Rychlosti jsou v m/s a rad/s. Síly v CSV jsou průměry za interval snímku s výjimkou okamžitého vztlaku u svislého modelu.

Kontrola webu projde všechny volby v Chromiu bez sítě, porovná poslední záznam s CSV, ověří posun grafem, přehrávání, pauzu, natočení a šířky 320, 360, 390 a 1280 px. Pro ověření na skutečném zařízení zůstává Safari a mobilní správa stažených souborů.
