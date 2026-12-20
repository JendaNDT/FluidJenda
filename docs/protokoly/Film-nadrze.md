# Nádrž po v69 · Porovnání hry a filmu

[Interaktivní graf](Nadrz-srovnani.html) · [Data všech šesti běhů](Nadrz-srovnani.csv) · [Ovládání filmu](../Nadrz-v69.md#film-bez-přepočtu-fyziky) · [Plán obou režimů](../Plan-3D.md#dva-rezimy)

**Jemnější síť zachytila spojení proudu s tůní o 20 ms dřív.** Za první sekundu proteklo stavidlem o 6,89 l méně (1,72 %). Objem vody v celé nádrži zůstal v obou případech 891 l. Největší rozdíl hladin nastal při průchodu vlny dolní měrkou. V čase 0,74 s vyšla ve hře výška 247,28 mm a ve filmu 358,85 mm. Rozdíl 111,57 mm je důvod dál ověřovat průchod vlny.

| Veličina | Hra | Film v2 |
|---|---:|---:|
| Síť a hrana buňky | 40 × 12 × 20, 75 mm | 80 × 24 × 40, 37,5 mm |
| Počet buněk | 9 600 | 76 800 |
| Nejdelší podkrok v prvním běhu do 1 s | 10 ms | 5 ms |
| První spojení s tůní | 0,35 s | 0,33 s |
| Největší průtok za 10 ms | 490,00 l/s v 0,31 s | 477,57 l/s v 0,29 s |
| Proteklý objem do 0,50 s | 201,47 l | 197,11 l |
| Proteklý objem do 1,00 s | 401,17 l | 394,28 l |
| Horní hladina v 1,00 s | 865,64 mm | 872,79 mm |
| Dolní hladina v 1,00 s | 373,76 mm | 420,21 mm |
| Největší absolutní odchylka od 0,891 m³ | 1,51 × 10⁻¹³ m³ nebo méně | 2,25 × 10⁻¹² m³ nebo méně |
| Přijaté podkroky za 1 s | 281 | 1 319 |
| Čas výpočtu první sekundy | 0,94 s | 61,98 s |

Čas výpočtu je součet dob volání `Step` (posun fyziky) na procesoru AMD Ryzen 9 9950X3D, Windows, sestavení Release. Každý profil běžel jednou samostatně a jednou souběžně s kontrolními běhy. Výstupní fyzikální údaje se shodovaly ve všech 101 řádcích obou opakování. V tabulce uvádíme samostatné běhy bez vykreslování a ukládání filmu. U filmu připadlo na posledních 0,20 s simulace přes 43 s výpočtu. Jen mezi časy 0,81 a 0,82 s bylo potřeba 135 podkroků. [Rozbor zpomalení](Vlna-nadrze.md) ukázal opakované vyčerpání limitu pro vyrovnání přítoků do plných buněk a omezení kroku rychlostí.

## Jak měříme

Oba režimy mají stejné rozměry, polohu překážky a stavidlo otevřené o 30 cm na začátku prvního intervalu. Čas události je 0,01 s. Výstup zaznamenáváme od nuly po 10 ms. Řešič podle stability podkrok dále zkracuje. Rozměry měrek jsou v metrech od levé stěny nádrže.

- **Dopad** je první zaznamenaný stav, ve kterém vede od otvoru až ke dnu tůně souvislá cesta kapaliny. Sousední buňky musí sdílet průchozí stěnu a být alespoň z poloviny zaplněné. Jde o čas s rozlišením 10 ms. První dotek jednotlivé kapky může nastat dřív.
- **Čistý průtok stavidlem** je úbytek objemu vlevo od stavidla dělený dobou intervalu. Horní část nemá jiný přítok ani odtok. Zpětný tok hodnotu snižuje.
- **Hladiny** jsou průměry přes celou šířku nádrže v pásech 0,375–0,525 m a 2,550–2,700 m. Od místního dna sčítáme výšku buněk váženou podílem vody po první buňku s podílem menším než 10⁻⁶. Přičítáme výšku místního dna nad dnem tůně. Oddělený proud nad vzduchem se do hladiny nezapočítá.

## Citlivost na síť a časový krok

Pro oddělení vlivu sítě od nastaveného limitu podkroku jsme zopakovali prvních 0,50 s se stejnou horní mezí 2,5 ms. Skutečné podkroky se mohou lišit.

| Hrana buňky | Dopad | Proteklý objem do 0,50 s | Horní hladina v 0,50 s |
|---|---:|---:|---:|
| 75 mm | 0,36 s | 200,178 l | 1 094,043 mm |
| 37,5 mm | 0,33 s | 196,891 l | 1 095,508 mm |
| 25 mm | 0,33 s | 196,119 l | 1 095,501 mm |

Rozdíl proteklého objemu mezi sousedními sítěmi klesl z 3,288 l na 0,771 l. Při snížení meze podkroku filmu z 5 na 2,5 ms zůstal dopad v 0,33 s a za sekundu proteklo o 0,213 l méně. Dolní měrka se za celou sekundu lišila nejvýše o 5,27 mm. Pro kontrolu při stejné mezi 5 ms na obou sítích vyšel v čase 0,74 s rozdíl dolních hladin 119,96 mm. Velký rozdíl tedy přetrvává i po sjednocení limitu.

Výsledky kolem dopadu se při zjemnění sbližují. Původní běh na síti 25 mm končil v 0,50 s. [Navazující kontrola vlny](Vlna-nadrze.md) zachytila i vrchol u dolní měrky. K ověření proti skutečné nádrži by bylo potřeba nezávislé měření.

Původní přenos vody se na síti 37,5 mm zastavil v kroku 43 při výpočtu velmi tenkého řezu. [Výpočet objemu](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Advection.cpp) nyní při výsledku mimo geometricky platný rozsah znovu vyhodnotí rozdíl třetích mocnin v rozvinutém tvaru. Meze objemu a přesnosti zůstaly zachované.

## Co prošlo

| Zkouška | Výsledek |
|---|---|
| Přenosné jádro v sestavení Release na Windows | Všech 41 testů objemu, přenosu a tlakové projekce prošlo včetně dopadu na jemné síti a nezávislosti tlakových odečtů na četnosti výstupu. |
| [TankFilmTests](../../Tests/Core/TankFilmTests.cpp) | Záznam ukončený po 31 krocích. Zpětné čtení všech 32 stavů a přehrávání s virtuálním časováním 30, 60 a 120 snímků za sekundu. Přesná shoda podílu vody, geometrie, tlaku, stavu vzduchu a rychlostí na stěnách buněk s původními snímky. Jedno otevření stavidla za průchod. |
| Slučitelnost a odmítnutí chyb | Přehrávač načetl i dvousnímkový film v1 vytvořený testem. Změněný bajt, zaměněný snímek, poškozený začátek, záměna verze, zkrácená patička i posun mimo rozsah ponechaly poslední načtený stav. Simulované selhání zápisu nevytvořilo čitelný film. |
| Unreal Engine 5.9, Win64 Development | Sestavení, základní zkouška `FluidJendaSmoke` a [zkouška filmu](../../Source/FluidJendaLab/Private/TankSmoke.cpp) `TankFilmCheck` prošly. |
| Dvě kamery v anglickém prostředí hry | Zápis 0,40 s na disk a čtení stejného souboru z obou pohledů do času 0,30 s. Čelní kamera s časováním 30 snímků za sekundu, horní se 120. Ověřený čas, poloha stavidla, událost otevření a nečinný živý výpočet. Na obou záběrech při 1 440 × 900 je české ovládání a 891 l. Čelně je vidět vzduch pod proudem. |

Zapisovač při každém kroku kontroluje čas, události a absolutní odchylku objemu od výchozí hodnoty do 10⁻⁹ m³. Přehrávač načítá vybraný stav přímo z jeho pozice v souboru. Při souvislém běhu předá události za interval od minulého zobrazeného stavu, při ručním posunu jen událost cílového kroku.

## Opakování

V kořeni projektu s dostupnými příkazy CMake pro sestavení a CTest pro testování spusť v PowerShellu následující příkazy.

```powershell
cmake -S . -B build/tankfilm -DBUILD_TESTING=ON
cmake --build build/tankfilm --config Release --target TankComparison TankFilmTests TankTests VolumeTests VolumeLab TransportTests SurfaceLab ProjectionTests ProjectionLab
ctest --test-dir build/tankfilm -C Release -R 'FluidJenda\.(Volume|Transport|Projection)\.' --output-on-failure
```

[TankComparison](../../Lab/Volume3D/TankComparison.cpp) bere násobek rozlišení, mez podkroku v ms (0 pro automatiku hry) a počet výstupních kroků. Výsledek vypíše jako CSV, tedy tabulku s hodnotami oddělenými čárkami. Ve společném souboru rozlišíš běhy podle sloupců `dx_mm` a `limit_ms`, hrany buňky a nejdelšího možného podkroku v intervalu. Sloupec `dopad` je od prvního spojení s tůní roven jedné. Časy kontrolních běhů vznikly při souběhu několika výpočtů.

```powershell
$pokus = './build/tankfilm/Release/TankComparison.exe'
& $pokus 1 0 100
& $pokus 2 5 100
& $pokus 1 5 100
& $pokus 1 2.5 100
& $pokus 2 2.5 100
& $pokus 3 2.5 50
```

Po [sestavení v Unrealu](../../START.md) použij proměnnou `$ue` se složkou enginu. Volba `-TankFilmCheck` spustí samostatnou kontrolu a po jejím dokončení hru ukončí. Volba `-RenderOffscreen` vykresluje bez viditelného okna. Výsledek v protokolu má být `TankFilmCheck PASS`. Zkontroluj nové obrazy `Celne.png`, `Shora.png` a po návratu do živého režimu také `Hra.png` ve složce `Saved/Automation/Tank69`. Zkouška svůj dočasný film po sobě odstraní.

```powershell
& "$ue\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" (Resolve-Path FluidJendaLab.uproject).Path /Game/Tank69/Tank69 -game -TankFilmCheck -RenderOffscreen -windowed -ResX=1440 -ResY=900 -NoLiveCoding -NoSound -Unattended -NoSplash -culture=en
```

## Co zůstává otevřené

Časování kamer je zadané testem. Skutečná plynulost hry, odezva, minutový film a chování v distribuovaném balíčku se zde neměřily. Úplné přejímky D07 a D10 zůstávají otevřené.
