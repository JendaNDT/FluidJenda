# Audit fyzikálního jádra FluidJenda v64

**19. 12. 2026 · Windows x64 · UE 5.9.0 · základ Git `b0b991f` s místními úpravami pro UE a 3D prezentaci.** [Implementační plán v65–v76](../Plan-3D.md) · [měření](Audit-3D/audit.csv) · [diagnostika](Audit-3D/probes.txt)

**Doporučení** — zachovat `Flow` pro krajinu, `ParticleLiquid` pro malé pokusy a vyvinout objemový řešič s vlastním tlakem, rychlostí XYZ a volným povrchem. První předání má být průhledná nádrž s měřitelným proudem. V Údolí začít pevnou oblastí kolem výpusti. Důvodem jsou omezení dnešního předávání vody a naměřená cena hustého částicového bloku.

## 1. Rozsah a důkazy

Prošel jsem obě větve výpočtu vody, jejich vzájemné převody, ukládání, dotazy, krok Údolí a zdroj geometrie. U těles, směsí, tepla, zvuku a efektů jsem prověřil hranice odpovědnosti a existující testy. Audit nezahrnuje odvození a nezávislou fyzikální validaci každého laboratorního modelu.

| Zkouška | Výsledek | Co dokládá |
|---|---|---|
| Nový adresář `build/audit3d`, CMake Release x64, MSVC 19.52.37032, SDK 10.0.28000.0 | 252/252 CTest, 0 přeskočených, 114,60 s při šesti souběžných úlohách | Samostatné testy na tomto PC. Čas celé sady není výkon jednoho kroku. |
| UnrealBuildTool, FluidJendaLabEditor Win64 Development, MSVC 14.50.35741, SDK 10.0.26100.0 | Succeeded, upozornění na závislost Fab/ToolsetRegistry | Překlad hostitele a pluginu v nainstalovaném UE 5.9.0 |
| `-game -FluidJendaSmoke -NullRHI -NoSound` | PASS, návrat 0 | [Kontroly hostitele](../../Source/FluidJendaLab/Private/FluidJendaGameMode.cpp) včetně dotazů, pulzu, obnovy stavu a výpočtu zvukového bloku |
| [Nový nástroj Audit3D](../../Tests/Reference/Audit3D.cpp) | Dokončil 3 série a 3 cílené sondy | Cena kroku, reziduum objemu a reprodukce níže. Sondy vypisují pozorování i při problematickém výsledku. |

Měřeno na Ryzen 9 9950X3D, GPU RTX 5080 (16 303 MiB dle ovladače 621.47). CMake a UBT zvolily různé sady nástrojů. Tato čísla nelze vydávat za test čistého klonu v64, Linuxu, balíčku Shipping, zvukového výstupu, GPU ani stability na jiném zařízení. Grafický průlet z [předchozí práce](../Udoli-3D.md) je kontrola obrazu.

## 2. Kdo co počítá

