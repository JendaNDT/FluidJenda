# E04 · Proč se po průrvě liší průjezdnost objížďky

**Z 22 původně sporných odjezdů se pět shodlo po sjednocení měřené plochy. U 17 se liší hloubky natolik, že i při stejném odečtu vychází odlišná průjezdnost.** Rozdíl v čase prvního průjezdu při ústupu vody klesl z 2,2 s na 1,7 s. Interpolace mezi středy buněk jej naopak zvětšila na 2,6 s.

[Souhrn metod a intervalů](../../Tests/Reference/BypassSummary.csv) · [Výsledky všech kol](../../Tests/Reference/BypassPeaks.csv) · [Předchozí pokus](E04-udoli-125.md)

## Kdy nízký vůz znovu projede

Počítáme s odjezdy od 54,0 do 60,0 s po 0,1 s. Uvádíme první odjezd, při kterém žádné ze čtyř kol nedosáhne 20 cm během celé jízdy po trase C. Po tomto čase vyšly u každé metody všechny zbývající odjezdy na dané síti jako průjezdné.

| Způsob měření | Síť 25 cm | Síť 12,5 cm | Rozdíl | Neshody z 61 odjezdů |
|---|---:|---:|---:|---:|
| Jedna buňka pod kolem | 57,6 s | 59,8 s | 2,2 s | 22 |
| Stejná plocha 25 × 25 cm | 57,6 s | 59,3 s | 1,7 s | 17 |
| Bilineární interpolace | 57,1 s | 59,7 s | 2,6 s | 26 |

Při přechodu z jedné jemné buňky na průměr čtyř se změnily odjezdy **59,3–59,7 s**. V intervalu **57,6–59,2 s** vychází i na stejné ploše průjezd na síti 25 cm a zastavení na síti 12,5 cm. Při interpolaci se sítě nově rozcházejí i v časech 57,1–57,5 s a shodnou se v 59,7 s.

Základní odečet po 2,5 ms a opakování s každým druhým vzorkem po 5 ms daly stejné výsledky u všech tří metod. Při výběru každého čtvrtého vzorku po 10 ms uniklo jediné překročení. Na síti 12,5 cm při odjezdu v 59,7 s dosáhlo pravé přední kolo při čtení jedné buňky 20,003 cm. Jde o výběr vzorků ze stejného záznamu. Krok fyzikální simulace se neměnil.

## Co se děje při odjezdu v 57,6 s

Běžná jízda na jemné síti skončila po dosažení 20,112 cm. Měřicí vůz pokračoval dál a na téže síti dosáhl **20,977 cm**. Na síti 25 cm je při společném vzorkování maximum 19,967 cm oproti 19,963 cm v původní jízdě. Malá odchylka na této síti vzniká odlišným časem odečtu. Maxima jednotlivých sítí leží na různých místech.

Pro přímé srovnání vezmeme **stejný okamžik 61,145 s od průrvy**. Vůz ujel 14,18 m a pravé přední kolo je na souřadnicích x = 101,20 m a y = 23,38 m. Je to okamžik maxima při čtení jedné jemné buňky.

| Hloubka nad mostovkou | Pravé přední kolo | Změna proti předchozímu řádku |
|---|---:|---:|
| Síť 25 cm, jedna buňka | 19,945 cm | — |
| Síť 12,5 cm, průměr na stejné ploše | 20,692 cm | +7,47 mm |
| Síť 12,5 cm, jedna buňka | 20,977 cm | +2,85 mm |

V tomto okamžiku je tedy rozdíl **10,32 mm**. Prvních 7,47 mm zůstává mezi simulacemi při stejné měřené ploše. Zbylých 2,85 mm přidá výběr jediné buňky na stejném jemném výpočtu. U všech 22 sporných odjezdů dosáhlo maxima na jemné síti stejné kolo na stejném místě. Při srovnání v těchto okamžicích vycházejí průměrné příspěvky 9,99 mm a 2,90 mm. Příspěvky v milimetrech nelze převádět přímo na podíly počtu jízd.

### Hladina a dno v tomto místě

Výška hladiny je součet hloubky vody a výšky dna. Pro srovnání plochy použijeme střed hrubé buňky (101,125 m, 23,375 m) a čtyři středy jemné sítě posunuté v obou osách o ±0,0625 m. [Test geometrie](../../Tests/Core/BypassTests.cpp) počítá výšky ze stejné funkce `RiverBed` jako simulace.

Při odjezdu v 57,6 s ve výše uvedeném okamžiku leží průměrné dno jemné sítě o 1,36 mm výš. Průměrná hladina na stejné ploše je o 8,83 mm výš. Rozdíl hloubek je proto 7,47 mm. Samotná buňka pod kolem má dno o 6,99 mm níž než průměr čtyř a hladinu o 4,14 mm níž. Voda v ní tak dosahuje o 2,85 mm výš nad mostovku.

## Rozhodnutí pro vývoj

Ponechat ve hře stávající odečet a varování při neshodě sítí. Lepší shoda při průměrování sama o sobě nedokazuje vyšší věrnost. Neznáme skutečnou hladinu a průměrování může skrýt lokální maximum.

