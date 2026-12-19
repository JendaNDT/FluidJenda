# v66 · Prostorová mřížka a laboratorní nádrž

**19. 12. 2026 · Windows x64 · D01 splněn, D02 připraven pro v67**

[Plán](../Plan-3D.md) · [Rozhraní jádra](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/Volume3D.h) · [Spuštění laboratoře](../../Lab/Volume3D/README.md) · [CSV řezu](v66/section.csv)

![Řez nádrží a analytický přetlak ve vodě](v66/section.svg)

## Co bylo ověřeno

Uzavřený box 1 m³ obsahuje 0,5 m³ vody o hmotnosti 500 kg. Laboratoř předepisuje hydrostatický přetlak pro t = 0 s. Testy porovnávají **každou buňku** s výrazem `max(0, 4905 − 9810 (k + 0,5) / N)`. Na dně extrapolují dvě nejnižší hodnoty výrazem `1,5 p₀ − 0,5 p₁`.

| Síť | Δx | Paměť polí | Největší odchylka ve středu | Přetlak na dně |
|---|---:|---:|---:|---:|
| 20³ | 5 cm | 796 800 B | 4,55 × 10⁻¹³ Pa | 4 905 Pa |
| 40³ | 2,5 cm | 6 259 200 B | 4,55 × 10⁻¹³ Pa | 4 905 Pa |
| 80³ | 1,25 cm | 49 612 800 B | 4,55 × 10⁻¹³ Pa | 4 905 Pa |

Časová osa došla na všech třech sítích přesně do 60 s se sdílenými neměnnými poli. Toto měří plánování času. **Dynamická zkouška D02 zůstává otevřená.** Ve v67 musí řešič při zapnuté gravitaci doložit průběh tlaku, rezidua, špičku rychlosti a nulový únik. Údolí nadále používá svůj dosavadní výpočet. Kód scény se ve v66 mění pouze v režimu `-FluidJendaSmoke`.

## Rozhraní a meze

- [MacGrid](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/MacGrid.cpp) ukládá čtyři souvislá pole typu double ve strukturách po třech hodnotách. X se mění nejrychleji. Objem je kompenzovaný součet `Σ α β Δx³`. Plocha stěny je v m², obě rychlosti jsou kladné ve směru kladné osy. Vnější stěny a stěny u plně pevných buněk jsou uzavřené. Uvnitř může inicializace dodat vlastní podíly, plochy, rychlosti a tlak.
- [DomainWorld](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/DomainWorld.cpp) připraví celou sadu v pořadí podle ID a zveřejní ji najednou. Boxy zahrnují spodní hranici a vylučují horní. Sousední oblasti smí sdílet stěnu. Měrka vrací hodnoty ve středu nalezené buňky, rychlost je průměr dvojice protilehlých stěn. Částečně zaplněná buňka poskytuje podíly. Přesná poloha hladiny uvnitř buňky vyžaduje rekonstrukci rozhraní.
- `MacGrid::Estimate` ověřuje celočíselné součiny a fyzikální rozsah před přidělením polí. Výchozí limit činí 256 MiB na oblast a 512 MiB na svět. Zahrnuje všechna živá pole včetně starších snímků, rozpracované náhrady a sdílení mezi revizemi. Režie alokátoru a metadata jsou mimo údaj v tabulce. Počet oblastí je omezen na 1 024, počet časových značek i podkroků v jednom intervalu na 65 536. D01 ověřuje řízené vyčerpání limitů. Vyčerpání veškeré paměti operačního systému jsme nevyvolávali.
- [Plánovač](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/VolumeStep.cpp) vybere nejpřísnější mez všech oblastí podle maximálního kroku, součtu maxim rychlostí na osách včetně stěn, gravitace a viskozity. Úseky mezi značkami dělí rovnoměrně. Konec úseku přebírá přesně ze vstupu. Časové značky každého intervalu `(t₀, t₁]` jsou seřazené podle času a ID. V režimu `Timeline` vzniknou události až při potvrzení. `Dynamics` vrací `Unsupported`. Reziduum v této verzi zůstává nulové, tlaková soustava se zatím nesestavuje.
- Svět ovládá jedno vlákno. Již získané snímky lze předat čtenářům. Pokus drží konkrétní základní snímek, takže i dvě shodně očíslované revize různých světů jsou odlišné. `Discard` uvolní pokus včetně událostí. Nové volání `TryAdvance` s týmž pokusem nejprve zruší jeho předchozí obsah.

## Testy a reprodukce

Základ `b0b991f` s místními změnami v65 a UE 5.9. CMake, Visual Studio 2026, MSVC 19.52.37032, Windows SDK 10.0.28000.0, Python 3.15. Příkazy z kořene repozitáře s nástroji v PATH, vyhrazená složka měření byla `build/v66`.

```powershell
python Tools/verify.py --inventory --profile-smoke
cmake --build build/preflight --config Debug --target VolumeTests VolumeLab
ctest --test-dir build/preflight -C Debug -R 'FluidJenda.Volume[.]' --output-on-failure
& ./build/preflight/Release/VolumeTests.exe Hydrostatic
& ./build/preflight/Release/VolumeTests.exe Sweep
```

| Kontrola | Výsledek |
|---|---|
| CTest Release a inventář | Oba běhy 265/265 včetně původních 255 testů. Finální běh po opravách trval 120,89 s, bez přeskočených testů. Prošly také krátké běhy nástrojů `--profile-smoke`. |
| [Testy jádra](../../Tests/Core/VolumeTests.cpp) | Invalid, Budget, Layout, Masks, Probes, Schedule, Transaction, Hydrostatic a Sweep prošly v Release i Debug. Samostatné sestavení MSVC `/W4 /WX /fsanitize=address` prošlo všech devět skupin bez hlášení AddressSanitizeru. |
| [Export](../../Tests/Reference/VolumeExport.py) | Desátá skupina prošla v obou konfiguracích. Samostatná kontrola 8 400 řádků CSV, souřadnic bodů SVG a pěti chybných parametrů. Ukázkové soubory pro 20³ byly bajtově shodné v Debug i Release. |
| UE 5.9 | `FluidJendaLabEditor Win64 Development` sestaven. Spuštění `-game -FluidJendaSmoke -NullRHI -NoSound` vrátilo `FluidJendaVolume66 PASS` a `FluidJendaSmoke PASS`, návratový kód 0. |

**D01.** Ověřené odmítnutí zahrnuje neplatné a přetékající rozměry, NaN, nekonečno, prázdnou a zcela pevnou oblast, vadná pole, překrytí, překročení limitu, neplatné značky, starou revizi i dvojí potvrzení. Chyba v druhé oblasti zachovala identitu předchozího snímku a počet živých bajtů. Po resetu i zániku světa zůstaly výsledky čitelné. V 512 boxech různých tvarů proběhlo 10 240 potvrzení. Největší absolutní odchylka počáteční hmotnosti od součinu plochy dna, hloubky a hustoty byla 7,28 × 10⁻¹² kg.

Dva dodatečné testy selhaly před opravou. Opakované odčítání časů při pevné délce 0,01 s mohlo vyžádat nadbytečný podkrok. Po omezení tolerance podle přesnosti času a délky kroku prošlo 1 000 po sobě jdoucích intervalů. Inicializátor také mohl spustit vnořenou přípravu. Během přípravy nyní svět odmítne další přípravu, reset i potvrzení.

Sestavení hlásilo stávající varování C4805 v `Lab/Flooding/Balance.h` a upozornění UBT na chybějící deklaraci závislosti pluginu Fab na ToolsetRegistry.
