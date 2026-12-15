# E04 · Kde začít zjemňovat síť v Údolí

**Posun začátku jemné sítě ze 4 na 48 m za hrází zkrátil výpočet o 37,7 %. Změnil ale výsledek 12 z 61 jízd.** U všech dvanácti nová varianta dovolila průjezd dříve. Zůstává proto volbou pro porovnání. Živá hra používá dosavadní pravidla i rozlišení.

## Vyzkoušení na telefonu

V laboratoři otevři **Porovnat sítě → Údolí → Profily → Spojení** a vyber **Poloha sítě**. Odkaz s koncovkou `#zjemneni` otevře výsledky přímo. Telefon přehrává záznamy z C++.

- **Výkon** ukazuje, jak dlouho oběma výpočtům trvalo stejných 72 sekund děje. Vyber jeden z šesti dvanáctisekundových úseků a porovnej dobu výpočtu při příchodu a při ústupu vlny.
- V **Hloubkách** zkus časy **17,5 s** a **61,1 s**. Hloubky se měří od dna. Vozovka mostu je 65 cm nad ním.
- V **Průjezdech** klepni na **První průjezd při zjemnění od 48 m**. Posuň odjezd o desetinu sekundy zpět a sleduj vodu nad vozovkou.
- **Bilance** vždy rozděluje údolí ve stejném místě, 48 m za hrází. Sloupce 4 m a 48 m označují začátek jemné sítě.

## Způsob měření výkonu

[Oba běhy](../../Tests/Reference/CoupledRuns.cpp) zahrnují nádrž, průrvu od začátku simulace a volný odtok na konci mapy. Při posunu rozhraní z x = 40 na x = 84 m zůstává dno stejné. Čtyři jemné buňky přebírají výšku původní buňky 25 × 25 cm. Hráz leží na x = 36 m, zatáčka na x = 90 m a měrka u mostu na x = 101 m. Posledních 44 m údolí má v obou bězích buňky 12,5 cm.

| Ukazatel | Zjemnění od 4 m | Zjemnění od 48 m |
|---|---:|---:|
| Buňky 25 cm | 40 960 | 86 016 |
| Buňky 12,5 cm | 360 448 | 180 224 |
| Celkem buněk | 401 408 | 266 240 |
| Přijaté kroky | 19 240 | 19 084 |
| Opakované kroky | 0 | 0 |
| Čas výpočtu vody | 189,95 s | 118,28 s |
| Čas výpočtu na sekundu děje | 2,64 s | 1,64 s |

Měření proběhlo v jednom procesu na jednom logickém jádře AMD EPYC 9V74 v Linuxu s GCC 14.2 a optimalizací `-O3`. Každou simulovanou sekundu se prohodilo pořadí obou variant. Hodiny `steady_clock` měřily pouze aktualizaci průrvy a společný krok obou sítí. Zápis souborů, sestavení scény, měření profilů a odečty pod koly jsou mimo měřený čas.

Počet buněk klesl o 33,7 %. Úspora činila 71,67 s a zrychlení 1,61×. Varianta od 48 m byla rychlejší ve všech 72 párech. V jednotlivých dvanáctisekundových úsecích ušetřila 35,0 až 41,8 % času. Jde o jeden párový běh na tomto stroji. Ani rychlejší varianta zatím na jednom jádře nestíhá reálný čas.

Každá varianta volí vlastní stabilní kroky podle proudění. Shodné jsou časy odečtů po desetině sekundy a polohy měrek. Výsledek proto zahrnuje i dopad na velikost časového kroku. Původní běh od 4 m zopakoval všech pět surových souborů [předchozího měření](E04-spojeni-siti.md) po jednotlivých bajtech.

## Kam se voda dostala

Zásobu v původní síti mezi x = 40 a x = 84 m přičteme k horní části. Čistý přenos pro oba případy odečteme ze stejného řezu x = 84 m. Při přímém srovnání toků na různých rozhraních by do rozdílu vstupovala také voda uložená v těchto 44 metrech koryta.

| Objem po 72 s | Od 4 m | Od 48 m |
|---|---:|---:|
| Počáteční zásoba | 2 408,089 m³ | 2 408,089 m³ |
| Zůstalo v nádrži a údolí do řezu | 790,015 m³ | 786,547 m³ |
| Zůstalo pod řezem | 263,702 m³ | 264,809 m³ |
| Odteklo z mapy | 1 354,371 m³ | 1 356,733 m³ |
| Čistý přenos řezem | 1 618,074 m³ | 1 621,542 m³ |

