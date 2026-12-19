# v65 · Stabilita fyzikálního jádra

**19. 12. 2026 · Implementováno a ověřeno lokálně na Windows x64**

[Zadání](../Plan-3D.md) · [Původní audit](Audit-jadra-v64.md) · [Výsledky sond](v65/probes.txt) · [Měření](v65/audit.csv) · [Kompatibilita](v65/compat.log)

Výchozí revize `b0b991f` s místními úpravami pro UE 5.9 a prezentaci Údolí. V65 je pracovní milník. Formáty uložených dat `Region` v2 i `Valley` v1 zůstávají stejné. Nový objemový řešič začíná až v66.

## Opravy a jejich ověření

Před změnou produkčního kódu selhaly všechny tři nově přidané skupiny CTest. Po opravách prošly v Release i Debug.

| Problém a test | Původní chování | Ověřený výsledek |
|---|---|---|
| A1 · [FluidJenda.Region.DropConflict](../../Tests/Core/RegionTests.cpp) | Dvě totožné rezervace prošly. Oba pokusy o krok selhaly, čas stál. | Druhá rezervace nepřejde, neubere dárci vodu ani nespotřebuje ID. Dva následující kroky uspějí. |
| A2 · [FluidJenda.Flow.DryMomentum](../../Tests/Core/FlowTests.cpp) | Vstup s nulovou hloubkou a nenulovým tokem prošel krokem. Po 0,01 s byla v buňce hloubka 0,01066046 m. | Řešič odmítne vstup před vyhodnocením toků. Čas a voda zůstanou beze změny. |
| A3 · [FluidJenda.Valley.AtomicTick](../../Tests/Core/ValleyTests.cpp) | Po odmítnutí prvního vzorku zůstal čas pole 0,02060914 s a řezem prošlo 0,446163 m³. | Stav se vrátí na 0 s, 0 m³ a tick 0. Po opakování vznikne shodný uložený stav jako bez odmítnutí. |

### A1 · Rezervace a předávání

[Region](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Region.cpp) kontroluje odstup pro stejný termín i vůči aktivním částicím při okamžitém vložení. Využívá stejné pravidlo jako `ParticleLiquid::Inject`. Vzdálenost přesně 0,96 rozteče je přípustná. Převod nejprve rezervuje místo u příjemce. [Kodek](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/RegionCodec.cpp) kontroluje celou seřazenou dávku pomocí prostorových přihrádek. Starý soubor se současnými překrývajícími se rezervacemi odmítne bez zásahu do otevřeného stavu. Platné soubory není třeba převádět.

Budoucí poloha letící kapky není při rezervaci známá. Pokud je při splatnosti místo obsazené, `StepDrops(dt, &blockedId)` vrátí neúspěch s ID blokované rezervace. Volající může použít `DelayPendingFrom(blockedId, ticks)` a opakovat tentýž krok. Posune se také celý následující úsek fronty, aby zůstalo zachováno pořadí ID. Nulové ID při neúspěchu označuje jinou příčinu. Původní `Step` samo nic nepřeplánuje. Test pokrývá i obnovení fronty, odmítnutí přetečení a jediný dopad pro každé ID.

### A2 · Stav suché buňky

[State::Valid a Cell::Valid](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/Flow.h) sdílejí podmínku `h == 0 ⇒ qx == qy == 0`. Platí v obou osách, při obráceném průchodu, na západní hranici, ve spojených sítích, při odběru, změně terénu, převzorkování, ukládání a obnově. Tenká kladná vrstva je platná i pod prahem pro stabilizaci rychlosti. `badCell` hlásí index chybné buňky, u vnějšího souseda index přilehlé západní buňky. Neúspěšný výpočet průtoků nepublikuje ani částečný seznam.

### A3 · Obnova celého intervalu

[Valley::TickObserved](../../Source/FluidJendaLab/Private/Valley.cpp) rozlišuje úspěch a odmítnutí pozorovatelem, řešičem nebo řízením vozu. `StopSampling` ukončí odečty a fyzika pokračuje. Původní `Tick` zachovává význam `false` jako odmítnutí celého intervalu. `Flow::StepGuard` obnoví vodu, geometrii hráze, hodiny, čítače i publikované toky. Stav brány, propustku a vozu se potvrdí až na konci. Při chybě zůstává dlužný čas na další pokus.

Pozorovatel čte živé mezivýsledky. Vlastní externí výstupy musí publikovat až po úspěchu. Již zapsaná data v cizím souboru fyzikální jádro nemůže vrátit. Kontrola zahrnula volající ve Forecast, ReliabilityRuns, BypassRuns a WaveRuns. Test odmítá první, prostřední i poslední podkrok, vynutí selhání řešiče po několika úspěšných podkrocích a samostatně selhání vozu.