| Vrstva | Funkční základ | Omezení významné pro 3D |
|---|---|---|
| [Flow.h](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/Flow.h), [Flow.cpp](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Flow.cpp) | `h, qx, qy` v SI. Konečné objemy, hydrostatická rekonstrukce, tok Rusanov, tření, zdroje, suché buňky, otevřený východ. `StepImpl` omezuje krok podle CFL, při záporné hloubce zkracuje, nejvýše 12 pokusů. `StepCoupled` spojuje západ a východ 1∶1 či 1∶2. | Jedna výška nad dnem. Chybí výškový profil rychlosti, svislý proud a tlaková projekce objemu. `StepMuscl` je omezený laboratorní 1D případ. |
| [Particles.cpp](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Particles.cpp), [Particles.h](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/Particles.h) | Skutečné XYZ, Position Based Fluids, rovnoměrná hmotnost, seznam sousedů, korekce stlačení Jacobiho iterací, oddělení dvojic, volitelná viskozita, kapilarita a reakce stěn. | Uzavřený box. Omezení posunu predikce na půl rozteče, odmítnutí místo automatického dělení. Výchozí XSPH vyhlazuje rychlost na krok. Hranice jednoho milionu vzorků a osmi milionů košů jsou ochrany, nikoli garantovaný výkon. |
| [SurfaceExchange.cpp](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/SurfaceExchange.cpp), [Impact.cpp](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Impact.cpp) | `Take/Land` dávkově převádí objem a vodorovnou hybnost, evidují impuls. `LandWaves` omezuje energii vln. | Odběr přebírá průměr XY a nulovou svislou rychlost. Vlnový režim vyžaduje uzavřenou mokrou plochou nádrž stejné hloubky, bez přítoků a překážek, s omezenou amplitudou. Údolí má členité dno a otevřený odtok. |
| [Region.cpp](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Region.cpp), [RegionCodec.cpp](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/RegionCodec.cpp) | Vlastník vody, čas, ID, čekající kapky, události, revize, výměna a obnova přes dočasný stav. | `StepSpillway` odebírá v předepsaných místech a synchronizuje čas dárce. Neřeší oba dynamické proudy na společném řezu. `ResizeGrid` vyžaduje ploché dno bez staveb a zdrojů. Kódování v2 omezuje samostatný seznam částic na 100 000. |
| [SurfaceWaves.h](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/SurfaceWaves.h), [BodyTank.h](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/BodyTank.h), [FreeVessel.h](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/FreeVessel.h) | Lineární módy, výtlak, vlečení, částicová nádoba se šesti stupni volnosti a výpočet momentů. | Ověřené dílčí pokusy. Vlastní model tělesa a Chaos nesmějí přidávat tutéž sílu dvakrát. |
| [Směsi](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/Mixture.h), [teplo](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/Thermal.h), [pěna](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/Whitewater.h) a zvuk | Materiálové konstanty, samostatné pokusy, události a prezentace. | Přenos hmoty, energie a složení ve všeobecném 3D proudu zatím chybí. Optická tříšť se nesmí přičíst k zásobě. |
| [WaterView.h](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/WaterView.h), [subsystem UE](../../Plugins/FluidJenda/Source/FluidJendaRuntime/Private/FluidJendaSubsystem.cpp) | Čas, stáří, vrstva, stav, jednotky a dávky dotazů. | Jeden aktivní zdroj, čtení sloupce XY. Vstupní Z neurčuje ponoření. `WaveSpeedZ` je změna výšky v pevném místě. Rychlost proudu má Z nastavené na nulu. Tlak u dna je hydrostatický. |
| [Valley.cpp](../../Source/FluidJendaLab/Private/Valley.cpp), [ValleyClock.h](../../Source/FluidJendaLab/Public/ValleyClock.h), [ValleyView.cpp](../../Source/FluidJendaLab/Private/ValleyView.cpp) | 128 × 64 m, běžně 256 × 128 buněk, krok scény 0,1 s, více podkroků CFL. Kamera a síť jsou samostatné. | Vykreslení čte `bed+h` a tok v XY, vynechá hloubky pod 1 mm, síť obnovuje při změně ticku. Krok běží v GameMode. Hodiny mohou provést čtyři tiky za snímek a ponechávají dluh. |

**Důsledek pro výpust.** `Outlet` v `Valley.cpp` přenáší objem podle rozdílu hladin, otevření a koeficientu 0,62. Na straně dárce zmenší oba toky, příjemci zvětší pouze hloubku. Tato aproximace neeviduje příchozí impuls trysky, reakci konstrukce ani ztrátovou práci. Při fyzickém otevření 3D brány musí být toto přemístění pro stejný otvor vypnuté. Propustek pod komunikací má vlastní pár portů. Při protržení se navíc mění výška koruny.

## 3. Změřená cena

