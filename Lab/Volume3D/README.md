# Volume3D · prostorová simulace vody

## Pohyblivá hladina v68

[Kontakt a vzduch](../../docs/protokoly/Kontakt-v68.md) · [Přenos tvaru](../../docs/protokoly/Opravy-v68.md) · [Původní D04–D06](../../docs/protokoly/Povrch-v68.md) · [Scénáře](SurfaceLab.cpp) · [Interaktivní graf MARIN](../../docs/protokoly/v68-kontakt/marin.html)

```powershell
cmake -S . -B build/v68 -DBUILD_TESTING=ON
cmake --build build/v68 --config Release --target SurfaceLab TransportTests
ctest --test-dir build/v68 -C Release -R 'FluidJenda.Transport[.]' --output-on-failure
& ./build/v68/Release/SurfaceLab.exe jet 40 1000 35
python Tests/Reference/SurfaceChecks.py --synthetic docs/protokoly/v68-kontakt
```

Po názvu případu následuje počet buněk na metr, převrácená hodnota nejdelšího kroku v sekundách a počet intervalů. Standardní výstup obsahuje CSV, diagnostika jde na stderr. Při překročení limitu se interval půlí nejvýše do hloubky 12. Pro skutečné kroky viz [záznam běhů](../../docs/protokoly/v68-kontakt/runs.txt).

| Případ | Interval | Veličiny |
|---|---|---|
| `translate`, `rotate` | 1 s | Tvar, těžiště a bilance po jedné nebo 60 periodách. `maxHalfPeriodL1` zahrnuje i mezilehlé půlperiody. |
| `channel`, `full`, `pbf` | 10 ms | Kanál se symetrií, celá šířka na mřížce a částice. Obě měrky a objem. |
| `marin`, `sensor`, `vent` | 10 ms | H2, H4, P1, P7. Druhá varianta ukládá deset vzorků na interval. Třetí odvětrá všechny rozlišené kapsy a ponechá model filmu. |
| `fall` | 2 ms | Těžiště, vzduchová mezera a kontakt s tůní. |
| `jet` | 10 ms | Svislý profil každých 50 ms, α a rychlosti v ose X a Z. |

