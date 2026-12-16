# Plování a rychlost odtoku

[Protokol](../../docs/protokoly/Plovani-v27.md) · [Interaktivní záznamy](https://github.com/JendaNDT/FluidJenda/releases/download/v27/Plovani.html) · [Video](https://github.com/JendaNDT/FluidJenda/releases/download/v27/Plovani.mp4)

## Reprodukce měření

V kořeni repozitáře s CMake, překladačem C++17 a Pythonem 3 spusť

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/core --config Release --target FloatTests FloatRuns SpillRuns
ctest --test-dir build/core -C Release -R FluidJenda.Float --output-on-failure
python3 Lab/Float/series.py --audit
```

Testy ověřují pád v prázdné nádrži, úder částice mimo osu, návrat nádoby po dopadu na hladinu, časové tlumení a odmítnutí kroku. Kontrola archivu čte 16 časových řad a souhrn z `docs/protokoly/plovani`. Používej Python se zapnutými kontrolami `assert`.

Příklady jednoho plování a jednoho vylévání

```sh
build/core/FloatRuns build/float-test.csv 15 960 750 12 scaled
build/core/SpillRuns build/pour-test.csv 10 960 1100 45 flush-scaled drive 3 slice
```

Při více konfiguracích najdeš spustitelné soubory v podsložce `Release`. Program `FloatRuns` přijímá cestu k CSV, rozteč 15 nebo 10 mm, frekvenci v Hz, hmotnost v gramech a počáteční úhel ve stupních. Volba `scaled` nastaví referenci tlumení na 480 Hz. `SpillRuns` je popsaný v [laboratoři odtoku](../Spill/README.md). Nově přijímá dobu naklánění v celých sekundách před volitelným `slice` a režim `flush-scaled`.

## Vytvoření ukázky

```sh
python3 Lab/Float/series.py
python3 Lab/Float/series.py --check
python3 Lab/Float/web.py
python3 -m pip install playwright
python3 -m playwright install chromium
python3 Lab/Float/check_web.py
python3 Lab/Float/movie.py
```

Bez parametrů `series.py` provede výpočty a uloží CSV i binární řezy do `build/float/series`. Výpočet jemné varianty může trvat několik minut. Přepínač `--check` zkontroluje existující lokální výsledky a obnoví souhrn. Archiv nemění. `web.py` potřebuje i řezy z lokálního výpočtu. Vytvoří samostatný soubor `build/float/Plovani.html`. Přesný test proti archivním hodnotám může zachytit rozdíly v numerice různých překladačů. Pro `Plovani.mp4` a `Plovani.png` vyžaduje `movie.py` také FFmpeg s libx264. Skripty použijí systémové Chromium, pokud je dostupné.

## Použití v jádře

`FloatingVessel::Start` přijímá geometrii, souřadnice těžiště suchého pláště, náklon v radiánech, svislou rychlost v m/s a úhlovou rychlost v rad/s. Částice inicializuj v `ParticleLiquid` mimo materiál stěn. Případná náplň se musí započíst mezi částice. Nepřidávej ji k suché hmotnosti.

`Step(water, dt)` posune nádobu i vodu o jeden krok v sekundách. Při překročení limitu pohybu zkus kratší krok. Při střetu s hranicí výpočetního prostoru je nutné pokus zastavit. `Read()` vrací polohu, rychlosti, svislou sílu vody a moment kolem Y za poslední krok. `Boundary()` vrací polohu stěn. V ukázce je výška středu dna souřadnicí Z bodu `Boundary().World({0, 0, -geometry.Height()})`.
