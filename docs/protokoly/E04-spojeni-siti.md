# E04 · Obousměrné propojení sítí v Údolí

**První úspěšný odjezd nízkého vozu po průrvě vyšel v 59,0 s.** V celém Údolí na 25 cm vyšel v 57,6 s. Změnilo se 14 z 61 jízd. Voda se přes rozhraní vrací i proti proudu a celkový objem sedí. Samotné zachování objemu ale nezaručuje stejnou hloubku pod koly.

V laboratoři otevři **Porovnat sítě → Údolí → Profily → Spojení** nebo přidej k adrese `#spojeni`. V části **Průjezdy** porovnej odjezdy v 58,9 a 59,0 s. V **Hloubkách** nastav 61,1 s a přepni z **Celé údolí** na **Od hráze**. Posuvník času mění stav vody, posuvník odjezdu vybírá celou dvanáctisekundovou jízdu. Telefon zobrazuje uložené výsledky výpočtu v C++. Živá scéna si ponechává původní síť a pravidla jízdy.

## Co se na rozhraní počítá

Hráz leží na x = 36 m. O čtyři metry dál na x = 40 m se stýkají dvě sítě po celé šířce údolí 64 m. Vlevo je 160 × 256 buněk po 25 cm. Vpravo je 704 × 512 buněk po 12,5 cm. Čtyři jemné buňky dědí výšku dna jedné původní buňky. Průrva se otevírá první čtyři sekundy stejně jako v Údolí.

- [Flow::StepCoupled](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Flow.cpp) určí jeden časový krok z rychlostí v obou sítích, menší buňky a nejbližší změny zdrojů. Podporuje pevné svislé rozhraní v poměru 1 : 1 nebo 2 : 1 s jemnější sítí vpravo.
- Na každé jemné hraně použije stejný výpočet jako uvnitř sítě. Přenos vody a příčné hybnosti dostane každá strana s opačným znaménkem. Na hrubé straně se příspěvky váží délkou hrany. Tlaková korekce podle dna se počítá pro každou stranu zvlášť. Na uzavřené části působí tlak stěny.
- Obě sítě potvrdí krok společně. Při záporné hloubce krok obě zkrátí a zkusí znovu. Při selhání zůstává stav vody, čas i poslední potvrzený přenos původní. Vnitřní přenos nevstupuje do vnějších zdrojů a ztrát.
- [Testy jádra](../../Tests/Core/CoupledTests.cpp) zahrnují klidnou hladinu nad nerovným dnem, protisměrné proudy v sousedních buňkách, překážku na části hrany, zkrácení kroku i selhání při výpočtu druhé sítě.

## Bilance po 72 sekundách

| Veličina v celém Údolí | Objem |
|---|---:|
| Počáteční zásoba | 2 408,089 m³ |
| Přes rozhraní po proudu | 1 844,442 m³ |
| Přes rozhraní proti proudu | 1,334 m³ |
| Čistý přenos do dolní části | 1 843,109 m³ |
| Zůstalo v nádrži a horním úseku | 564,980 m³ |
| Zůstalo v dolním úseku | 488,737 m³ |
| Odteklo z mapy | 1 354,371 m³ |

Přes hráz prošlo čistých 1 867,277 m³. Z toho zůstalo 24,169 m³ mezi hrází a rozhraním. Tato voda je součástí horní zásoby. Ve 17 874 z 19 240 kroků tekl na různých místech rozhraní alespoň malý objem oběma směry současně. Směry proto sčítáme zvlášť před výpočtem čistého přenosu.

Ze záznamu každého přijatého kroku se znovu sečtou oba směry. Při každém ze 721 odečtů po 0,1 s se kontrolují tři vztahy. Horní zásoba a čistý přenos dohromady odpovídají počáteční zásobě. Dolní zásoba a odtok odpovídají čistému přenosu. Obě zásoby a odtok dávají počáteční objem. Největší odchylka těchto kontrol v hlavním běhu byla 4,58 × 10⁻¹⁰ m³. Kontroly používají nezaokrouhlené hodnoty a navíc sledují zásobu v každém z 88 metrových úseků pod rozhraním.

## Jak odlišit vliv rozhraní a přítoku