Přepočet celé matice vyžaduje desítky minut na CPU. [Archiv měření SPHERIC 2](https://www.spheric-sph.org/tests/test-02) ulož jako `build/v68/spheric.zip`. Bez `--archive` stačí standardní knihovna Pythonu 3.10+ a vyhodnotí se pouze syntetické meze. Bez `--exe` skript očekává již vygenerované soubory CSV a jednotlivé logy. Archivovaná CSV lze vyhodnotit přímo pomocí `SurfaceChecks.py`. Výchozí test ponechává P7 v původním okně 0,40–0,90 s. Volba `--impact` a celá matice hodnotí dopad 0,90–1,40 s. Nesplnění meze vrací kód 1 i po úspěšném vytvoření grafu.

```powershell
python -m pip install xlrd
$data = "docs/protokoly/v68-kontakt"
python Tests/Reference/SurfaceChecks.py --archive build/v68/spheric.zip "$data/marin-40-1000.csv"
python Tests/Reference/SurfaceChecks.py --impact --archive build/v68/spheric.zip "$data/marin-30-1000.csv" "$data/marin-36-1000.csv" "$data/marin-36-2000.csv" "$data/marin-40-1000.csv" "$data/marin-40-2000.csv"
python Tools/surface_cases.py build/v68/repeat --exe build/v68/Release/SurfaceLab.exe --archive build/v68/spheric.zip
```

### Tlak na stěně

Ve `FreeSurface` určuje `VolumeConfig::airBulkPa` objemový modul vzduchu v Pa. Výchozí hodnota 141 855 Pa odpovídá linearizaci kolem jedné atmosféry. Nula vypne tlakovou vazbu rozlišených kapes. Buňky u horního okraje odvětrávají nádrž. Změny objemu plynné fáze v kapse vstupují do tlakové projekce. Přenos zatížení pod rozlišením mřížky ovlivňuje pouze odečet sondy.

Sloupce `gas1_Pa_s`, `gas7_Pa_s` uvádějí příspěvek rozlišeného plynu, `film1_Pa_s`, `film7_Pa_s` příspěvek vrstvy pod rozlišením mřížky. Oba jsou už součástí celkového impulsu. `maxPockets` a `maxGas_Pa` jsou průběžná maxima počtu kapes a absolutní velikosti přetlaku v celé nádrži.

V režimech `FreeSurface` a `Dynamics` přijímá `VolumeInputs::walls` až 16 sond. Například `in.walls={{1,MacAxis::Z,3,3,0}}` umístí sondu na dno pod buňkou (3, 3, 0) v oblasti 1. Volitelné posuny `u,v` vůči středu jsou v násobcích Δx v rozsahu ±0,5 podél dalších dvou os v cyklickém pořadí. Poslední parametr `intoFluid` je +1 nebo −1 podle směru od stěny. Po potvrzení kroku odpovídá index v `grid.Projection().walls` pořadí ve vstupu pro danou oblast v rámci celého seznamu. Impulsy jednotlivých potvrzených intervalů se sčítají, maxima se porovnávají.

V CSV znamená číslice 1 nebo 7 příslušnou sondu. `p1_Pa` a `wet1` jsou poslední tlak a podíl plochy nesoucí tlak. `i1_Pa_s` a `peak1_Pa` zahrnují všechny přijaté podkroky od předchozího řádku. `raw1_Pa_s` vynechává vážení smáčením. `cell1_Pa` je původní bodový odečet pro kontrolu. U čidla P7 platí stejné značení. Průměrný tlak za interval je jeho impuls dělený dobou trvání.

V API nastav `inputs.mode=VolumeMode::FreeSurface`. Příkaz `inputs.gates={{c.id,4,2}}` na začátku intervalu otevře spodní dvě vrstvy na rovině mezi sloupci 3 a 4 přes celou šířku, ostatní uzavře. Další interval bez příkazu zachová stav. Při chybě znovu použij poslední potvrzenou revizi. `grid.Transport()` obsahuje rozsah α, největší Courantovo číslo, změnu objemu, zaokrouhlení a počet omezení toku. `VolumeMode::Advection` slouží pouze k předepsanému periodickému pohybu bez gravitace a tlaku.

## Dynamická zkouška v67

[Výsledky D02 a D03](../../docs/protokoly/Projekce-v67.md) · [Výpočetní jádro](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Projection.cpp)

`ProjectionLab` spouští nádrž s nulovým počátečním tlakem. Argumenty určují rozlišení na každé ose (20, 40, 80), počet kroků za sekundu (60, 120) a dobu výpočtu (1 až 60 s). Řádek CSV obsahuje skutečné délky kroků, počet iterací, reziduum, chybu divergence, horní mez rychlosti, chybu přetlaku u dna, hmotnostní chybu a čas běhu. Nenulový návratový kód znamená chybu příkazu nebo nesplněnou zkoušku.

```powershell
cmake -S . -B build/v67 -DBUILD_TESTING=ON
cmake --build build/v67 --config Release --target ProjectionLab ProjectionTests
& ./build/v67/Release/ProjectionLab.exe 20 60 60
& ./build/v67/Release/ProjectionTests.exe Convergence
ctest --test-dir build/v67 -C Release -R 'FluidJenda.Projection[.]' --output-on-failure
```

`Convergence` spustí dvě oddělené dutiny ve všech šesti kombinacích sítě a kroku. Porovnává rychlosti i tlak s předem známým řešením a provádí druhou projekci téhož pole.

## Analytická reference v66

[Ukázkový řez](../../docs/protokoly/v66/section.svg) · [Data](../../docs/protokoly/v66/section.csv) · [Měřicí protokol](../../docs/protokoly/Objem-v66.md)

`VolumeLab` zapíše analytický stav nádrže v čase 0 s. Rozměry jsou 1 × 1 × 1 m, hladina je 0,5 m nad dnem. Voda má hustotu 1 000 kg/m³. Ve vzduchu je nulový přetlak. Pod vodou je zadán vztah `p = ρ g (0,5 − z)`. Všechny rychlosti začínají na nule.

Z kořene repozitáře s CMake v PATH na Windows a generátorem Visual Studio spustíš například

```powershell
cmake -S . -B build/v66 -DBUILD_TESTING=ON
cmake --build build/v66 --config Release --target VolumeLab VolumeTests
& ./build/v66/Release/VolumeLab.exe build/v66/tank 40
Invoke-Item ./build/v66/tank/section.svg
ctest --test-dir build/v66 -C Release -R 'FluidJenda.Volume[.]' --output-on-failure
```

Poslední argument volí počet buněk na každé ose. Dostupné jsou `20`, `40` a `80`. Výchozí hodnota je `20`. Další běh do stejné složky přepíše oba výstupy. U generátoru s jedinou konfigurací je program přímo ve složce sestavení.

- `section.csv` obsahuje jeden řádek na buňku řezu XZ, od dna nahoru a v každé řadě podle rostoucího X. Řez leží ve středech buněk s indexem `j = N/2` od nuly. Pro 20³ je to y = 0,525 m. Souřadnice jsou v metrech. Sloupce `alpha` a `beta` udávají podíl vody v dostupném objemu a podíl dostupného objemu v buňce. Následuje přetlak v Pa a rychlosti ve směrech X, Y, Z v m/s.
- `section.svg` zobrazuje řez a svislý profil v buňkách `i = j = N/2`. Body pocházejí z měrek, spojitá čára vyjadřuje analytický předpis. Po najetí na bod se ukáže výška a přetlak.

## Použití jádra

```cpp
#include "FluidJenda/Volume3D.h"

bool ReadTank(FluidJenda::VolumeProbe& reading)
{
    using namespace FluidJenda;
    VolumeConfig c;
    c.id=1;
    c.nx=c.ny=c.nz=20;
    c.dx=.05;
    c.depthM=.5;
    DomainWorld world;
    if (!world.Prepare(c)) return false;
    auto initial=world.AcquireSnapshot();
    VolumeTrial trial;
    VolumeInputs inputs{initial->revision,VolumeMode::Dynamics,{{.01,1,c.id}}};
    if (!world.TryAdvance(.02,inputs,trial) || !world.Commit(trial)) return false;
    return world.AcquireSnapshot()->Probe({.5,.5,.1},reading);
}
```

Samotné `Prepare(c)` vytvoří uzavřený box s vodou a nulovým počátečním přetlakem. Pro analytický profil použij `VolumeLab::Tank` z [Tank.h](Tank.h). Vlastní `VolumeSeed` může při inicializaci upravit buňky a stěny. Odkaz na něj stačí po dobu volání `Prepare`.

`Timeline` časuje značky nad neměnnými poli. Výchozí `Dynamics` počítá gravitaci a projekci v každém podkroku. Výsledky posledního dynamického intervalu poskytuje `snapshot->Find(id)->Projection()`. Při chybě zkontroluj `StepResult` a ponech poslední potvrzený snímek. `RetrySmallerDt` nabízí kratší krok. U vyčerpání iterací prověř také mez `maxIterations`.

Pro ustálený přítok a odběr lze před `TryAdvance` zadat např. `inputs.sources={{c.id,0,0,0,.001,{.1,0,0}},{c.id,19,0,0,-.001,{}}};`. Každý zdroj platí pro celý interval a je určen ID oblasti, indexy buňky, průtokem v m³/s a vstupní rychlostí v m/s. Odběr používá místní rychlost. Přítok a odběr musí být v každé propojené části vody vyrovnané. Zdroje podporuje pouze režim `Dynamics`, který vyžaduje pevné stěny a rozhraní vody se vzduchem na stěnách buněk.
