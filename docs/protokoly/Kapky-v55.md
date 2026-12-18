# E05 · Povrchové napětí a smáčivost ve v55

[Offline přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v55/Kapky.html) · [Data pokusů](https://github.com/JendaNDT/FluidJenda/releases/download/v55/Kapky-data.zip) · [První spuštění v UE5](../Start-UE5-v55.md)

Dvě blízké kapky se spojily. Stejná kapka se na smáčivější podložce rozprostřela víc. **Přesné kontaktní úhly zatím model nevystihuje.** Přehrávač ukazuje čelní pohled na záznam 3D částic a oddělený výpočet ideálního tvaru. Přepínač povrchového napětí volí mezi dvěma běhy ze shodného počátečního stavu.

## Kapka na podložce

Z polokoule vody o objemu 0,5390625 µl sledujeme prvních 38 ms bez gravitace. Sklo, kov a vosk označují tři ilustrativní nastavení. Skutečný úhel závisí i na čistotě a úpravě povrchu.

| Podložka | Cíl | Průměr stopy po 38 ms | Výška | Odhad úhlu | Poloviční krok | Jemnější částice s polovičním krokem |
|---|---:|---:|---:|---:|---:|---:|
| Sklo | 40° | 1,424 mm | 0,497 mm | 69,8° | 74,0° | 79,5° |
| Kov | 75° | 1,255 mm | 0,620 mm | 89,3° | 88,8° | 90,1° |
| Vosk | 115° | 1,089 mm | 0,660 mm | 101,0° | 101,5° | 97,2° |

Odhad vychází z výšky h a poloměru stopy a podle vztahu θ = 2 atan2(h, a). Výška je nejvyšší střed částice plus 0,48 d. Poloměr odhadujeme jako odmocninu z dvojnásobku průměru x² + y² ve spodní vrstvě z < d. Sloupec CSV `width_mm` popisuje celou šířku obálky. Průměr stopy je 2 × `radius_mm`. Metoda předpokládá kulový vrchlík a neměří místní tečnu na rozhraní.

Základ má 276 částic, rozestup d = 0,125 mm a 2 000 kroků po 19 µs. Poloviční krok je 9,5 µs. Jemnější běh má 1 088 částic při shodném objemu. Pořadí povrchů vydrželo obě změny, odchylka na skle se ale zvětšila. Vyhlazení rychlostí XSPH 0,6 se aplikuje při každém kroku, takže změna kroku mění i tlumení. Používáme tři iterace, zrcadlení u stěn a vynecháváme fyzikální viskozitu. Jde o snímek pohybující se kapky. K ověření rovnováhy je potřeba sjednotit tlumení za sekundu, počkat na ustálení, změřit profil u kontaktu a porovnat jej se skutečnou kapkou.

## Spojení dvou kapek

Každá kapka má 136 částic. Na začátku jsou v klidu a nejbližší středy dělí 1,36 d, tedy méně než dosah přitažlivosti 1,8 d. Dvojici středů do vzdálenosti 1,25 d považujeme při počítání souvislých skupin za sousedy.

| Povrchové napětí | Skupiny na začátku → na konci | Částice ve středním pásu po 38 ms | Objem po celou dobu |
|---|---:|---:|---:|
| 0,072 N/m | 2 → 1 | 30 | 0,53125 µl |
| vypnuto | 2 → 2 | 0 | 0,53125 µl |

V posledních 11 uložených snímcích zůstala spojená kapka souvislá. Střední pás je oblast |x| < d/2. Test kontroluje také polohu těžiště a v každém kroku počet částic a objem počítaný jako počet × d³. To samo nezaručuje přesnou geometrii hladiny. Neřešíme vzduchovou vrstvu mezi kapkami, odtržení z kohoutku, mísení kapalin ani smáčení pohyblivých těles.

## Zapojení do jádra

```cpp
FluidJenda::ParticleSettings settings;
settings.capillarity = {0.072, true, 40.0};
settings.mirrorWalls = true;
FluidJenda::SphericalCap ideal;
const bool valid = FluidJenda::EquilibriumCap(0.5390625e-9, settings.capillarity, ideal);
```

Hustota vody je 1 000 kg/m³. Nulové napětí zachová původní výpočet. Pro kladné σ přidá jádro před tlakovou korekcí dvojicím stejně velké opačné impulzy. Potenciál je −48 σ d² (1 − (r/(Hd))²)² / (π H⁴) pro r < Hd a nula mimo dosah, H = 1,8. Volitelná přilnavost integruje stejné působení přes poloprostor pod spodní rovinou Z s faktorem (1 + cos θ)/2 podle Youngovy–Duprého rovnice. Platí jediný úhel pro celou podložku, bez hystereze. Pro časový krok platí mez `settings.capillarity.StepLimit(settings.spacing, settings.material)` i stávající omezení posunu částice.

Funkce `EquilibriumCap` vrací pro zadaný objem a úhel ideální rozměry a Laplaceův přetlak 2σ/R. R je poloměr křivosti. Hodnota `ideal_pressure_Pa` je analytická předpověď. V záznamech s vypnutou silou ponecháváme pro srovnání stejnou předlohu při 0,072 N/m. V UE5 předává asset hodnoty `SurfaceTensionNm`, `bWetFloor` a `ContactAngleDeg`. Scéna Údolí dál používá vodní mřížku.

## Opakování mimo Unreal

Z kořene repozitáře s CMake, překladačem C++ a Pythonem 3 spusť pro generátor s jednou konfigurací tyto příkazy.

```sh
cmake -S . -B build/core -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --parallel 2
ctest --test-dir build/core --output-on-failure
build/core/CapillarityRun build/kapky
build/core/CapillarityRun build/polovicni half
build/core/CapillarityRun build/jemne fine
python3 Lab/Capillarity/view.py build/kapky build/Kapky.html
```

V archivu dat stačí spustit `python3 Lab/Capillarity/view.py kapky Kapky.html`. Soubor kapky.csv obsahuje po 81 snímcích osmi běhů. Scény 0 až 3 odpovídají sklu, kovu, vosku a spojení. Sloupec on zapíná sílu. kapky.bin obsahuje polohy ve stejném pořadí. Poloviční a jemnější běhy mají jen tři zapnuté povrchy.

V Linuxu prošlo všech 170 testů. Opakování základního běhu dalo shodné CSV i binární polohy. Sestavení projektu ve Windows, Unreal Header Tool a běh v UE5 zbývá ověřit.
