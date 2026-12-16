# Nabírání pod úhlem · E05

[Protokol s výsledky](../../docs/protokoly/Naklon-v25.md) · [Jádro OpenVessel](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/OpenVessel.h) · [Předpis pohybu a měření](Run.cpp)

## Sestavení

Příkazy fungují z kořene repozitáře s CMake 3.20 nebo novějším, kompilátorem C++17 a Pythonem 3. Částicová simulace běží na CPU. Plná sada pokusů s 20 480 částicemi může trvat desítky minut.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/core --config Release --target TiltRuns ImmersionParticles TiltTests -j2
ctest --test-dir build/core -C Release -R Tilt --output-on-failure
python3 Lab/Tilt/measure.py
python3 Lab/Tilt/web.py
```

Pro rychlou zkoušku přidej k oběma skriptům Pythonu přepínač `--coarse`. Vygenerují pouze větev s roztečí 20 mm. Připravený soubor `build/lean/Naklon.html` lze otevřít bez sítě. Soubor `index.html` je šablona. Skript do ní vloží skutečné polohy částic z jednotlivých běhů.

## Jednotlivé běhy

První příkaz níže provede pokus se 100 vzorky na metr, krokem nejvýše 1/480 s a náklonem 30°. U generátorů s více konfiguracemi leží program v podsložce `Release`.

```sh
build/core/TiltRuns build/core/naklon.csv 100 480 30 pressure slice
build/core/TiltRuns build/core/kontrola.csv 100 480 0 contact
build/core/TiltRuns build/core/dozneni.csv 50 480 45 pressure settle
build/core/ImmersionParticles build/core/puvodni.csv 50 480
```

- Prvním argumentem je cílová cesta CSV. Adresář musí existovat. Následuje počet vzorků na metr (50 nebo 100), frekvence kroku (240, 480 nebo 960 Hz), cílový úhel ve stupních (celé číslo od −45 do 45) a režim stěn. Časový krok se při odmítnutí půlí. Stav se zapíše jen po úspěšném kroku.
- `contact` používá geometrický kontakt. `pressure` navíc doplňuje hustotu u stěn. Stěny nádrže mají v obou případech zrcadlení. `slice` přidá k časové řadě binární záznam středového řezu každou 1/30 s. Alternativa `settle` prodlouží dobu po zvednutí o 4 s bez binárního záznamu. Poslední příkaz používá geometrii v24 a umožňuje zadat shodnou frekvenci pro různé rozteče.
- CSV zachovává všechny počty středů i při překročení fyzikální meze. Výpočet se zastaví při poruše celkové bilance, při změně počtu uvnitř bez odpovídajícího průchodu otvorem nebo při neúspěšných opakováních kroku. Průchod se kontroluje v souřadnicích nádoby pomocí úsečky mezi stavy. Jde o diskrétní kontrolu.
- Binární soubor ukládá viditelný pás ±15 mm od střední roviny Y. Každý vzorek má pět bajtů. První slovo obsahuje X v desetinách mm a příznaky nad otvorem (bit 13) nebo uvnitř (bit 14), druhé Z v desetinách mm. Slova jsou little endian. Poslední bajt určuje hloubku v pásu. Značka `0xffff` v prvním slově ukončuje snímek. Čísla na displeji vycházejí z původních nezakrouhlených poloh všech částic.

## Zapojení do jádra

```cpp
#include "FluidJenda/OpenVessel.h"

// The caller supplies an initialized particle domain and a new pose per step.
bool MoveVessel(FluidJenda::ParticleLiquid& water, FluidJenda::Point3 centre,
                double radians, double dt, FluidJenda::Point3& force) {
    FluidJenda::OpenVessel cup;
    if (!cup.Set({},centre,radians)) return false;
    if (!water.Step(dt,&cup)) return false;
    force=water.BoundaryImpulse()*(1./dt);
    return true;
}
```

Střed otvoru se zadává v metrech. Kladné otočení kolem osy Y sklání stranu +X. `OpenVessel` si uchovává jen aktuální polohu a geometrii. Uživatel jádra předepisuje další polohu pro každý dílčí krok. Posun libovolného bodu stěny musí být malý proti poloměru částice. Při zkrácení kroku dopočítej novou polohu stěn pro kratší čas.

`ParticleLiquid::BoundaryImpulse()` udává vektor impulzu vody na předanou překážku v N·s za poslední přijatý krok. Do součtu se započítává geometrická korekce i příspěvek hustoty. Odezva vnějšího boxu je oddělená. Při odmítnutí kroku se poslední úspěšný výsledek nemění. Při seskupení více kroků s různým trváním děl součet impulzů celkovým časem.

`VolumeBelow(z)` spočítá objem vnitřku pod vodorovnou rovinou v m³. `RetentionLimit()` vrátí geometrickou mez po vytažení při klidné hladině. Obě metody slouží k porovnání a stav vody nemění. Při zapojování nového tvaru poskytuje `ParticleBoundary::SupportAt` příspěvek k hustotě a její záporný gradient v jednotkách rozteče částic. Výchozí implementace vrací nulu. Starší experimenty si tím zachovávají původní model.

## Offline kontrola a film

```sh
python3 -m pip install playwright
python3 -m playwright install chromium
python3 Lab/Tilt/check_web.py
python3 Lab/Tilt/movie.py
```

Kontrola používá Chromium bez sítě. Projde všech 136 snímků každého záznamu, porovná údaje s CSV, ověří přepínání při zachování času i dotykové ovládání. Záznam vyžaduje FFmpeg s libx264. Výstupy jsou v `build/lean`. Video používá dva výpočty synchronizované podle času, zpomalené na polovinu. Volba `--still` připraví pouze kontrolní snímek.
