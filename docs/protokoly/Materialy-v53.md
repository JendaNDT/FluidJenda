# v53 · Hustota, vztlak a přenos kapaliny

[Offline přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v53/Materialy.html) · [Data CSV](https://github.com/JendaNDT/FluidJenda/releases/download/v53/Materialy.csv) · [Projekt pro UE5](https://github.com/JendaNDT/FluidJenda/releases/download/v53/FluidJenda-UE5-v53.zip) · [První spuštění](../Start-UE5-v53.md)

**V jedné simulované oblasti je vždy jediná homogenní kapalina.** Ve stejné hře může běžet více samostatných oblastí. Hustota určuje hmotnost, vztlak, hydrostatický přetlak, odpor při pohybu, impulsy na stěnách a hybnost při přelití. Viskozita je zatím jen uložený údaj. Med má vyšší hmotnost při stejném objemu. Jeho pomalé stékání, ulpívání a rozpouštění ve vodě zůstávají otevřené.

## Jak číst výsledek

Pustili jsme prázdnou nádobu o hmotnosti 950 g, která v počáteční poloze vytlačuje přesně litr kapaliny. V klidu je odpor nulový. Od vztlaku jsme odečetli tíhu nádoby 9,3195 N. Kladná síla míří vzhůru.

| Materiál | ID | Hustota (kg/m³) | Referenční μ (Pa·s) | Hmotnost 0,5 l | Počáteční síla | První pohyb |
|---|---|---|---|---|---|---|
| Voda | 1 | 1 000 | 0,001 | 500 g | +0,4905 N | vzhůru |
| Olej | 2 | 900 | 0,065 | 450 g | −0,4905 N | dolů |
| Med | 3 | 1 420 | 10 | 710 g | +4,6107 N | vzhůru |

Jde o příklady pro srovnání při pokojové teplotě. Hustota vody zachovává kalibraci do v52. U oleje a medu záleží na složení a teplotě. Zkouška ověřuje účinek hustoty. Z průběhu kmitání nelze usuzovat na skutečnou dobu ustálení v medu.

- **Přehrávač** zobrazuje tři samostatné výpočty `Immersion`. Nádoba se pohybuje svisle v nádrži 40 × 40 cm s 32 litry kapaliny. Půdorys mřížky má 2 × 2 buňky. Krok po uvolnění je 1/240 s, záznam má 60 vzorků za sekundu a zahrnuje oba konce třísekundového intervalu. První snímek zachycuje okamžik uvolnění. Šipka udává směr výsledné síly, nádoba může setrvačností ještě pokračovat opačně.
- **Přelití** ověřuje samostatná sada 3D testů. Z mřížky se odebere 500 částic po jednom mililitru. Pohyb nádoby je předepsaný. Během čtyř sekund při 600 krocích za sekundu se sleduje součet hmotnosti v mřížce a částicích včetně částic ve vzduchu. Při úplném vylití skončí všech 500 ml ve druhé části nádrže. Pro každou kapalinu platí mez chyby 10⁻⁹ kg pro hmotnost, 10⁻¹² m³ pro objem a 10⁻¹⁰ kg·m/s pro nespojitost hybnosti při převodech. Svislý impuls při dopadu přebírá podklad.
- **Omezení vztlaku** popsané ve [v52](Tempo-v52.md) stále platí pro částicový model. Svisle vedená nádoba v přehrávači používá hydrostatický výpočet. Tyto dvě zkoušky měří různé vlastnosti.

## Použití v C++

```cpp
#include "FluidJenda/SurfaceExchange.h"

bool PrepareOil()
{
    using namespace FluidJenda;
    const auto oil = FluidMaterial::Oil();
    Flow tank(2, 2, .5, oil);
    tank.cells[0].water.h = .2;
    ParticleSettings settings;
    settings.spacing = .1;
    settings.material = oil;
    ParticleLiquid sample;
    if (!sample.Prepare(settings)) return false;
    ExchangeReceipt receipt;
    return SurfaceExchange{}.Take(tank, sample, {{.25, .25, .1}}, receipt);
}
```

Příklad odebere jeden litr oleje o hmotnosti 0,9 kg. `ExchangeReceipt` vrací objem, hmotnost a vektor hybnosti. Výchozí konstrukce bez nastavení materiálu používá vodu.

- `FluidMaterial::TryCustom(id, densityKgM3, viscosityPaS, out)` přijímá ID od 4, kladnou konečnou hustotu a konečnou nezápornou dynamickou viskozitu. Při chybě ponechá výstup beze změny. Pro vlastní druh používej stále stejné ID a parametry.
- `FluidInteraction::Relation()` označí dvojici voda a olej jako nemísitelnou, vodu a med jako rozpustnou a ostatní neznámé dvojice jako neurčené. `CanTransfer()` vyžaduje úplnou shodu ID, hustoty i viskozity. Odlišné kapaliny se při předávání mezi mřížkami, částicemi, dávkovačem a nádobou odmítnou před změnou stavu. Olejová vrstva, kapky v druhé kapalině, emulze ani transport koncentrace zatím nevznikají.
- Zadáš-li zdroj pouze jako objem, průtok nebo surové částice bez označení, odpovídáš za shodu s materiálem oblasti. U externí dávky použij `Immersion::Admit(volume, source)` nebo `FillSource::Start(volume, rate, source)`. Při změně materiálu založ novou simulaci. Po novém naplnění částic obnov i sledování původu přes `VesselLoad::Begin`.
- Stav mřížky zůstává v metrech a m²/s. U stejně husté kapaliny se hustota v rovnicích mělké vody vykrátí. Pro síly a hybnost se uplatní až převod do fyzikálních jednotek. XSPH vyhlazuje rychlost částic numericky. `DynamicViscosityPaS()` a `KinematicViscosityM2s()` poskytují μ a μ/ρ pro budoucí výpočet, `SimulatesViscosity` je vypnuté.

## Unreal Engine

V hostitelském projektu vytvoř **Data Asset** třídy `UFluidJendaMaterial`. Zvol Water, Oil, Honey nebo Custom. V Blueprintu lze číst `GetFluidProperties`. Při neplatném nastavení vrátí funkce chybu a vynuluje výstupy. Hostitel v C++ zavolá `TryResolve` a při úspěchu předá výsledek při vytváření oblasti jako ve výše uvedeném příkladu.

Vytvoření assetu samo nepřepne běžící scénu. Údolí a jeho uložené stavy nadále používají vodu. `SampleWater` nově u platných vzorků vrací ID, hustotu a hydrostatický přetlak u dna v Pa. Pro hloubku 240 cm má vyjít 23 544 Pa. Před čtením ověř stav Wet nebo Dry. Zdrojový kód pro Unreal včetně automatické kontroly čeká na první sestavení ve Windows.

## Opakování bez enginu

Z kořene repozitáře s CMake, C++17 a Pythonem spusť v prostředí s jednou konfigurací sestavení následující příkazy.

```sh
cmake -S . -B build/core -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --parallel 2
ctest --test-dir build/core --output-on-failure
build/core/MaterialTests Immersion > build/Materialy.csv
python3 Lab/Materials/view.py build/Materialy.csv build/Materialy.html
```

U generátoru Visual Studio přidej k sestavení `--config Release` a k testům `-C Release`. Pro zápis CSV ve Windows PowerShellu použij `cmd /c "build\core\Release\MaterialTests.exe Immersion > build\Materialy.csv"` a pro Python příkaz `py -3`.

Ověřeno na Linuxu s GCC 14.2 v režimu Release. Prošlo všech 152 dosavadních testů i sedm nových. Pět testů `FluidJenda.Material.*` kontroluje parametry, přenos, ponoření, obsah nádoby a impulsy. `FluidJenda.Exchange.OilCarry` a `HoneyCarry` opakují úplné přelití pro další dvě kapaliny.