## Výsledky

- CMake Release x64, Visual Studio 2026, MSVC 19.52.37032, SDK 10.0.28000.0. Finální `Tools/verify.py --inventory --profile-smoke` s výstupem přesměrovaným do `build/v65` ověřil [seznam 255 testů](../../Tests/CoreTests.txt). Všech 255 prošlo, 0 přeskočených, samotné CTest při šesti souběžných úlohách 74,06 s. Prošly také životní cyklus oblasti, přepad, směsi, teplo, zvuk a rychlý profil CPU.
- Osm kontrol v Debug a znovu v Release z oddělené kopie zdrojů bez předchozích binárek. K trojici výše přibyly `Region.Transfer`, `Region.Corrupt`, `Shores`, `Terrain` a `HostClock`. Výsledek 8/8 v obou případech. Kopie zahrnovala i nové lokální soubory.
- Tři dvojice starších stavů vody a tělesa načteny, porovnání 3 641 společných časů s v64 ukázalo nulové odchylky sledovaných veličin i času událostí. Po třech nových obnovách a pokračování po 60 s shodné koncové bajty. U tří dvojic původních stavů přepadu se vždy vrátilo 90 ml. Odchylky časových řad dopadlé a letící vody i pěny byly nulové.
- UE 5.9.0, Win64 Development, MSVC 14.50.35741 a SDK 10.0.26100.0. UBT uspěl, `FluidJendaSmoke PASS` s návratem 0. Grafický průlet `-ValleyTour -RenderOffscreen -NoSound` skončil kódem 0. Záběry 138, 183 a 228 se shodují po bajtech s předchozím průletem. U záběru nádrže 93 se liší 277 z 1 024 000 pixelů, největší rozdíl RGB je 3 z 255. Průlet ověřil grafiku, zvukový výstup zůstal vypnutý.
- Zůstávají upozornění MSVC C4805 v `Lab/Flooding/Balance.h`, závislost Fab/ToolsetRegistry a registrace editorových widgetů v UE. Linux, macOS a samostatný balíček Shipping v této etapě nebyly ověřeny.

## Cena návratu při chybě

Ryzen 9 9950X3D, bez vykreslování. Tři série po 120 voláních, jedno volání představuje 0,1 s simulace. Stejná metodika jako [v64](Audit-3D/audit.csv). Tabulka uvádí medián tří mediánů. Poslední sloupec je nejhorší p95 ze tří finálních sérií.

| Scéna | v64 | [První oprava](v65/uncached.csv) | [v65 s opakovaným využitím paměti](v65/audit.csv) | Změna proti v64 | p95 v65 |
|---|---:|---:|---:|---:|---:|
| Výpust | 2,928 ms | 3,392 ms | 3,225 ms | +10,1 % | 4,998 ms |
| Průrva | 3,434 ms | 3,896 ms | 3,753 ms | +9,3 % | 4,087 ms |

Shodně s v64 proběhlo 719 a 787 podkroků za 12 s. Největší absolutní odchylka objemu v Údolí byla 1,37 × 10⁻¹⁰ m³. Návrat vyžaduje kopii buněk, v běžném Údolí 32 768 × 56 B = 1,75 MiB pro záložní pole na tomto sestavení. Paměť zůstává dostupná k opakovanému použití. Rozdíl časů zahrnuje i další kontroly a proměnlivou zátěž PC. [Samostatné měření jader](v65/baseline.csv) neobsahuje transakci Údolí.

## Opakování

Z kořene repozitáře s CMake a Pythonem v PATH. Standardní cesta ověřovacího skriptu je `build/preflight`. Staré výstupy pro porovnání uchovat v jiné složce před spuštěním.

```powershell
python Tools/verify.py --inventory --profile-smoke
cmake --build build/preflight --config Release --target Audit3D
& ./build/preflight/Release/Audit3D.exe > build/preflight/audit.csv 2> build/preflight/probes.txt
ctest --test-dir build/preflight -C Release -R 'DropConflict|DryMomentum|AtomicTick' --output-on-failure
./Tools/Start-FluidJenda.ps1 -UnrealRoot "$env:USERPROFILE\Epic Games\UE_5.9"
```

Pro porovnání obou sad využít `Lab/Operations/compare.py` a `Lab/Spillway/compare.py` se starou a novou složkou příslušného pokusu. [Pokyny pro grafický průlet](../Udoli-3D.md).
