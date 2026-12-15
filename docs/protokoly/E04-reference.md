# E04 · Celé Údolí na jedné síti se shodným dnem

**Při zjemnění od 4 m za hrází se s referencí shodlo 56 z 61 jízd. Při zjemnění od 48 m jich bylo 44.** První varianta proto zůstává vhodnější pro další zkoušky objížďky. Ani jedna z nich nezachytila všechna zastavení. Výchozí nastavení živé scény zůstává beze změny.

[Průjezdy](../../Tests/Reference/UniformSummary.csv) · [Maxima pod koly](../../Tests/Reference/UniformPeaks.csv) · [Průběh vlny](../../Tests/Reference/UniformGauge.csv) · [Rozdíly hloubky](../../Tests/Reference/UniformDepth.csv) · [Bilance](../../Tests/Reference/UniformBalance.csv)

## Co vyzkoušet na telefonu

V **Porovnat sítě → Údolí → Profily → Spojení** vyber **Reference** nebo k odkazu přidej `#reference`. Sloupce **4 m** a **48 m** označují vzdálenost začátku jemné sítě od hráze. Sloupec **Celá** zahrnuje i nádrž na síti 12,5 cm. Telefon přehrává záznamy z C++.

- Při odjezdu v **57,8 s** pustí auto pouze varianta od 48 m. Klepnutím na proužek odjezdů nebo posuvníkem vyber jiný čas.
- V **59,0 s** dávají obě původní varianty zelenou. Na celé jemné síti vystoupí voda pod pravým předním kolem na 20,3187 cm, tedy 3,187 mm nad limit.
- Tlačítko **První průjezd na celé jemné síti** vybere odjezd v **59,5 s**. Vrať se o desetinu sekundy zpět. Změnu rozhodnutí způsobí rozdíl necelého milimetru.
- V **Hloubkách** porovnej příchod vlny v 17,5 s a ústup v 61,1 s. Hloubky se zde měří od dna. Při jízdě se odečítá výška mostovky 65 cm.

## Průjezdy objížďkou

Nízký vůz vyjíždí po průrvě od 54,0 do 60,0 s po desetinách sekundy. Rychlost je 4 m/s, jízda měří 48 m a trvá 12 s. Sledujeme všechny čtyři stopy v 4 801 polohách i za místem případného zastavení. Vyhodnocuje se průměrná hloubka na stejné ploše 25 × 25 cm. Jakmile dosáhne voda nad vozovkou pod kterýmkoli kolem 20 cm včetně, vůz zastaví.

| Odjezd | Počet jízd | Od 4 m | Od 48 m | Celá jemná síť |
|---|---:|---|---|---|
| 54,0–57,7 s | 38 | Zastaví | Zastaví | Zastaví |
| 57,8–58,9 s | 12 | Zastaví | Projede | Zastaví |
| 59,0–59,4 s | 5 | Projede | Projede | Zastaví |
| 59,5–60,0 s | 6 | Projede | Projede | Projede |

Stejné intervaly vyšly při odečtech po 1, 2 i 4 cm, tedy po 2,5, 5 a 10 ms. Všech 12 původně sporných jízd dopadlo jako ve variantě od 4 m. Dalších pět rozdílů se ukázalo až díky nové referenci. Obě smíšené sítě u nich vyhodnotily cestu jako průjezdnou.

Při odečtu po 1 cm činil průměrný absolutní rozdíl maxim pod koly vůči referenci **2,08 mm** u varianty od 4 m a **7,66 mm** u varianty od 48 m. Největší rozdíly byly 3,27 a 11,45 mm. Na celé jemné síti bylo při odjezdu v 59,4 s maximum 20,0487 cm. Při odjezdu v 59,5 s bylo 19,9743 cm. V obou případech rozhodovalo pravé přední kolo po ujetí 14,05 m.

## Srovnatelnost výpočtů

[První test celého údolí](E04-dno-udoli.md) ponechal jemně vypočtený terén nádrže. Pro srovnání s [oběma variantami z v17](E04-poloha-site.md) teď používáme původní dno i v nádrži.