[Měření všech tří opakování](Audit-3D/audit.csv). Medián sloupce mediánů, nejvyšší p95 ze tří běhů a medián poměru součtu časů volání ke skutečně simulovanému intervalu. Měřím uplynulý čas včetně případných přerušení. Příprava a odečty mimo volání se neměří.

| Pokus | Délka jednoho volání ve světě | Medián CPU | Nejhorší p95 | s výpočtu / s simulace |
|---|---:|---:|---:|---:|
| Výpust, 32 768 buněk | 100 ms | 2,93 ms | 3,17 ms | 0,0292 |
| Průrva, 32 768 buněk | 100 ms | 3,43 ms | 4,08 ms | 0,0324 |
| PBF, 1 000 částic | 1 ms | 0,850 ms | 0,953 ms | 0,869 |
| PBF, 8 000 částic | 1 ms | 7,95 ms | 8,28 ms | 7,99 |
| PBF, 27 000 částic | 1 ms | 27,74 ms | 28,88 ms | 27,89 |

- Výpust a průrva začínají od času nula, bez zahřátí, vždy 120 tiků po 0,1 s. V prvních 12 s proběhlo 719 a 787 kroků. Největší absolutní `|V + odtok − přítok − V₀|` na koncích tiků bylo 1,37 × 10⁻¹⁰ m³ při V₀ ≈ 2 408,11 m³. Měření končí před zavřením 20s pulzu. Bilance sama nedokládá správnou rychlost výtoku.
- U PBF jde o stejných 64 litrů v boxu 0,4 × 0,4 × 0,8 m, počáteční klid, rozteč 40 / 20 / 13,33 mm, zrcadlené stěny, čtyři iterace, krok 1 ms. Pět zahřívacích a 30 měřených kroků. Nulová změna účetního objemu plyne z počtu vzorků a jejich rozteče. Nestanovuje chybu hustoty ani objemu povrchové sítě. Krátká série vypovídá o ceně tohoto případu, nikoli o dlouhodobé stabilitě.
- [CpuBaseline](Audit-3D/baseline.csv) na jednoduché rovinné úloze uvádí 0,580 / 4,502 / 20,332 ms na jednotlivý podkrok pro 256 × 128, 512² a 1 024². Buňka má všude 0,5 m, roste rozsah. Přímé dělení časů mezi různými úlohami by bylo zavádějící.
- Při rovnoměrné rozteči 0,1 m by jen počáteční zásoba Údolí vyžadovala přibližně 2,41 milionu částic (V₀/d³). Už to překračuje limit jednoho `ParticleLiquid`. Toto je odhad počtu, bez extrapolace FPS. Protokol [v61](Prepad-v61.md) testoval přepad 90 ml, měřítko výpusti vyžaduje nové zkoušky.

## 4. Reprodukované problémy a pořadí oprav

[Doslovný výstup sond](Audit-3D/probes.txt). Všechny tři případy jsou vyvolané cíleně přes C++ API. Z běžného hraní Údolí se jejich výskyt neprokázal. Priority vyjadřují dopad na budoucí propojení.

