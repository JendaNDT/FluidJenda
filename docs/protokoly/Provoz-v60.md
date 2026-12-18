# v60 · Obnova, dotazy a výkon samostatného jádra

[Report pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v60/Provoz.html) · [Data, stavy a kontrolní snímky](https://github.com/JendaNDT/FluidJenda/releases/download/v60/Provoz-data.zip) · [Opakování pokusů](../../Lab/Operations/README.md) · [První sestavení UE5](../Start-UE5-v60.md)

**Po načtení se všech devět dvojic oblastí vyvíjelo dalších 60 s shodně se souvislým během při stejném nastavení.** Platí to pro dvě laboratorní nádrže se společnými hodinami. Údolí používá vlastní původní ukládání a v rozhodování o průjezdu dál vychází ze základní hladiny.

## Jak odebírat vodu v jednom místě a čase

[WaterView](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/WaterView.h) odkazuje na jedinou oblast po dobu dotazu. Během dávky se zdroj nesmí měnit. `ProbeWaterBatch` připraví kontrolu vazby vln jednou a vrátí výsledky ve vstupním pořadí. Všechny délky a rychlosti v jádře používají metry a sekundy. Adaptér v [FluidJendaSubsystem](../../Plugins/FluidJenda/Source/FluidJendaRuntime/Public/FluidJendaSubsystem.h) převádí na centimetry a cm/s. Hustota zůstává v kg/m³, dynamická viskozita v Pa·s a přetlak v Pa.

| Stav | Význam pro hru |
|---|---|
| Invalid | Vadné údaje, budoucí stav simulace nebo chybějící požadovaná vazba vln na mokrém místě |
| Outside | Bod mimo oblast, jiná vrstva nebo pevná buňka |
| Stale | Platná poloha, příliš starý stav |
| Dry | Suchá buňka s údaji o dně, bez hladiny |
| Wet | Dostupná hladina, další složky podle příznaků |

`Base` bere základní hladinu. `WithWaves` v mokrém bodě přičte výchylku a dopočte normálu ze sklonu vln. Základ v každé buňce je lokálně vodorovný. Svislá rychlost popisuje změnu výchylky v pevném místě. Vodorovná rychlost je průměr přes hloubku. Nádrž těles tento proud neposkytuje. Přetlak u dna je hydrostatický odhad ρgh pro vybranou hloubku. Hra musí kontrolovat stav a dostupnost údajů. Požadavek na vlny na nekompatibilním mokrém poli skončí chybou.

Kontrolní bod vrstvy 3 má dno ve výšce 7 m, základ 7,12 m, výchylku 0,75 mm a rychlost vlny 15 mm/s. Základní tlak je 1 177,2 Pa. Původní `SampleWater` zůstává dostupný. Nové uzly `SampleWaterDetailed` a `SampleWaterBatch` a kontrola při spuštění UE jsou ve zdrojovém projektu.

## Uložený stav a obnova

[Region](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/Region.h) vlastní buď mřížku Flow s volitelnými vlnami a svislými dávkami, nebo nádrž BodyTank z v59. Druhá cesta podporuje vedená tělesa. Volně rotující objekty Chaos, libovolné herní skripty a více vzájemně propojených světů zde vlastní serializaci nemají. Pro pokračování musí hostitel přivést stejné budoucí vstupy, například povel k uvolnění lodi.

Soubor `.fjrg` má hlavičku FJRG verze 2 a samostatné verzované bloky s délkami. Ukládají se identita mapy a oblasti, počátek, vrstva, čas, revize, nastavení detailu, stav generátoru, pole, materiál, zdroje, okraje, výška a rychlost jednotlivých módů, aktivní částice nebo stav nádrže, čekající přenosy a poslední potvrzená dávka událostí. Po změně mapy či pravidel okraje musí autor změnit identifikátor mapy. Potvrzené události jsou historie. Hra zpracuje jen nové události daného kroku.

[RegionCodec](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/RegionCodec.cpp) čte nejvýše 96 MiB, 1 048 576 buněk a 100 000 aktivních a čekajících částic dohromady. Ověří kontrolní součet FNV-1a, verze a velikosti, identitu mapy, konečné hodnoty, časovou návaznost, nastavení a pořadí ID. FNV-1a slouží k zachycení náhodného poškození. Až po úspěšné kontrole dočasné oblasti vymění dosavadní stav. Údolí dál čte a zapisuje svůj formát 1. Soubory těchto dvou formátů se nezaměňují.

### Zkouška přerušení

První nádrž má 0,90 × 0,60 m, hloubku 0,12 m, mřížku 30 × 20 a 24 × 16 módů včetně nulového. Dvě dávky po 1 ml jsou předem zaúčtované. Celkem je v oblasti 64,802 l. První dávka začíná ve výšce 0,3248 m nad dnem, druhá v čase 1 s ve výšce 0,1748 m. Dopadnou v krocích 121 a 661. Ve druhé nádrži se sleduje svislá poloha bedny a vodorovná poloha trupu. Tah lodi končí v čase 0,6 s.

| Uložení | Krok při 600 Hz | Čas | Nové dopady po načtení | Rozdíl výšky a polohy po dobu 60 s |
|---|---:|---:|---|---:|
| Před dopadem | 96 | 0,1600 s | 1 a 2 | 0 mm |
| Při šíření | 150 | 0,2500 s | 2 | 0 mm |
| Před signálem u stěny | 361 | 0,6017 s | 2 | 0 mm |

Třetí uložení je jeden krok před prvním dosažením absolutní výchylky 10 µm u levé stěny. Jde o měřitelný práh pro tento pokus. V každém případě se načítají soubory obou oblastí z disku. Po dalších 36 000 krocích byly konečné soubory shodné po bajtech. Při vzorkování 60× za sekundu a na hranicích záznamů byla nulová i odchylka rychlostí, energií a objemu. Pořadí událostí odpovídalo referenci.

### Citlivost výpočtu

V každém řádku se porovnávají dva **nepřerušené** běhy v 3 601 stejných časech od 0 do 60 s. Uvádíme největší absolutní rozdíl vůči základnímu nastavení.

| Změna | Měrka | U stěny | Výška bedny | Poloha lodi |
|---|---:|---:|---:|---:|
| Krok 1/1 200 s | 0,00073 mm | 0,00121 mm | 0,00228 mm | 0,00032 mm |
| 60 × 40 buněk a 48 × 32 módů při 600 Hz | 0,21588 mm | 0,23860 mm | 0,00147 mm | 0,00018 mm |

Při půlení kroku nastal druhý dopad o 0,833 ms dříve. Jemnější rozlišení posunulo první překročení prahu u stěny z kroku 362 na 256. Výška drobných vln a čas dosažení malého prahu tedy závisejí na rozlišení. Mez 0,1 mm pro **obnovu při stejném nastavení** splnilo všech devět pokusů. Při změně rozlišení nelze stejnou přesnost předpokládat. Pro porovnání s UE je potřeba použít stejnou síť, stejné módy a shodný čas.

## Úrovně detailu a předání částice

Vzdálená prezentace odebírá čtvrtinu výšek a spouští efekty každý čtvrtý krok. Samotné přepínání prezentace zachovalo polohy těles a energii. Samostatně lze povolit omezení fyzikálních módů ve vhodné nádrži. Při vzdálení na 40 m se detail sníží, po návratu na 30 m se obnoví. V pásmu mezi mezemi platí předchozí volba. Dlouhé vlny se zachovají a energie vyřazených módů se eviduje. Ztracenou krátkou vlnu nelze při návratu rekonstruovat.

Sto změn detailu a převodů po blocích 2 × 2 zachovalo objem a sledovanou bilanci energie. Převod mřížky zachovává plošné průměry hloubky a složek toku. Podporuje rovnou uzavřenou oblast bez překážek a vnějších zdrojů. Práh nebo pevná buňka změnu zablokují. Změnu počtu módů u nádrže s vazbou na tělesa jádro odmítne. Přenos částice do kompatibilní oblasti se stejnou mapou a časem nejprve ověří přijetí. Cíl má vlastní posloupnost ID. Po úspěchu částice zmizí ze zdroje a opakovaný přenos stejného zdrojového ID selže. Test obnovy během cesty potvrdil jediný dopad.

## Výkon CPU

Jednovláknový nástroj CpuBaseline běžel na sdíleném Linuxu x86-64, AMD EPYC 9V74, limit prostředí 2 CPU a 8 GiB, GCC 14.2, Release. Současně probíhaly další sestavovací a kontrolní úlohy. Záznam obsahuje i zdržení při plánování vláken. Časy jsou měřené monotónními hodinami. Nelze z nich předpovědět FPS na cílovém počítači.

Každému ze tří opakování v každém režimu předcházelo 120 zahřívacích snímků. Následuje 7 200 snímků s cílovou periodou 1/60 s, celkem 120 s na běh. Program odděluje čekání od práce. Prázdný běh zachovává měření času a řízení tempa. Plné běhy přidávají na snímek deset kroků nádrže se 383 nenulovými módy, bednou a trupem, deset kroků samostatného pohybujícího se bloku 64 částic, dávku 32 dotazů, kopii dat a jednou za sekundu serializaci nádrže do paměti. Druhý režim navíc počítá a kopíruje 96 × 64 výšek. Částice se s nádrží v tomto měření neovlivňují.

**Čas práce v milisekundách bez čekání** včetně pravidelné serializace. Poslední sloupec počítá překročení 1/60 s.

| Režim | Běh | Medián | P95 | P99 | Maximum | Nad 16,67 ms |
|---|---:|---:|---:|---:|---:|---:|
| Fyzika a dotazy | 1 | 0,8857 | 1,3514 | 2,1976 | 29,9515 | 1 |
| Fyzika a dotazy | 2 | 0,9325 | 1,3754 | 2,8993 | 102,8073 | 1 |
| Fyzika a dotazy | 3 | 0,8930 | 1,3715 | 2,7579 | 17,1713 | 1 |
| Navíc síť hladiny | 1 | 0,9690 | 1,3391 | 2,1526 | 14,4280 | 0 |
| Navíc síť hladiny | 2 | 1,0266 | 1,8639 | 3,6654 | 26,4652 | 1 |
| Navíc síť hladiny | 3 | 0,9815 | 1,5471 | 3,3220 | 31,0074 | 3 |

Z 43 200 snímků s vodou přesáhlo sedm čas 16,67 ms. V prvním běhu se sítí byl medián fyziky 0,6511 ms, dávky dotazů 0,2136 ms a přípravy výšek 0,0756 ms. Medián počtu běžných alokací C++ byl 22 bez sítě a 24 se sítí. Serializovaná nádrž měla 6 662 B. Časy ukládání jsou vyhodnocené ze 120 skutečných uložení v každém aktivním běhu. Ve snímcích bez uložení byla režie dvojího čtení hodin ve sloupci save_ms vynulována, celková práce zůstala beze změny. Tuto filtraci již provádí přímo vydaný nástroj.

[Report](https://github.com/JendaNDT/FluidJenda/releases/download/v60/Provoz.html) a soubory frames.csv a profile.csv uvádějí všech devět běhů včetně prázdné smyčky, kopírování, čekání, maximální paměti a poměru simulačního a skutečného času. Špička procesu platí od jeho spuštění. Počítadlo alokací sleduje běžné operace new a delete v jednom vlákně. Nezachytí všechnu paměť knihoven, zvlášť zarovnané alokace ani grafickou paměť.

Samostatný test `RegionLifecycle` jednou za sekundu založí Údolí, posune stav, uloží ho, znovu načte, ověří shodu dat, pokračuje o krok a obě instance uvolní. Porovnává počet živých alokací po každém úklidu s výchozím počtem po zahřátí. Výsledek půlhodinové zkoušky je v souboru `data/lifecycle.csv` v archivu vydání. Úspěšný běh končí po 1 800 cyklech s nulovým rozdílem a při zjištění nárůstu se zastaví. Tato zkouška se týká samostatného Údolí ve formátu 1. Sledování životnosti objektů enginu je samostatný krok.

## Kontroly a rozsah platnosti

- **[GitHub Actions](https://github.com/JendaNDT/FluidJenda/actions/runs/50375992872)** ověřily samostatné jádro na Windows x64 s MSVC a Linuxu s GCC. V57 měla 177 testů. Přibyly 4 pro dopady, 8 pro tělesa a 8 pro provoz. Výsledných 197 názvů hlídá [seznam testů](../../Tests/CoreTests.txt). Osm testů Region prošlo i v lokální konfiguraci s AddressSanitizer a UndefinedBehaviorSanitizer.
- **[Porovnání platforem](https://github.com/JendaNDT/FluidJenda/actions/runs/50375992872/job/155417456701)** zahrnulo 3 641 společných časů. Největší rozdíl na měrce byl 8,89 × 10⁻¹⁶ m po zaokrouhlení nahoru. Oba dopady nastaly ve stejných krocích. Při přímém načtení šesti stavů z Windows do linuxového výpočtu a pokračování po 60 s byla největší odchylka polohy těles 1,67 × 10⁻¹⁶ m a objemu 0 m³.
- **T09, T13, T19.** Údolí se po 60 s od načtení shoduje po bajtech. Při 30, 60 a 120 snímcích za sekundu přidá zdroj mezi 0,37 a 0,83 s právě 0,46 m³ i po obnově v 0,50 s.
- **T14, T20.** V samostatném jádře se nemění měrky ani tělesa při změně vizuálního detailu. Šikmá zeď blokuje tok i vzorkování v pevné buňce. Kontrola používá body 1 mm od hrany. Zbývá ověřit vykreslenou geometrii a shodu měrek s vrcholy do 1 mm v UE.
- **B1 až B5.** Objem včetně přenosů je kontrolován po každém kroku. [Zkoušky dopadu](Dopad-v58.md) a [těles](Telesa-v59.md) dále kontrolují impulz, práci a energii v příslušných modelech. Obnova kontroluje stejný vývoj, posloupnost událostí a odmítnutí poškozených dat. Neprokazuje obecnou vazbu všech modelů do jediného světa.
- **T15 a E06.** Zatím chybí macOS, GPU, Unreal Header Tool, Blueprinty, úplný obraz a profilace na cílovém PC. V kódu jsou připravené značky pro Unreal Insights. Ověřit 60 FPS, samostatný čas fyziky, obsluhu vody na CPU a vykreslení na GPU. O přenosu výpočtu na GPU rozhodnout po měření.

[Plán dalších kroků](../Plan-v58-v64.md#v60) · [Kód pokusů](../../Lab/Operations) · [Testy dotazů, přenosů a poškození souborů](../../Tests/Core/RegionTests.cpp)
