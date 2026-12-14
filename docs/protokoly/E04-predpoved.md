# E04 · Předpověď průjezdu na 12 sekund

**Na výchozí síti 1 m je sekundu po otevření výpusti brod stále volný.** Když v tu chvíli vyjede nízký vůz, po 8,40 s zastaví. Ujede 33,6 m a pravé zadní kolo naměří 26,93 cm. Stejný vůz na objížďce dojede za 12 s se suchými koly.

[Ovládání Údolí](E04.md) · [Kontrolní jízdy](E04-prujezdy.md) · [Shoda s jízdami](../../Tests/Reference/ForecastSummary.csv) · [Časy výpočtu](../../Tests/Reference/ForecastTimings.csv)

## Vyzkoušení na telefonu

1. Vyber **Hráz → Otevřít na 20 s**. Dej pauzu a ulož stav. Zkus třeba odjezd kolem 11. sekundy.
2. V záložce **Jízda** vyber **Předpovědět průjezd · 12 s**. Při spuštění výpočtu se čas zastaví. Výhled platí pro odjezd v uvedeném čase. Tlačítkem **Zrušit výpočet** můžeš práci přerušit.
3. Porovnej brod B a objížďku C. U zastavení se ukáže doba od odjezdu a ujetá vzdálenost. Čas největší hloubky se odečítá na hodinách celé simulace. Přepnutím vozu zobrazíš už vypočtený výsledek pro druhý profil.
4. Klepni na **B · Brod** nebo **C · Objížďka**. Po jízdě načti uložený stav a zkus druhou trasu. Pokus lze provést i na cestě, která je právě uzavřená.

**Volno** a **Uzavřeno** popisují vodu podél celé trasy v daném okamžiku včetně prodlevy při opětovném otevření. Předpověď hodnotí vodu v místě a čase průjezdu kol. Doporučí brod, pokud jej vůz přejede. Když projede jen objížďkou, doporučí C. Při zastavení na obou trasách doporučí počkat.

## Platnost výhledu

[Webová laboratoř](../../Lab/Forecast.js) pošle binární kopii scény do samostatného vlákna s vlastní pamětí WebAssembly. [Výpočet](../../Lab/Forecast.h) pokračuje v rozběhnutém otevírání, plánovaném zavření výpusti i vývoji průrvy. Zahrnuje výšku cesty a propustek. Předpokládá, že hráč už nezasáhne. Kopie nevyužívá pozici pro ukládání hry.

Posun času, spuštění jízdy, změna hráze či cesty, obnova, reset i přepnutí sítě zruší rozběhnutý výpočet a skryjí starý výsledek. Změna profilu nebo zobrazení mřížky zachová oba výhledy. Během jízdy je nový výpočet vypnutý. Když výpočet selže nebo chybějí platné vzorky, doporučení se nezobrazí.

Vůz jede 48 m rychlostí 4 m/s. První dosažení 20 nebo 30 cm u kteréhokoli kola jej zastaví. Započítá se i poloha při odjezdu. Poloha kol i frekvence měření se řídí pravidly [živé jízdy](E04.md). Na objížďce se odečítá výška mostovky 65 cm. Oba vozy sdílejí jeden výpočet vody, protože ji zatím neovlivňují.

## Kontrola v celém Údolí

Odjezd proběhl ve chvíli otevření výpusti na 20 s, tedy v čase 0,0 s. [Test](../../Tests/Core/ForecastTests.cpp) po předpovědi ze stejného stavu spustí každou jízdu zvlášť. Na všech třech sítích se shodl výsledek, čas a poloha ukončení, nejhlubší ponor kola, jeho čas i číslo kola.

| Buňka | B, nízký vůz | B, vysoký vůz | C, oba vozy | Medián výpočtu čtyř variant |
|---|---|---|---|---:|
| 1 m | Projede | Projede | Projedou | 0,064 s |
| 50 cm | Zastaví | Projede | Projedou | 0,469 s |
| 25 cm | Zastaví | Zastaví | Projedou | 4,164 s |

