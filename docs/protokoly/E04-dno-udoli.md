# E04 · Vliv rozlišení dna pod hrází na objížďku

**Převzetí výšek dna z 25cm sítě neodstranilo žádnou ze 17 původních neshod.** Při stejném odečtu na ploše 25 × 25 cm jich přibylo pět. Na obou nově simulovaných mapách má voda buňky 12,5 cm. S detailním dnem projede nízký vůz při ústupu vody o 0,5 s dříve.

[Odjezdy](../../Tests/Reference/ValleyBedSummary.csv) · [Hloubky pod koly](../../Tests/Reference/ValleyBedPeaks.csv) · [Průběh vlny](../../Tests/Reference/ValleyBedGauge.csv) · [Bilance](../../Tests/Reference/ValleyBedBalance.csv) · [Předchozí pokus](E04-objizdka.md)

## Co vyzkoušet na telefonu

Otevři **Porovnat sítě → Údolí → Objížďka → Rozlišení dna**. Graf ukazuje největší hloubku pod koly za celou jízdu podle času odjezdu. Obě křivky vycházejí ze stejného rozlišení vody. Barva označuje rozlišení dna.

- Klepni na **59,3 s** v řádku **První průjezd**. Při detailním dně vůz projede s maximem 19,996 cm. S převzatým dnem zastaví, maximum měřicí jízdy je 20,287 cm. Rozhoduje nezaokrouhlená hloubka.
- Přepni na **Stejný okamžik**. Zde se pod každým kolem porovnává hloubka ve stejné poloze i čase. V režimu **Maxima kol** může každá hodnota pocházet z jiného okamžiku.
- Rozbal **Průběh vlny na objížďce**. Posuvník mění čas od průrvy na jednom pevném místě. Čas odjezdu nahoře zůstane stejný. Zkus časy 20 a 60 s, kdy se pořadí obou hloubek liší.

## Kdy se změnila průjezdnost

Porovnáváme 61 časů odjezdu od 54,0 do 60,0 s po desetinách sekundy. Každý vůz ujede 48 m za 12 s. Sledujeme všechny čtyři stopy kol až do cíle. Jediný odečet alespoň 20 cm znamená zastavení nízkého vozu. Výsledek platí pro tento herní scénář.

| Buňka vody | Dno za hrází | První úspěšný odjezd | Neshody s původním výpočtem 25 cm |
|---|---|---:|---:|
| 25 cm | 25 cm | 57,6 s | Výchozí záznam |
| 12,5 cm | 25 cm převzaté | 59,8 s | 22 |
| 12,5 cm | 12,5 cm detailní | 59,3 s | 17 |

V časech **57,6–59,2 s** vychází průjezd pouze při původním výpočtu vody na 25 cm. Od **59,3 do 59,7 s** projede vůz také na jemné síti s detailním dnem. Od **59,8 do 60,0 s** projede ve všech třech případech. Před 57,6 s v měřeném intervalu zastaví ve všech třech případech.

Ve všech 61 jízdách na jemné síti snížilo zjemnění dna maximální hloubku na společné ploše o 2,73 až 3,10 mm. V původních 17 sporných případech byl průměrný pokles 2,83 mm. U pěti pozdějších odjezdů stačilo několik milimetrů k překročení hranice mezi průjezdem a zastavením.

### Co závisí na metodě odečtu

Hlavní výsledek používá stejnou plochu a měření po 2,5 ms. Při výběru každého druhého a čtvrtého vzorku ze záznamu se výsledek na společné ploše nezměnil. Pro srovnání uvádíme i ostatní metody z předchozího pokusu.

| Odečet | Převzaté dno | Detailní dno | Odlišné výsledky z 61 |
|---|---:|---:|---:|
| Stejná plocha 25 × 25 cm | 59,8 s | 59,3 s | 5 |
| Jedna buňka pod kolem | 60,0 s | 59,8 s | 2 |
| Bilineární interpolace | 59,8 s | 59,7 s | 1 |

Běžná jízda čte jednu buňku po každém přijatém kroku řešiče a při dosažení limitu končí. V kontrolních jízdách na jemné síti vyšel první průjezd v 60,0 s s převzatým dnem a v 59,8 s s detailním. Pravidla živé hry zůstávají stejná.

## Oddělení změn ve stejném místě

Při odjezdu v 57,6 s je v čase 61,145 s od průrvy pravé přední kolo na x = 101,20 m a y = 23,38 m. Ve všech třech případech porovnáváme čtverec od x = 101,00 do 101,25 m a od y = 23,25 do 23,50 m. Hodnoty zde patří témuž okamžiku a mohou se lišit od maxim za celou jízdu.