Poslední řádek je součtem dolní zásoby a odtoku. V každém z 721 odečtů kontrolujeme obě strany skutečného rozhraní, součet za celou mapu i bilanci ve společném řezu. Největší odchylka na skutečném rozhraní nebo v celku byla pod 5 × 10⁻¹⁰ m³. Výpočty pracují s nezaokrouhlenými hodnotami.

## Hloubka a průjezdnost

Změna znamená hloubku při zjemnění od 48 m minus hloubku při zjemnění od 4 m. Měříme na stejných plochách 25 × 25 cm na straně pravé stopy.

| Poloha za hrází | Změna v 61,1 s | Největší absolutní rozdíl od 54 do 65 s |
|---|---:|---:|
| 48 m · nový začátek jemné sítě | +2,73 mm | 8,24 mm |
| 49 m | −1,22 mm | 4,82 mm |
| 54 m · zatáčka | −0,43 mm | 11,53 mm |
| 65 m · most | −7,69 mm | 8,19 mm |

Největší rozdíl za celých 72 s u mostu nastal při příchodu vlny v 17,5 s. Při původním rozložení bylo od dna 20,74 cm vody, při novém 7,53 cm. Obě hladiny ležely pod mostovkou. Při ústupu vlny klesla hloubka pod 85 cm od dna v 62,6 s a 61,3 s. Tyto časy patří pevné měrce. Vůz k ní musí nejprve dojet.

Nízký vůz vyjíždí po objížďce od 54,0 do 60,0 s po desetinách sekundy. Rychlost je 4 m/s, délka trasy 48 m a hranice pro zastavení 20 cm vody na vozovce včetně. Při nejhustším odečtu sledujeme 4 801 poloh všech čtyř kol i za místem případného zastavení.

| Interval odečtu | První průjezd od 4 m | První průjezd od 48 m | Rozdílné odjezdy |
|---|---:|---:|---:|
| 2,5 ms · 1 cm | 59,0 s | 57,8 s | 57,8–58,9 s |
| 5 ms · 2 cm | 59,0 s | 57,8 s | 57,8–58,9 s |
| 10 ms · 4 cm | 59,0 s | 57,8 s | 57,8–58,9 s |

Při odjezdu v 57,8 s bylo nejvyšší ponoření pravého předního kola po ujetí 14,05 m. Původní výpočet dal 20,7572 cm, nový 19,9792 cm. Rezerva nového výpočtu je jen 0,208 mm. O desetinu sekundy dříve bylo maximum 20,0485 cm. Z výsledku nelze určit, která varianta je fyzikálně přesnější.

## Zopakování

[Časy po sekundách](../../Tests/Reference/PlacementTiming.csv) · [Bilance na rozhraních](../../Tests/Reference/PlacementBalance.csv) · [Společný řez a měrky](../../Tests/Reference/PlacementGauge.csv) · [Rozdíly hloubek](../../Tests/Reference/PlacementWindow.csv) · [Maxima pod koly](../../Tests/Reference/PlacementPeaks.csv) · [Výsledky jízd](../../Tests/Reference/PlacementSummary.csv)

V plném ZIPu jsou surové záznamy v `Mereni/vlna/coupled`. Složka `mixed` patří původní variantě, `local` nové. Soubor `timing.csv` zachycuje pořadí, počty buněk, kroky a čas každého páru. V kořeni rozbaleného projektu přepočítá Python 3 všech šest tabulek.

```sh
python3 Tests/Reference/ComparePlacement.py Mereni/vlna --out build/report --check
```

Úplné nové měření vyžaduje CMake, C++17 a Python 3. Poslední příkaz spustí obě varianty a ověří výsledky. Trvá několik minut. Kontrola ověřuje i úplnost měření a počet kroků po sekundách. Doba běhu se může na jiném stroji lišit.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target ShiftTests
ctest --test-dir build/core -C Release -R 'FluidJenda.(Shift|Placement)' --output-on-failure
cmake --build build/core --config Release --target CheckPlacement
```

## Další krok

Porovnat obě varianty s celým údolím na 12,5 cm bez vnitřního rozhraní. Převzít původní výšky dna i v nádrži, počáteční hladinu a průběh otevírání jednotlivých úseků hráze. Znovu vyhodnotit všech 61 jízd, zejména 12 sporných odjezdů. Tím získáme podklad pro volbu levnějšího rozložení sítě.
