# Ponor a vztlak · E05

Spouštěj z kořene FluidJendy. Výpočet v C++17 používá stejné jádro v příkazové řádce i v prohlížeči. [Protokol](../../docs/protokoly/Ponor-v24.md) popisuje model, pokusy a omezení.

## Samostatné sestavení a běhy

Příkazy níže předpokládají CMake od verze 3.20 a generátor s jednou konfigurací.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/core --target ImmersionRuns ImmersionParticles ImmersionTests -j2
ctest --test-dir build/core -R Immersion --output-on-failure
build/core/ImmersionRuns build/dip/measurements
build/core/ImmersionRuns build/dip/measurements --all-pours
build/core/ImmersionParticles build/dip/measurements/pbf-50.csv 50
build/core/ImmersionParticles build/dip/measurements/pbf-100.csv 100
```

První běh uloží `runs.csv` a `tank.csv`. Volba `--all-pours` vytvoří samostatné `returns.csv` s každým nastavením pro vytažení. Poslední dva příkazy jsou náročnější srovnávací pokusy s částicemi v celé nádrži. Argument 50 nebo 100 určuje počet vzorků na metr. Běhy skončí chybou při odmítnutém kroku, překročení stěny zjištěném podle změny příslušnosti částice nebo porušení bilance. Rozdíl od geometrické kapacity zůstává v datech pro další vývoj.

## Použití jádra

```cpp
#include "FluidJenda/Immersion.h"

bool DipExample(FluidJenda::VesselReading& last) {
    FluidJenda::Flow tank(4,4,.08);
    for (auto& c : tank.cells) c.water.h=.20;
    FluidJenda::Immersion cup;
    FluidJenda::VesselGeometry shape;
    if (!cup.Attach(tank,2,2,shape,.38-shape.Height())) return false;
    for (int i=1;i<=3600;++i) {
        const double t=i/600.;
        if (!tank.Advance(t)) return false;
        if (t<=1.) {
            const double rim=.38-.18*t*t*(3.-2.*t);
            if (!cup.Hold(tank,rim-shape.Height())) return false;
        } else if (!cup.Release(tank)) return false;
    }
    last=cup.Read();
    return true;
}
```

- Rozměry jsou v metrech, časy v sekundách, objemy v m³ a síly v newtonech. Souřadnice dna označuje vnější spodní stranu nádoby. Počáteční náplň v `Attach` dodává volající.
- Střed je ve vnitřním vrcholu mřížky. Čtverec zabírá nejvýše 80 % plochy každé ze čtyř sousedních buněk. Během pokusu neměň v těchto buňkách dno ani překážky. Změnu efektivního dna spravuje `Immersion`.
- Po každém `Flow::Advance` na absolutní čas zavolej právě jeden z kroků `Hold` nebo `Release`. Interval musí být mezi 10⁻⁷ a 0,01 s. Při odmítnutí kroku nádoby zůstává mřížka ve stavu po `Advance`. Pro opakování s kratším krokem obnov oba stavy před `Advance`.
- `Read().grip` je síla ruky na nádobu. `support` je reakce podlahy při volném pohybu. `impulseX` a `impulseY` zaznamenávají vodorovnou hybnost odebranou s vodou v posledním kroku.
- Při vytažení nad hladinu a zastavení lze použít `ToParticles` s prázdnou instancí `ParticleLiquid`. Musí se do ní vejít celý obsah. Rozteč se přizpůsobí objemu, čas navazuje na mřížku a obsah nádoby se při úspěchu vynuluje. Pro vylití a dopady viz [Experiment.h](Experiment.h). Dráha měření je v [Motion.h](Motion.h).

## Ukázka bez připojení

V prostředí Pythonu 3 s balíčky Zig a Playwright spusť následující příkazy. Test a záznam používají systémový Chromium, případně verzi dodanou přes Playwright. Pro video je potřeba FFmpeg s libx264.

```sh
python3 -m pip install ziglang==0.14.1 playwright
python3 -m playwright install chromium
python3 Lab/Immersion/web.py
python3 Lab/Immersion/check_web.py
python3 Lab/Immersion/movie.py
```

Otevři `build/dip/Ponor.html`. Soubor obsahuje i WebAssembly. Zdrojová šablona `index.html` čeká na vložení přeloženého modulu. Kontrola prochází všech 306 nastavení ponoru, porovnává 14 výsledků s uloženými běhy C++ a přehraje výchozí vylití. Záznam `Ponor.mp4` používá každý druhý vzorek z 60 Hz při 20 snímcích za sekundu. Čas v obraze ukazuje čas simulace. Snímek `Ponor.png` odpovídá 1,80 s.
