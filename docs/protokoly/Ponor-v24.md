# Ponor a vztlak · v24

[Ukázka pro prohlížeč](https://github.com/JendaNDT/FluidJenda/releases/download/v24/Ponor.html) · [Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v24/Ponor.mp4) · [Zdrojový kód a sestavení](../../Lab/Immersion/README.md)

Kolik vody nabere nádoba, když její okraj zastavíš přesně ve výšce původní hladiny? V základním pokusu vychází **972,1 ml**. Nádoba při ponoření vytlačí část okolní vody a střední hladina vystoupá až o **18,13 mm**. První voda přeteče přes okraj v čase 1,347 s. V nejnižší poloze v čase 1,70 s je uvnitř 312,1 ml, na konci výdrže v čase 2,30 s už 865,2 ml. Voda přitéká ještě na začátku zvedání.

Všechny hodnoty jsou výsledky simulace. Fyzický pokus, Unreal Engine, Chaos a výkon na skutečném telefonu zatím čekají na ověření.

## Jak pokus zopakovat

Otevři stažený soubor `Ponor.html` v prohlížeči s WebAssembly. Spusť ponor. Posuvníkem pod nádrží nebo klepnutím na graf se můžeš vracet v čase. Modrá šipka ukazuje vztlak. Oranžová udává sílu, kterou na nádobu působí ruka. Kladné znaménko znamená směr vzhůru. Přerušovaná čára vyznačuje původní hladinu. Měrka vlevo ukazuje změnu střední hladiny.

| Poloha okraje | Cesta jedním směrem | Výdrž | Po vytažení | Síla ruky po zastavení |
|---|---:|---:|---:|---:|
| +50 mm | 1,4 s | 0,6 s | 0 ml | 1,77 N |
| 0 mm | 0,8 s | 0,6 s | 862,3 ml | 10,23 N |
| 0 mm | 1,4 s | 0,6 s | 972,1 ml | 11,30 N |
| 0 mm | 2,4 s | 0,6 s | 1 108,0 ml | 12,64 N |
| 0 mm | 1,4 s | 0,2 s | 713,7 ml | 8,77 N |
| 0 mm | 1,4 s | 1,2 s | 1 225,2 ml | 13,78 N |
| −30 mm | 1,4 s | 0,6 s | 1 300,0 ml | 14,52 N |

Změna doby ponoření mění stejně dlouhou cestu dolů i nahoru. Při +50 mm zůstane nádoba prázdná, přesto je potřeba ji v dolní poloze přitlačovat silou zhruba 11,6 N. U plné nádoby je celková hmotnost po vytažení 1,48 kg.

- **Pustit** uvolní nádobu na konci výdrže. Pro 0 mm, 1,4 s a 0,6 s je po dalších šesti sekundách uvnitř 883,5 ml. Síla ruky je nulová a vztlak se ustálí na 10,44 N. Nádoba má volnost ve svislém směru.
- **Vytáhnout** nabídne po zastavení naplněné nádoby tlačítko **Vylít zpět do nádrže**. V základním pokusu bylo v jednom zaznamenaném okamžiku ve vzduchu 314,7 ml. Nakonec se všech 972,1 ml vrátilo a v nádrži je opět 20,48 l. Graf síly končí při předání do 3D. V průběhu vylévání se zobrazují objemy.

## Co počítá jádro

Nádrž má půdorys 32 × 32 cm a počáteční hloubku 20 cm. Vnitřek otevřené nádoby má rozměry 10 × 10 × 13 cm. Stěny a dno mají tloušťku 8 mm. Prázdná nádoba váží 180 g. Hodnoty použité v pokusu jsou ρ = 1 000 kg/m³ a g = 9,81 m/s². Součinitel přepadu 0,62 a součinitel odporu 1,1 jsou odhady bez kalibrace podle fyzického měření.

1. Plošná simulace `Flow` běží na 4 × 4 buňkách s krokem nejvýše 1/600 s. Půdorys nádoby zasahuje čtyři buňky. V každé se určí podíl zakryté plochy `f`. Pro výšku dna nádrže `b`, vnější dno nádoby `z`, její celkovou výšku `H` a objem okolní vody na jednotku plochy `h` je ponořená výška `D = clamp((b + h − z)/(1 − f), 0, H)`. Místní hladina má výšku `b + h + f D`. Změna efektivního dna tak vyvolá vlnu bez přidávání vody do soustavy.
2. Přítok z jedné čtvrtiny obvodu je `Q = (2/3) Cd L √(2g) a^(3/2)`, kde `L` je čtvrtina vnitřního obvodu a `a` kladné převýšení hladiny nad okrajem. Odběr je omezen vodou nad okrajem a zbývající kapacitou. Všem čtyřem přítokům se při dosažení kapacity přidělí stejný poměr. S vodou se odečte odpovídající vodorovná hybnost. Přitékající voda okamžitě přejímá svislou rychlost nádoby.
3. Vztlak je `ρ g V`, kde `V` je ponořený vnější objem. Do tíhy vstupuje hmotnost nádoby i náplně. Síla ruky se určí ze změny jejich společné svislé hybnosti za krok, tíhy, vztlaku a kvadratického odporu. Po puštění se hledá poloha, ve které vychází nulová síla ruky. Při kontaktu se dnem může zatížení převzít podložka.
4. Po vytažení a zastavení se celý obsah jednorázově převede na částice se stejným objemem. Jejich rozteč se přizpůsobí i zlomku mililitru. Při naklánění o 90° za sekundu do 120° počítá pohyb `ParticleLiquid`. `SurfaceExchange` vrací dopadající částice včetně vodorovné hybnosti do buněk nádrže. V průběhu ponoru se kontroluje součet vody v nádrži a nádobě. Po předání se přičítají všechny částice, včetně těch, které jsou právě ve vzduchu.

Křivky přítoku v bočním řezu jsou schematické. Během ponoru model předpokládá svislou nádobu, vodorovnou hladinu uvnitř a nulovou svislou hybnost přítoku před zachycením. Neřeší rozkývání obsahu, zachycený vzduch, převržení ani kompletní přenos sil ve všech osách. Zobrazené částice při vylévání jsou projekcí prostorového výpočtu.

## Nezávislý pokus s celou nádrží ve 3D

Pro porovnání jsme nechali stejnou nádobu projet stejnou dráhou jako v pokusu 10 při −30 mm, 1,4 s a výdrži 0,6 s. Tentokrát byla veškerá voda od začátku tvořena částicemi PBF (Position Based Fluids). Výpočet používal čtyři iterace hustoty, zrcadlení u stěn nádrže a kontaktní podmínku na pohyblivé nádobě. Tabulka počítá pouze částice se středem uvnitř a pod okrajem v čase 4,5 s. Zvlášť jsou částice nad otvorem.

| Rozteč | Částic v nádrži na začátku | Základní krok | Uvnitř | Nad otvorem | Překročení kapacity |
|---|---:|---:|---:|---:|---:|
| 20 mm | 2 560 | 1/240 s | 1 536 ml | 80 ml | +18,15 % |
| 10 mm | 20 480 | 1/480 s | 1 416 ml | 106 ml | +8,92 % |

Celkový objem se zachoval. Kontrola přesunů středů nezachytila průchod skrz stěnu. Přesto vychází uvnitř víc vody, než dovoluje geometrie. Rozdíl ukazuje na problém s lokální hustotou nebo s odhadem objemu podle středů částic u hranic. Se změnou rozteče se měnil i časový krok. Oba vlivy potřebujeme příště vyhodnotit odděleně. Záznam síly na stěnách je odhad z korekcí poloh částic za interval 1/60 s. Není to přímé měření síly ruky.

Nejbližší krok je doplnit hustotní příspěvek pohyblivých stěn, udržet stejný časový krok a zopakovat oba běhy. Porovnáme objem pod okrajem, vodu nad otvorem a klidovou reakci stěn. Potom lze dráhu a sílu ověřit skutečnou nádobou a siloměrem.

## Kontroly a data

- Z 62 testů samostatného projektu prošlo všech 62. Šest testů ponoru prošlo i s kontrolou paměti a nedefinovaného chování. Pokrývají hydrostatiku podle analytického řešení, přepad v jediném rohu, postupné plnění, volné plavání i klesnutí na dno, odmítnutí chybných stavů a návrat vody po vylití.
- V Chromiu bez přístupu k síti prošlo všech 306 kombinací výšky, rychlosti, výdrže a způsobu ukončení ponoru. U 14 případů se konečná náplň, vztlak, síla ruky a poloha okraje shodly s verzí C++ s tolerancí 10⁻⁶ v příslušných jednotkách. Dotykové ovládání bylo ověřeno při šířkách 360, 390 a 1 280 pixelů.
- [Souhrn 14 pokusů](ponor/runs.csv) a [průběhy po 1/60 s](ponor/tank.csv) spojuje číslo `id`. Návrat vody se zde počítal jen u pokusů 6 a 10. Čas prvního přítoku −1 značí suchý okraj. Při vylévání udává `rim_m` výšku osy otáčení. Prázdná pole značí, že se síly a přítok v této fázi nepočítají.
- [Kontrola všech vytažení](ponor/returns.csv) má vlastní číslování a zahrnuje i vylití každé nenulové náplně. Ze 153 nastavení v C++ ponechalo 63 nádobu prázdnou, 40 ji naplnilo částečně a 50 úplně. Ve všech 90 případech s vodou se vrátil celý odebraný objem. Největší odchylka celkové bilance byla pod 5 × 10⁻¹⁷ m³. Sloupce `load_ml` a `returned_ml` uvádějí odebraný a vrácený objem. `max_error_m3` udává největší absolutní odchylku celkové bilance za celý pokus.
- [Částice 20 mm](ponor/pbf-50.csv) a [částice 10 mm](ponor/pbf-100.csv) zachycují nezávislou 3D zkoušku. `in_count` a `out_count` sčítají přechody středů přes okraj v obou směrech.
