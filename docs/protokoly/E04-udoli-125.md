# E04 · Celé Údolí na síti 12,5 cm

**Z původních 24 sporných odjezdů se síť 12,5 cm v 19 případech shodla s 25 cm a v pěti s 50 cm.** Zároveň změnila volbu u dalších 28 odjezdů, při kterých se 50 a 25 cm shodovaly. Největší rozdíl nastal po průrvě, když voda ustupovala z objížďky. Pro nízký vůz se první úspěšný odjezd posunul o 2,2 s.

[24 sporných odjezdů a jejich sousedé](../../Tests/Reference/RefinementDisputes.csv) · [Souhrn](../../Tests/Reference/RefinementSummary.csv) · [Hloubky při všech odjezdech](../../Tests/Reference/RefinementTrace.csv) · [Výkon a bilance](../../Tests/Reference/RefinementCosts.csv) · [Předchozí srovnání](E04-spolehlivost.md)

## Co zkusit na telefonu

1. V **Jízda → Porovnat odjezdy na čtyřech sítích** zvol **Průrva** a nízký vůz. Přehled otevřeš také přes **Porovnat sítě → Údolí → Odjezdy**.
2. Klepni na **25 a 12,5 cm**. První rozdíl nastává při odjezdu v 57,6 s. Na 25 cm vůz projede po objížďce. Na 12,5 cm zastaví a vychází čekání.
3. Rozbal **Hloubky a výkon výpočtu**. Maximum u kol na objížďce je 19,963 cm na jedné síti a 20,112 cm na druhé. O zastavení rozhoduje dosažení 20 cm v kterémkoli vzorku. Při posunu odjezdu na 59,8 s už vychází průjezd na obou sítích.
4. Přepni na **50 a 25 cm**. Oranžové úseky ukazují původní neshody pro vybraný vůz a scénář. Vysvětlení pod tabulkou uvádí, ke které volbě se přiklání 12,5 cm. Tlačítka **−** a **+** posouvají odjezd o desetinu sekundy.

Filtr ovládá zvýraznění intervalů i počet neshod. Všechny čtyři řádky zůstávají viditelné. Přehled pracuje se záznamy, čas rozehraného Údolí stojí. Živý výhled nad kopií stavu zůstává na sítích 1 m, 50 cm a 25 cm. U odpovídajících scénářů se při posuzování shody používají i výsledky celé mapy na 12,5 cm. Po ruční úpravě scény je k dispozici jen výhled na vybrané síti.

## Co se změnilo

Pro každou kombinaci scénáře a profilu je 601 časů odjezdu. Porovnáváme vždy stejný čas odjezdu na více sítích. Jestliže vůz projede brodem, vychází B. Když projede jen objížďkou, vychází C. Jinak vychází čekání.

| Scénář | Mez | Původní rozdíly 50 a 25 cm | Z nich shoda s 25 cm | Z nich shoda s 50 cm | Nová změna po předchozí shodě | Celkem rozdílů 25 a 12,5 cm |
|---|---:|---:|---:|---:|---:|---:|
| Výpust na 20 s | 20 cm | 10 | 10 | 0 | 1 | 1 |
| Výpust na 20 s | 30 cm | 4 | 4 | 0 | 5 | 5 |
| Průrva | 20 cm | 6 | 3 | 3 | 19 | 22 |
| Průrva | 30 cm | 4 | 2 | 2 | 3 | 5 |
| **Obě vlny** | **oba profily** | **24** | **19** | **5** | **28** | **33** |

U zavřené hráze se všech 1 202 rozhodnutí shodovalo. Na obou sítích zůstaly obě cesty suché. Největší absolutní chyba bilance vody ve všech šesti bězích byla pod 2 × 10⁻⁹ m³.

Každá dvojice sítí rozhodovala o stejných 2 404 odjezdech ve dvou scénářích s vlnou. Při zjemnění z 1 m na 50 cm se volba změnila 122krát, z 50 na 25 cm 24krát a z 25 na 12,5 cm 33krát. Ve všech třech srovnáních jde o vzorky dvou konkrétních vln. Časy sousedních odjezdů se překrývají, proto podíl neshod neudává pravděpodobnost nesprávné předpovědi.

### Přesné rozdíly mezi 25 a 12,5 cm

Časy označují **odjezd** v sekundách od začátku pokusu, včetně krajních hodnot. Příjezd k zaplavenému místu nastane až během jízdy.

| Scénář a vůz | Odjezd | 25 cm | 12,5 cm |
|---|---:|---|---|
| Výpust, nízký | 34,2 | Objížďka | Brod |
| Výpust, vysoký | 28,9–29,3 | Brod | Objížďka |
| Průrva, nízký | 57,6–59,7 | Objížďka | Počkat |
| Průrva, vysoký | 16,1–16,2 | Počkat | Objížďka |
| Průrva, vysoký | 50,9–51,1 | Objížďka | Počkat |