**Další pokus** bude mít dvě simulace se stejnou sítí 12,5 cm. V jedné se dno pod hrází spočítá přímo, ve druhé každá čtveřice jemných buněk převezme výšku z odpovídající buňky sítě 25 cm. Nádrž, průrva, profil vozu i odečet na stejné ploše zůstanou stejné. Tak zjistíme, jak se na zbývajících 17 neshodách podílí způsob vytvoření dna pod hrází.

## Co ukazuje telefon

V **Porovnat sítě → Údolí → Objížďka** je vybraný nízký vůz při průrvě. Jde o předpočítané jízdy po trase C. Rozehrané Údolí zůstane v pauze.

1. Zvol **Buňka**, **Interpolace** nebo **Plocha 25 cm**. Barevné křivky ukazují největší hloubku ze čtyř kol za celou jízdu podle času odjezdu. Přerušovaná čára značí herní mez 20 cm.
2. Klepni na graf nebo na tlačítko v řádku **První průjezd**. Tlačítka − a + mění odjezd o desetinu sekundy. Čas prvního průjezdu se vztahuje k intervalu 54–60 s při ústupu vody.
3. V **Maxima kol** má každé kolo i každá síť vlastní čas maxima. Přepni na **Stejný okamžik**. Všechny hodnoty teď odpovídají okamžiku největší hloubky při odečtu z jedné buňky na síti 12,5 cm. Zůstává stejný i při přepnutí způsobu odečtu. Zvýrazněný řádek označuje kolo, které o tomto okamžiku rozhodlo.

## Jak jsme měřili

[Generátor jízd](../../Tests/Reference/BypassRuns.cpp) řeší pro každou síť samostatně celé Údolí o rozměrech 128 × 64 m. Průrva začíná v čase 0 s, výpočet trvá 72 simulovaných sekund. Nepřetržitý záznam každé jízdy má 4 801 vzorků včetně startu i cíle. Z 61 odjezdů po 0,1 s a dvou sítí vychází 585 722 časových vzorků po čtyřech kolech. Vůz jede 48 m rychlostí 4 m/s a nepůsobí zpětně na vodu. K překročení herní meze stačí jediný odečet alespoň 20 cm.

- **Kontrolní jízda** používá původní pohyb a pravidlo zastavení ze hry. [Vyhodnocení](../../Tests/Reference/CompareBypass.py) musí pro všech 122 jízd zopakovat průjezdnost a největší hloubku do zastavení nebo cíle z [minulého pokusu](../../Tests/Reference/RefinementTrace.csv) s tolerancí 10⁻⁷ m.
- **Měřicí jízda** pokračuje i po překročení meze. Obě sítě se čtou po 2,5 ms, tedy po 1 cm jízdy. [Odečet](../../Tests/Reference/Bypass.h) přiřadí kolu stejnou polohu v obou vodních stavech, mezi které čas měření spadá. V čase mezi nimi lineárně interpoluje. Kroky řešiče se tím nemění. Od výsledné hloubky odečte výšku mostovky 65 cm a záporné hodnoty nahradí nulou.
- **Buňka** vrací hloubku z buňky přímo pod kolem. Přesná hranice náleží buňce ve směru rostoucí souřadnice. **Interpolace** počítá bilineární průměr hloubek ze čtyř okolních středů. **Plocha 25 cm** bere na hrubší síti stejnou buňku jako první metoda a na jemnější aritmetický průměr čtyř buněk pokrývajících právě tento čtverec. Průměruje se před odečtením mostovky. Čtverec je zarovnaný s hrubší sítí a nepředstavuje fyzický otisk pneumatiky.

Srovnání stejné plochy omezuje vliv volby jedné jemné buňky. Zbývající rozdíl může souviset s průběhem vlny, reprezentací dna, počátečním stavem i časovým krokem. Tento pokus tyto příspěvky jednotlivě neurčuje. Měření platí pro herní model a neslouží k posouzení bezpečnosti skutečné jízdy.

## Jak měření ověřit

V distribučním ZIPu spusť z kořene projektu následující příkaz. Stačí Python 3 se standardní knihovnou.

```sh
python3 Tests/Reference/CompareBypass.py Mereni/objizdka --out build/report --check
```

Soubory `controls-*.csv` obsahují kontrolní jízdy. Ve `wheels-*.csv` je každá úplná jízda od kroku 0 do 4 800. Číslo v názvu souboru je rozměr buňky v milimetrech. Sloupce `fl`, `fr`, `rl`, `rr` označují levé a pravé přední kolo, poté levé a pravé zadní. Čas od průrvy v sekundách je `start_tick / 10 + elapsed_step / 400`. Ujetá vzdálenost v metrech je `elapsed_step / 100`. Ve výsledcích značí `hit_step = -1` průjezd pod mezí po celou jízdu.

Rychlé testy kontrolují odečet na nakloněné rovině, hranici buněk, pořadí průměrování a odečtení mostovky, rozdílné časy maxim a poškozené vstupy.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target BypassTests
ctest --test-dir build/core -C Release -R FluidJenda.Bypass --output-on-failure
```

Úplná simulace obou sítí v C++17 trvá na CPU několik minut. Generátor zapíše surové odečty do `build/core/bypass` a zkontroluje výsledky proti uloženým tabulkám.

```sh
cmake --build build/core --config Release --target CheckBypass
```