Každý čas je medián tří běhů C++ v režimu Release na cloudovém procesoru AMD EPYC 9V74. Zahrnuje kopii a 120 kroků po 0,1 s. Přenos dat, spuštění vlákna a vykreslení jsou mimo měření. Čas v prohlížeči se měří zvlášť od stisku tlačítka po přijetí výsledku a závisí na zařízení.

Rychlý test navíc ověřuje odjezd v 1,0 s, naplánované zavření během výhledu, průrvu, násep s propustkem, přesnou mez při odjezdu, chybějící data, chybu výpočtu a shodu uložené scény před výpočtem a po něm.

## Srovnání se 7 212 jízdami v brodu

[Generátor předpovědí](../../Tests/Reference/ForecastRuns.cpp) znovu počítá vodu ve výřezu brodu B se stejným předepsaným přítokem jako [automatické jízdy](E04-prujezdy.md). Odjezdy od 0 do 60 s po 0,1 s dávají 601 časů × 2 profily × 3 varianty sítě a dna × 2 režimy časového kroku. Poslední jízda končí nejpozději v 72 s.

Překrývající se výhledy sdílejí budoucí průběh vody na dvou stopách kol. Generátor pro každý odjezd použije jen dalších 12 s a oba profily vyhodnotí samostatně. Záznamy jízd načte až [kontrolní skript](../../Tests/Reference/CompareForecasts.py). Kontroluje i úplnost série a duplicity odjezdů.

| Síť a dno | Odlišný výsledek předpovědi a jízdy | Rozdíl mezi stavem při odjezdu a jízdou, nízký vůz | Totéž, vysoký vůz |
|---|---:|---:|---:|
| 25 cm | 0 z 1 202 | 189 z 601 | 199 z 601 |
| 12,5 cm, převzaté dno 25 cm | 0 z 1 202 | 182 z 601 | 190 z 601 |
| 12,5 cm, jemné dno | 0 z 1 202 | 182 z 601 | 191 z 601 |

Hodnoty v tabulce platí samostatně pro adaptivní krok i pevný krok 4 ms. V obou režimech se shodly také časy, koncové polohy, maxima jednotlivých kol a současné hloubky při celkovém maximu. Kontrola připouští odchylku 10⁻⁷ m nebo 10⁻⁷ s, naměřené rozdíly byly nulové.

**Meze výsledku.** Jde o shodu dvou postupů nad stejným modelem a stejnou vlnou. Tato série pokrývá jen brod. Přesnost fyziky, chování skutečného auta a bezpečnost přejezdu z ní nelze odvodit. V celé mapě ovlivňuje změna rozlišení i vznik vlny u hráze. [Navazující pokus na obou trasách](E04-spolehlivost.md) ukazuje, kdy se doporučení mezi sítěmi liší. V těchto případech se místo jednoznačného doporučení zobrazí **Nejistá volba trasy**.

## Opakování bez Unreal Enginu

Z kořenové složky projektu s CMake, kompilátorem C++17 a Pythonem 3 spusť rychlou kontrolu a volitelně měření všech tří sítí.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target ForecastTests
ctest --test-dir build/core -C Release -R FluidJenda.Forecast --output-on-failure
build/core/ForecastTests --measure > build/ForecastTimings.csv
```

U vícekonfiguračních generátorů bývá program ve složce `build/core/Release`. Úplný přepočet jízd i předpovědí trvá několik minut. Vyžaduje, aby CMake našel Python při konfiguraci.

```sh
cmake --build build/core --config Release --target CheckForecasts
```

Výsledky jsou v `build/core/forecast/report/ForecastSummary.csv`. V distribučním balíčku lze ověřit uložené dvojice bez opakování simulace.

```sh
python3 Tests/Reference/CompareForecasts.py Mereni/predpoved Mereni/prujezdy --out build/report
```

Ovládání v prohlížeči ověřuje `python3 Lab/check.py` po [sestavení stránky](E04.md) s dostupným Playwrightem a Chromiem.