U nízkého vozu po průrvě nastalo 22 z 33 rozdílů. V čase 59,7 s na jemnější síti pravé přední kolo dosáhlo 20,003 cm. O desetinu později byla největší hloubka 19,927 cm. Jde o první dosažení prahu nebo maximum do cíle. Zastavený vůz už neměří další průběh vody. Zobrazené hodnoty zaokrouhlujeme až po vyhodnocení.

## Jak byl pokus proveden

- Mapa má 128 × 64 m. Na 25 cm jde o 512 × 256 buněk, na 12,5 cm o 1 024 × 512. Na obou sítích se znovu vytvoří nádrž, hráz i koryto podle stejného předpisu. V [dřívějším výřezu brodu](E04-brod.md) se přítok předepisoval. Tady vzniká vlna přímo u hráze.
- Každá síť má zvlášť zavřenou hráz, otevření výpusti na 20 s a postupnou průrvu od času 0. Odjezdy od 0 do 60 s po 0,1 s × dva profily × dvě trasy × tři scénáře znamenají 7 212 jízd na jednu síť. Poslední odjezd se sleduje až do 72 s.
- Zkušební vozy jedou 48 m rychlostí 4 m/s a nepůsobí zpětně na vodu. Překrývající se jízdy sdílejí jeden průběh vody. Na jemné síti se vzorkují čtyři kola už při odjezdu a potom po přijatých krocích řešiče. Na C se odečte 65 cm výšky mostovky.
- [Generátor](../../Tests/Reference/ReliabilityRuns.cpp) porovnává výhled z průřezů s přímým čtením buněk. Musí souhlasit rozhodnutí, čas, poloha, největší hloubka i okamžik a kolo maxima. Po každé desetině sekundy se kontroluje objem vody včetně odtoku. Mez absolutní chyby je 10⁻⁷ m³.
- [Vyhodnocení](../../Tests/Reference/CompareRefinement.py) ověřuje i úplnost všech jízd, duplicity, rozsahy a překročení prahu. Kontrolní odjezdy na 25 cm musí přesně zopakovat všechna původní rozhodnutí na B i C. Pro 1 m a 50 cm se používají [uložené výsledky](../../Tests/Reference/ReliabilityWindows.csv).

## Náklady výpočtu

| Scénář | Čas na 25 cm | Čas na 12,5 cm | Poměr | Paměť na 25 cm | Paměť na 12,5 cm |
|---|---:|---:|---:|---:|---:|
| Výpust na 20 s | 33,8 s | 341,9 s | 10,1× | 11,9 MiB | 41,9 MiB |
| Průrva | 46,6 s | 436,0 s | 9,4× | 11,9 MiB | 41,8 MiB |
| Zavřená hráz | 23,4 s | 238,3 s | 10,2× | 11,9 MiB | 41,9 MiB |

Jde o jeden běh pro každou kombinaci na cloudovém AMD EPYC 9V74 v režimu Release. Měřil se čas od vytvoření mapy po zápis výsledků všech 2 404 jízd v daném scénáři. Výpočty běžely v samostatných procesech, současně se zpracovávaly až dva scénáře. Špičková rezidentní paměť procesu pochází z linuxového `getrusage`. Běh zahrnuje řešení vody i kontrolu odjezdů bez grafiky. Výkon telefonu a hry v UE se bude lišit.

## Jak výsledky zopakovat

Po konfiguraci s C++17 a Pythonem 3 spusť rychlé testy. Obsahují i obnovu jemné sítě z uložené scény a kontrolu jediné zaplavené buňky pod kolem.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target ValleyTests
ctest --test-dir build/core -C Release -R "FluidJenda.(Valley|Reliability|Refinement)" --output-on-failure
```

Úplný přepočet šesti běhů je časově náročný. Výsledky vzniknou ve složce `build/core/refinement`. Kontrola vyžaduje shodu rozhodnutí a toleruje rozdíly číselných veličin do 10⁻⁷ v příslušných jednotkách. Doba běhu a paměť se mohou lišit. Mimo Linux může údaj o paměti chybět.

```sh
cmake --build build/core --config Release --target CheckRefinement
```

V distribučním ZIPu lze zpracovat všechny původní záznamy i bez kompilace. Čísla 4 a 8 v názvech značí počet buněk na metr. Číselné přípony 250 a 125 ve sloupcích hloubek označují rozměr buňky v milimetrech.

```sh
python3 Tests/Reference/CompareRefinement.py Mereni/zjemneni --out build/report --check
```

## Doporučení

Rozdíly při zjemňování dosud systematicky neklesají. Síť 12,5 cm je další srovnávací běh. Přesnost modelu je stále otevřená. Zkušební profily a meze hloubky slouží pro hru a nehodnotí bezpečnost skutečného přejezdu.

Nejvíc informací teď dá rozbor objížďky po průrvě při odjezdech 57,6–59,8 s. Porovnat nejprve hloubky ve stejných místech a časech pod všemi koly bez předčasného ukončení jízdy. Na témže průběhu vody změnit pouze způsob odečtu v místě kola. Tak lze oddělit vliv vzorkování kol od rozdílného vývoje vlny.