1. **Celé údolí** zahrnuje nádrž i hráz. Jemnější dolní síť v běhu `mixed` určila rozvrh kroků. Kontrola `control` používá stejný rozvrh a 25 cm na obou stranách. Ve všech 721 odečtech se kontrola přesně shodovala s nerozděleným Údolím na 25 cm v hloubce i obou složkách průtoku v každé buňce.
2. **Od hráze** začíná suchým čtyřmetrovým úsekem na 25 cm. Přes hráz přichází původní zaznamenaný průtok i hybnost. Zpětná vazba sahá až k hrázi. Kontrola `cut-control` zopakovala na 25 cm všechny vzorky pod koly z [pokusu s pomocnými buňkami](E04-pomocne-bunky.md) beze změny. Výpočet `replay` zachoval všech 37 095 časových intervalů původního jemného běhu `ghost`. Kvůli stabilitě je dále rozdělil na 43 546 kroků. Nejdelší dodatečný zbytek byl 1,322 µs. Při srovnání s jednosměrným záznamem se tedy mírně liší i časové dělení.

Rozdíl hloubky v pravé stopě v čase 61,1 s vůči odpovídající kontrole na 25 cm je v milimetrech. Kladné číslo znamená hlubší vodu.

| Vzdálenost od hráze | Celé údolí | Od hráze s propojením | Od hráze s původním záznamem |
|---|---:|---:|---:|
| 4 m · rozhraní | +8,83 | +2,68 | +3,04 |
| 5 m | +6,51 | +0,53 | +4,26 |
| 54 m · zatáčka | +39,15 | +41,27 | +38,70 |
| 65 m · most | +9,03 | +8,82 | +5,25 |

Při shodném přítoku přes hráz se odchylka v prvních dvou profilech zmenšila. U mostu se zvětšila. V celém Údolí klesla hloubka na pevné měrce u mostu pod 85 cm od dna v 61,1 s na 25 cm a v 62,6 s s propojením. Měrka pokrývá plochu 25 × 25 cm od x = 101 m a y = 23,25 m. Čas poklesu na místě se liší od okamžiku odjezdu vozu.

## Odjezdy od 54,0 do 60,0 s

Každou desetinu sekundy vyjíždí nízký vůz po objížďce. Při rychlosti 4 m/s ujede za 12 s celkem 48 m. U každého kola se v 4 801 polohách vyhodnocuje stejná plocha 25 × 25 cm i za místem případného zastavení. Od průměrné hloubky se odečte 65 cm mostovky. Od 20 cm vody na mostovce včetně jízda neprojde.

| Interval měření | První průjezd na 25 cm | Propojení v celém Údolí i od hráze | Jednosměrný záznam od hráze |
|---|---:|---:|---:|
| 2,5 ms · 1 cm | 57,6 s | 59,0 s | 58,5 s |
| 5 ms · 2 cm | 57,6 s | 59,0 s | 58,5 s |
| 10 ms · 4 cm | 57,6 s | 59,0 s | 58,4 s |

Při všech třech intervalech dopadly obě propojené varianty shodně ve všech 61 jízdách. Oproti síti 25 cm zastavily navíc při odjezdech od 57,6 do 58,9 s včetně. Při nejhustším měření v celém Údolí bylo maximum v 58,9 s **20,0625 cm** a v 59,0 s **19,9970 cm**. V druhém případě rozhodla rezerva pouhých **0,030 mm** pod pravým předním kolem po ujetí 14,05 m. Jde o výsledek herního pravidla. Tak malá rezerva nepředstavuje prokázanou přesnost modelu.

## Data a zopakování

V repozitáři jsou [bilance](../../Tests/Reference/CoupledBalance.csv), [časové řady](../../Tests/Reference/CoupledGauge.csv), [odchylky v časech 54–65 s](../../Tests/Reference/CoupledWindow.csv), [maxima pod koly](../../Tests/Reference/CoupledPeaks.csv) a [porovnání jízd](../../Tests/Reference/CoupledSummary.csv). Plný ZIP navíc obsahuje jednotlivé kroky, přenosy, profily a měření kol v `Mereni/vlna/coupled` a podklady dřívějších pokusů. Po rozbalení lze z kořene projektu ověřit všech pět tabulek pomocí Pythonu 3.

```sh
python3 Tests/Reference/CompareCoupled.py Mereni/vlna --out build/report --check
```

Pro sestavení stačí CMake, C++17 a Python 3. První tři příkazy spustí krátké testy. Poslední přepočítá i předchozí pokusy s vlnou a může trvat desítky minut.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target CoupledTests
ctest --test-dir build/core -C Release -R FluidJenda.Coupled --output-on-failure
cmake --build build/core --config Release --target CheckCoupled
```

## Další krok

Posunout rozhraní ze 4 na 48 m za hrází, tedy na x = 84 m, šest metrů před zatáčku. Při stejném dně a průrvě porovnat s dnešním výpočtem bilanci, hloubky v zatáčce a u mostu, všech 61 jízd a dobu výpočtu. Počet buněk klesne ze 401 408 na 266 240. Skutečné zrychlení je potřeba změřit.