| Voda / dno pod hrází | Hloubka nad mostovkou | Změna proti předchozímu řádku |
|---|---:|---:|
| 25 / 25 cm | 19,945 cm | — |
| 12,5 / 25 cm | 20,977 cm | +10,32 mm |
| 12,5 / 12,5 cm | 20,692 cm | −2,85 mm |

Při zjemnění dna se střední výška dna na tomto čtverci zvýšila o 1,36 mm. Průměrná hladina klesla o 1,49 mm. Při neměnné výšce mostovky 65 cm nad dnem to dává pokles hloubky o 2,85 mm. Jde o výsledek změny dna v celém úseku pod hrází. Z tohoto měření nelze určit, kolik připadá pouze na terén přímo pod kolem.

### Průběh vlny na stejném čtverci

Časy v této tabulce počítáme od průrvy podle záznamu po 0,1 s. Jde o pevné měřicí místo, vozidlo k němu dorazí až několik sekund po odjezdu.

| Veličina | Převzaté dno | Detailní dno |
|---|---:|---:|
| První dosažení 20 cm | 19,7 s | 19,6 s |
| Největší hloubka nad mostovkou | 65,48 cm | 65,23 cm |
| Čas maxima | 28,0 s | 27,7 s |
| Pokles pod 20 cm | 63,3 s | 62,9 s |
| Celkový objem přes hráz do 72 s | 1 868,94 m³ | 1 869,69 m³ |
| Celkový odtok z mapy do 72 s | 1 358,03 m³ | 1 364,69 m³ |

## Jak byl pokus proveden

- [Generátor](../../Tests/Reference/BypassRuns.cpp) vytvořil dvě celá Údolí 128 × 64 m. Obě sítě mají 1 024 × 512 buněk a stejných 2 408,089644 m³ vody. Hráz se začíná protrhávat v čase 0 s.
- [Převzetí dna](../../Tests/Reference/Bypass.h) před prvním krokem přiřadí každé skupině 2 × 2 jemných buněk za hrází výšku ve středu příslušné buňky 25 cm. Týká se 376 832 původně suchých buněk od x = 36 m. V druhém běhu se výšky určují přímo ve středech jemných buněk. [Test geometrie](../../Tests/Core/BypassTests.cpp) porovnává všechny výšky s původními mapami a hlídá stav vody i hrany hráze.
- Nádrž, průrva, drsnost a pravidlo pro délku kroku zůstávají stejné. Řešič přizpůsobuje délku kroku stavu vody. Přijal 19 296 kroků s převzatým dnem a 19 305 s detailním. Proto se hloubky v obou bězích převádějí na stejné časy a polohy [postupem z minulého pokusu](E04-objizdka.md). Maximální chyba objemové bilance byla v obou případech pod 2 × 10⁻⁹ m³.
- [Vyhodnocení](../../Tests/Reference/CompareValleyBed.py) ověřuje časovou posloupnost, objemy, výšku dna, úplnost 585 722 vzorků se čtyřmi koly a opakování výsledků s detailním dnem. Celé záznamy kol i kontrolní jízdy s detailním dnem se při tomto běhu shodovaly s verzí 10 po jednotlivých bajtech.

## Jak výsledky zopakovat

Po rozbalení ZIPu lze z kořene projektu ověřit původní měření samotným Pythonem 3.

```sh
python3 Tests/Reference/CompareValleyBed.py Mereni/dno-udoli --out build/report --check
```

Složka `parent` obsahuje převzaté dno a `fine` detailní dno. Soubory `wave.csv` uvádějí hloubku od dna. Pro vodu nad mostovkou odečti 0,65 m a záporný výsledek nahraď nulou. V souboru `ValleyBedPeaks.csv` patří sloupce jednotlivých kol převzatému dnu. Sloupce `coarse_peak_m` a `fine_peak_m` obsahují kontrolní maxima na původní a detailní síti. `matched_step` se počítá od odjezdu po 2,5 ms.

Úplný přepočet obou simulací v C++17 spustíš následovně. Výpočet trvá několik minut. Data vzniknou v `build/core/valley-bed`.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target BypassTests
ctest --test-dir build/core -C Release -R "FluidJenda.(Bypass|ValleyBed)" --output-on-failure
cmake --build build/core --config Release --target CheckValleyBed
```

## Doporučení

Rozlišení dna pod hrází samo nevysvětluje původní neshody. Rozdíl mezi výpočty vody na 25 a 12,5 cm zahrnuje i změnu nádrže, průrvy, časového kroku a šíření vlny. Počet shod neurčuje skutečnou přesnost předpovědi.

[Navazující pokus se šířením vlny](E04-sireni-vlny.md) zachoval v obou rozlišeních vody stejné dno 25 cm a stejný časový i prostorový průběh přítoku těsně za hrází včetně hybnosti. I při stejných časových krocích zůstalo 13 sporných odjezdů.