| ID | Důkaz a dopad | Požadovaná oprava a regresní test |
|---|---|---|
| A1 · vysoká | `Region::QueueDrop` dvakrát přijme stejné místo i tick, `Save` vydá 36 357 B. `StepDrops` zkusí obě injekce. `Inject` vyžaduje odstup 0,96 rozteče. Selže 1 ms i 0,5 ms, tick zůstane 0. Zmenšení kroku neodstraní konflikt dvou zdrojů. | Před přijetím kontrolovat společnou dávku a rezervace. U převodu mezi regiony ponechat při odmítnutí vodu dárci. U budoucích kolizí dát volajícímu konkrétní ID a možnost transakci bezpečně zrušit nebo přeplánovat. Otestovat duplicitu, hraniční odstup, obnovu a jediný dopad. |
| A2 · vysoká pro import | `Flow::validCell` připustí suchou nesolidní buňku s `h=0, qx=1`. Ve dvojici s klidnou hloubkou 1 m přijme `Step(0.01)` výsledek 0,01066046 m v první buňce. `SurfaceExchange::Column` tentýž vstup odmítá, stejně striktní je `RegionCodec`. Pro nulový tok dává vzorec 0,01566046 m. | Sdílet validátor přes celý vstup včetně sousedů, převodů, obnovy a úprav terénu. Přesná nula vyžaduje nulový tok. Tenký kladný film řešit samostatně. Test obou os, obou znamének a žádné změny fyziky při odmítnutí. |
| A3 · vysoká před vazbou | Observer vracející `false` v `Valley::Tick` vrátí neúspěch při `tick=0`, přesto čas pole dosáhl 0,02060914 s a přes řez prošlo 0,446163 m³. Jednotlivý podkrok již byl potvrzen. Totéž riziko vzniká při chybě následujícího podkroku. | Výslovně odlišit zastavení pozorování od odmítnutí fyziky. Připravit stav, tok, hodiny, řízení a události společně. Při chybě vrátit celý interval. Test první, prostřední a poslední chyby, poté shodný opakovaný běh. |

### Další rizika ze čtení kódu

- **A4 · vysoká.** Chybí společný obousměrný řez v členité řece. `StepSpillway` vyžaduje zvláštní nádrž a `StepDrops` ve standardním režimu bez vstupu odmítne vodorovný pohyb při dopadu. Přenos `Land` je použitelná inspirace pro účtování.
- **A5 · vysoká.** `WaterView` půjčuje ukazatele na živý stav. `Region::Step` může vyměnit objekt mřížky. Pro souběžné úlohy a zpožděné čtení GPU je potřeba neměnný snímek s životností a revizí. `SampleWaterBatch` ověřuje herní vlákno, základní dotaz spoléhá na volajícího.
- **A6 · střední.** `Region::Step` kopíruje mřížku, `StepDrops` částice včetně pracovních polí a `Neighbours` sestavuje sousedy v každé iteraci. Před optimalizací zaznamenat alokace, počet párů, dobu každé fáze a špičkovou paměť. Tabulka neměří jednotlivé fáze.
- **A7 · vysoká pro vydání.** [Checkpoint Údolí](../../Source/FluidJendaLab/Private/Checkpoint.cpp) v1 a Region v2 ukládají rozdílné stavy. [Plugin](../../Plugins/FluidJenda/FluidJenda.uplugin) má dva runtime moduly, `CanContainContent=false`. Scéna a materiály jsou v hostiteli. Přenos samotné složky pluginu nepřenese dnešní vzhled ani ovládání.

## 5. Opakování

Z kořene projektu v terminálu s CMake z Visual Studia 2026. CPU měřit až po skončení CTest, bez běžící hry. Při jiné instalaci změnit generátor a cestu k enginu.

```powershell
cmake -S . -B build/audit3d -G "Visual Studio 18 2026" -A x64
cmake --build build/audit3d --config Release --parallel 8
ctest --test-dir build/audit3d -C Release -j 6 --output-on-failure --output-junit report.xml
cmake --build build/audit3d --config Release --target Audit3D CpuBaseline
& ./build/audit3d/Release/CpuBaseline.exe > build/audit3d/baseline.csv
& ./build/audit3d/Release/Audit3D.exe > build/audit3d/audit.csv 2> build/audit3d/probes.txt
./Tools/Start-FluidJenda.ps1 -UnrealRoot "$env:USERPROFILE\Epic Games\UE_5.9"
```

`Audit3D` je volitelný cíl bez vlivu na běžnou sadu CTest. Po opravách převést sondy na očekávané chování v testech, ponechat původní záznamy pro porovnání. V [plánu](../Plan-3D.md) se A1–A3 řeší před rozšířením fyziky.
