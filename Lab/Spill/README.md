# Odtok a volné kývání

[Protokol a omezení](../../docs/protokoly/Odtok-v26.md) · [Ukázka pro prohlížeč](https://github.com/JendaNDT/FluidJenda/releases/download/v26/Odtok.html) · [Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v26/Odtok.mp4)

V režimu **Naživo** běží C++ jádro ve WebAssembly. Měň úhel v rozsahu ±65°, pusť nádobu a sleduj, jak změna rozložení vody ovlivní její pohyb. Posuvníkem nebo tlačítkem ji znovu zachytíš. Při nečinnosti se výpočet zastaví. **Puštění** a **Odtok** obsahují dvanáct předpočítaných záznamů, u kterých můžeš měnit čas. Soubory fungují bez připojení. HTML je potřeba otevřít v prohlížeči umožňujícím skripty.

## Sestavení a kontrola

Z kořene repozitáře s CMake, překladačem C++17 a Pythonem 3 spusť

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/core --config Release --target SpillRuns SpillTests
ctest --test-dir build/core -C Release -R FluidJenda.Spill --output-on-failure
python3 Lab/Spill/series.py --audit
```

Pět testů kontroluje kontakt, moment impulzu, periodu prázdné nádoby, vliv vody a odmítnutí kroku. Šestý ověřuje archiv dvaceti pokusů. Při kontrole archivu není potřeba znovu počítat částice. Kontroly používají Python bez přepínače `-O`.

## Přepočet a tvorba ukázky

```sh
python3 Lab/Spill/series.py
python3 Lab/Spill/series.py --check
python3 -m pip install ziglang==0.14.1 playwright
python3 -m playwright install chromium
python3 Lab/Spill/web.py
python3 Lab/Spill/check_web.py
python3 Lab/Spill/movie.py
```

Pro video potřebuješ také FFmpeg s libx264 na cestě PATH. Playwright použije systémové Chromium, pokud je dostupné. `series.py` bez přepínače vytvoří v `build/spill/series` soubory CSV a binární řezy pro náhledy. `--check` zkontroluje lokální výpočty a obnoví souhrn. Archiv v `docs/protokoly/odtok` se tím nemění. `check_web.py` porovnává snímky v HTML s archivem v repozitáři. Při změně modelu nebo rozdílech mezi překladači je třeba případné odchylky vyhodnotit.

Výstupem je `build/spill/Odtok.html` s vloženým modulem a řezy, `Odtok.mp4` a `Odtok.png`. Video přehrává dvě simulace souběžně při poloviční rychlosti, od času 2,60 do 7,00 s.

Pro jeden pokus lze spustit

```sh
build/core/SpillRuns build/one.csv 10 480 1100 45 flush free slice
```

Po cestě k CSV následují rozteč v mm (5 nebo 10), frekvence kroku v Hz (480, 960 nebo 1920), náplň v ml (0 až 1200 po 100), úhel ve stupních (0 až 65), model okraje (`sphere`, `flush`, `pressure`) a pohyb (`drive`, `settle`, `free`). Od v27 volba `flush-scaled` používá okraj `flush` a časové tlumení vztažené ke 480 Hz. Po pohybu lze zadat dobu otáčení 1 až 30 s, výchozí jsou 3 s. Volné kývání podporuje pouze dobu 3 s. Volitelné `slice` na konci ukládá řez po 1/30 s. Při použití více konfigurací je spustitelný soubor ve složce `Release`.

## Použití v jádře

`HingedVessel::Start` nastaví geometrii a závěs, `Boundary()` vrátí aktuální stěny. `Tank.h` ukazuje nasazení částic do připravené nádoby. Každý krok zvol buď `Drive(water, dt, endAngle)`, nebo `Release(water, dt)`. Obě metody už posunou také čas vody. Při odmítnutí kroku ponechají poslední platný stav. Při zkrácení kroku přepočítej i cílovou polohu. `Read()` vrací úhel v radiánech, úhlovou rychlost a momenty v N·m. Kladné otočení kolem Y sklání okraj na straně +X. Vnější nádrž musí být dost velká pro celý pohyb tělesa.