- [Příprava mapy](../../Tests/Reference/UniformValley.h) rozdělí každou buňku 25 cm na čtyři buňky 12,5 cm se stejnou výškou dna a počátečním stavem vody. Původní hrany přenáší jen na vnější strany čtveřice. Obě poloviny každého 25cm úseku hráze otevře společně podle stejného čtyřsekundového průběhu.
- [Výpočet](../../Tests/Reference/UniformRuns.cpp) používá jedinou síť 1 024 × 512 buněk. Vodu v nádrži i pod hrází vyvíjí současně. Průtok přes hráz je výsledkem výpočtu. Každá ze tří variant si volí krok podle stability, takže se porovnávají shodné okamžiky a polohy měření. Drobné rozdíly v časových krocích zůstávají součástí srovnání.
- [Kontrola](../../Tests/Reference/CompareUniform.py) znovu integruje průtok přes hráz za všech 19 290 kroků, kontroluje šířku průrvy a výšku koruny a ve 721 okamžicích ověřuje bilanci nádrže, koryta, společného řezu a 92 metrových úseků za hrází. Porovnává přímo s tabulkami `PlacementGauge.csv` a `PlacementPeaks.csv` z předchozího měření.

## Hloubka, objem a čas

| Měrka v 61,1 s | Od 4 m | Od 48 m | Celá jemná síť |
|---|---:|---:|---:|
| Zatáčka 54 m za hrází | 80,42 cm | 80,37 cm | 80,85 cm |
| Most 65 m za hrází | 85,90 cm | 85,13 cm | 86,06 cm |

Na pevné měrce u mostu klesla hloubka pod 85 cm při ústupu vlny v 62,6 s, 61,3 s a 63,0 s. Čas poklesu na místě se liší od okamžiku odjezdu, protože vůz musí na most teprve dojet.

Po 72 s z počátečních 2 408,089 m³ zůstalo v nádrži 540,093 m³, v korytě 510,598 m³ a z mapy odteklo 1 357,397 m³. Největší odchylka bilance byla 2,17 × 10⁻⁹ m³ před zaokrouhlením. Záložka **Bilance** srovnává všechny varianty v řezu 48 m za hrází. Horní část zde zahrnuje také vodu mezi hrází a řezem.

Výpočet vody a otevírání hráze na 524 288 buňkách trval 290,54 s na jednom logickém jádře AMD EPYC 9V74 v Linuxu s GCC 14.2 a optimalizací `-O3`. Jde o samostatný běh. Dřívější párové měření trvalo 189,95 s pro 4 m a 118,28 s pro 48 m. Výsledek platí pro tento scénář, profil vozu a metodu odečtu. Shoda s jemnou sítí sama o sobě nepotvrzuje fyzikální přesnost ani bezpečnost skutečného průjezdu.

## Ověření

V plném ZIPu jsou jednotlivé kroky, stavy vody, profily a záznamy kol v `Mereni/vlna/uniform`. Z kořene rozbaleného projektu lze ověřit nejprve obě dřívější varianty a potom novou referenci.

```sh
python3 Tests/Reference/ComparePlacement.py Mereni/vlna --out build/report --check
python3 Tests/Reference/CompareUniform.py Mereni/vlna/uniform --out build/report --check
```

Nové měření vyžaduje CMake, C++17 a Python 3. Poslední příkaz trvá několik minut a výsledky porovná s uloženými tabulkami. Doba běhu se může lišit.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target UniformTests ProfileTests
ctest --test-dir build/core -C Release -R 'FluidJenda.(Uniform|Profiles)' --output-on-failure
cmake --build build/core --config Release --target CheckUniform
```

## Další krok

Posunout začátek jemné sítě ze 4 m za hrází na 4 m před hrází. Hráz a její bezprostřední okolí se tím dostanou na stejnou síť jako v referenci. Počet buněk vzroste ze 401 408 na 425 984. Změřit dopad na dobu výpočtu a všech 61 jízd, zejména na pět předčasně povolených průjezdů mezi 59,0 a 59,4 s.
