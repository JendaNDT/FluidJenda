# v68 · Tlakové špičky a čas nárazu na překážku

[Grafy MARIN](v68-celo/marin.html) · [Výsledky včetně neúspěšných testů](v68-celo/results.txt) · [Kroky a bilance](v68-celo/runs.txt) · [Stav před úpravou](Mezera-v68.md) · [Opakování pokusu](../../Lab/Volume3D/README.md)

**Výsledek je částečný.** Na sítích 2,78 a 2,5 cm se nejvyšší tlak na horním čidle P7 snížil o 83–93 %. Na čele překážky P1 začíná výrazné zatížení o 10 ms dřív. Na horní ploše stále chybí časná část nárazu. Na jemných sítích prošly impulsy i hladiny, ale na hrubších sítích se přesnost impulsu místy zhoršila. **D05 zůstává otevřené.**

[Laboratoř v68](../../Lab/Volume3D/SurfaceLab.cpp) používá pro mřížkové simulace `VolumeConfig::experimentalImpact = true`. V [jádře](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/Volume3D.h) je tento pokus ve výchozím stavu vypnutý. Běžná nádrž v69 zůstává u dosavadního řešení. Výsledky níže platí pro laboratoř.

![Průběh tlaku před a po úpravě ve srovnání s měřením](Naraz-v68.svg)

## Co se změnilo

- **Tlak na rozhraní.** Když se všechny sousední buňky zapojily do řešení tlaku, mohla se i částečně plná buňka začít chovat jako zaplavená. Proud se zastavil příliš prudce. [Projekce](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Projection.cpp) teď při spojení s atmosférou připouští pohyb rozhraní uvnitř buňky, pokud chybí přímá stěna k plynu a buňka nebyla zaplavená. Do diagonály tlakové rovnice i do kontroly objemového toku vstupuje člen 2(1 − α)/α, kde α je objemový podíl vody. Jde o odhad volné plochy 1 − α a vzdálenosti α/2 v jednotkách délky buňky. Pevnou stěnou voda neprochází. Uzavřené kapsy si ponechávají vlastní přetlak.
- **Přenos hybnosti.** [Při vodorovném proudění](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Advection.cpp) se zpřesnil přenos rychlosti ve směru toku tam, kde se proud rozbíhá. Jsou-li oba sousední rozdíly rychlosti d a e kladné, použije se omezený sklon min(2d, 2e, (d + e)/2). Polovina sklonu se podle směru proudění přičte nebo odečte od rychlosti přenášené vodou. Obě strany toku sdílejí stejnou korekci hybnosti. Při sbíhání proudů, na extrému, u zavřené stěny a pod polovinou zaplnění dvojice zůstává původní přenos. Svislá složka, příčný přenos a fyzikální viskozita se nemění.
- **Vyhodnocení.** [Nové porovnání](../../Tests/Reference/ImpactComparison.py) odděluje špičku, začátek zatížení, čas maxima a postupné nahromadění impulsu. Původní [kritéria](../../Tests/Reference/SurfaceChecks.py), vzorkování sond, časová osa i geometrie pokusu jsou beze změny. Tlak v simulaci nefiltrujeme ani neořezáváme.

## Jak číst měření

Použili jsme [měření SPHERIC 2](https://www.spheric-sph.org/tests/test-02) pro [experiment MARIN s překážkou](https://www.math.rug.nl/~veldman/comflow/dambreak.html). Model otevírá stavidlo najednou. Neznámý průběh jeho skutečného pohybu, diskrétní poloha hran překážky a plocha sondy vázaná na velikost buňky jsou zdroje nejistoty. Časy jejich vlivem neposouváme. Čísla v názvu souboru udávají počet buněk na metr a převrácenou hodnotu nejdelšího kroku v sekundách. Například `40-2000` znamená 2,5 cm a nejvýše 0,5 ms.

- P1 vyhodnocujeme mezi 0,30 a 0,65 s, P7 mezi 0,90 a 1,40 s. Špička je nejvyšší zaznamenaný tlak v tomto okně. Výpočet zahrnuje každý přijatý podkrok, měření má vlastní vzorkovací frekvenci. Pro srovnání na společném časovém rozlišení uvádíme i nejvyšší průměr za pevný interval 10 ms a střední kvadratickou chybu (RMS) takových průměrů.
- Práh je desetina nejvyššího naměřeného průměru za 10 ms. První čas označuje konec prvního intervalu, který tohoto prahu dosáhl. Druhý čas patří nejvyššímu průměru v daném běhu. Práh zachycuje výrazné zatížení, první kapka může dorazit dříve. Maximum na konci okna může být součástí pokračujícího růstu.
- Další tři časy udávají konce prvních intervalů, v nichž součet impulsů překročil nebo dosáhl 10, 50 a 90 % celkového impulsu daného běhu. Počítají se i záporné přetlaky. Uvedené časové charakteristiky a špičky jsou diagnostika bez samostatné předepsané tolerance.

## P1

Práh zatížení je 994,32 Pa.

| Případ | Impuls (Pa·s) | Špička (Pa) | Max. 10 ms (Pa) | Práh / maximum (ms) | 10 / 50 / 90 % (ms) | RMS (Pa) |
|---|---:|---:|---:|---:|---:|---:|
| Měření | 1640,34 | 11239 | 9943 | 400 / 420 | 420 / 500 / 620 | 0,0 |
| marin-30-1000.csv před | 1474,66 | 11613 | 9891 | 430 / 460 | 450 / 520 / 630 | 2740,8 |
| marin-30-1000.csv po | 1570,09 | 12496 | 10183 | 420 / 450 | 440 / 520 / 620 | 2214,2 |
| marin-36-1000.csv před | 1525,75 | 12946 | 10498 | 430 / 450 | 450 / 520 / 620 | 2615,2 |
| marin-36-1000.csv po | 1605,00 | 13618 | 10335 | 420 / 440 | 440 / 510 / 620 | 2103,2 |
| marin-36-2000.csv před | 1522,47 | 13934 | 10331 | 430 / 450 | 450 / 520 / 620 | 2630,4 |
| marin-36-2000.csv po | 1601,04 | 14374 | 10302 | 420 / 440 | 440 / 510 / 620 | 2145,0 |
| marin-40-1000.csv před | 1546,27 | 13573 | 10753 | 430 / 450 | 450 / 520 / 620 | 2676,6 |
| marin-40-1000.csv po | 1619,40 | 14602 | 11133 | 420 / 440 | 440 / 510 / 620 | 2251,6 |
| marin-40-2000.csv před | 1542,20 | 17196 | 10765 | 430 / 450 | 450 / 520 / 620 | 2701,9 |
| marin-40-2000.csv po | 1615,76 | 15140 | 10837 | 420 / 440 | 440 / 510 / 620 | 2281,7 |

## P7

Práh zatížení je 86,27 Pa.

| Případ | Impuls (Pa·s) | Špička (Pa) | Max. 10 ms (Pa) | Práh / maximum (ms) | 10 / 50 / 90 % (ms) | RMS (Pa) |
|---|---:|---:|---:|---:|---:|---:|
| Měření | 92,98 | 901 | 863 | 1070 / 1400 | 1080 / 1280 / 1390 | 0,0 |
| marin-30-1000.csv před | 106,85 | 3456 | 1008 | 1190 / 1400 | 1260 / 1340 / 1390 | 242,9 |
| marin-30-1000.csv po | 142,31 | 1013 | 992 | 1190 / 1400 | 1240 / 1320 / 1390 | 264,6 |
| marin-36-1000.csv před | 103,21 | 11825 | 1938 | 1270 / 1320 | 1320 / 1350 / 1390 | 384,4 |
| marin-36-1000.csv po | 90,98 | 1965 | 1052 | 1260 / 1400 | 1280 / 1350 / 1400 | 239,5 |
| marin-36-2000.csv před | 92,62 | 18134 | 1496 | 1270 / 1320 | 1310 / 1360 / 1400 | 339,9 |
| marin-36-2000.csv po | 91,95 | 1262 | 780 | 1270 / 1400 | 1290 / 1340 / 1390 | 261,9 |
| marin-40-1000.csv před | 102,72 | 23542 | 2755 | 1310 / 1330 | 1320 / 1350 / 1400 | 470,6 |
| marin-40-1000.csv po | 92,32 | 1639 | 1159 | 1310 / 1380 | 1320 / 1360 / 1400 | 354,5 |
| marin-40-2000.csv před | 86,73 | 37490 | 2557 | 1310 / 1330 | 1330 / 1350 / 1400 | 424,7 |
| marin-40-2000.csv po | 104,31 | 5111 | 1947 | 1310 / 1330 | 1320 / 1350 / 1400 | 427,6 |

## První vzestup hladiny H2 nad 1 cm

| Případ | Před (ms) | Po (ms) | Měření (ms) |
|---|---:|---:|---:|
| marin-30-1000.csv | 381 | 372 | 358 |
| marin-36-1000.csv | 378 | 372 | 358 |
| marin-36-2000.csv | 379 | 372 | 358 |
| marin-40-1000.csv | 377 | 371 | 358 |
| marin-40-2000.csv | 378 | 372 | 358 |

## První smáčení poloviny plochy sondy ve výpočtu

| Případ | P1 před / po (ms) | P7 před / po (ms) |
|---|---:|---:|
| marin-30-1000.csv | 430 / 420 | 1300 / 1380 |
| marin-36-1000.csv | 430 / 420 | 1310 / 1360 |
| marin-36-2000.csv | 430 / 420 | 1310 / 1330 |
| marin-40-1000.csv | 430 / 420 | 1320 / 1340 |
| marin-40-2000.csv | 430 / 420 | 1330 / 1320 |

Sloupce `wet1` a `wet7` popisují smáčení na konci uloženého kroku. Archiv experimentu nedává stejnou plošnou veličinu. Na jemných sítích se okamžik polovičního smáčení čela posunul o 10 ms dopředu, ale u horní plochy při 2,78 cm a 1 ms naopak o 50 ms dozadu. Pozdní smáčení tedy vidíme i v geometrii vody. Změna odečtu tlaku sama o sobě časování hladiny neopraví.

## Co prošlo a co chybí

Kritéria [D05](../Plan-3D.md) vyžadují chybu každého impulsu do 15 %, chybu RMS obou hladin do 30 mm v prvních dvou sekundách a relativní odchylku objemu do 10⁻⁶. Nejvyšší relativní změna objemu na čtyřech jemných bězích byla pod 8 × 10⁻¹².

| Síť (cm) | Krok do (ms) | H2 / H4 RMS (mm) | Chyba impulsu P1 | Chyba impulsu P7 | Všechny meze v okně nárazu |
|---|---:|---:|---:|---:|---|
| [5](v68-celo/marin-20-500.csv) | 2 | 23,73 / 7,74 | 11,77 % | 253,00 % | Ne |
| [5](v68-celo/marin-20-1000.csv) | 1 | 22,66 / 7,81 | 12,69 % | 257,27 % | Ne |
| [5](v68-celo/marin-20-2000.csv) | 0,5 | 22,95 / 7,80 | 12,79 % | 257,63 % | Ne |
| [3,333](v68-celo/marin-30-1000.csv) | 1 | 16,67 / 6,17 | 4,28 % | 53,05 % | Ne |
| [3,333](v68-celo/marin-30-2000.csv) | 0,5 | 16,56 / 6,21 | 4,52 % | 32,26 % | Ne |
| [3,125](v68-celo/marin-32-1000.csv) | 1 | 25,09 / 6,64 | 3,24 % | 12,01 % | Ano |
| [2,778](v68-celo/marin-36-1000.csv) | 1 | 17,28 / 6,67 | 2,15 % | 2,15 % | Ano |
| [2,778](v68-celo/marin-36-2000.csv) | 0,5 | 16,81 / 6,69 | 2,40 % | 1,11 % | Ano |
| [2,5](v68-celo/marin-40-1000.csv) | 1 | 29,29 / 6,61 | 1,28 % | 0,72 % | Ano |
| [2,5](v68-celo/marin-40-2000.csv) | 0,5 | 29,45 / 6,65 | 1,50 % | 12,19 % | Ano |

**Čelo překážky.** Na obou jemných sítích teď práh i maximum desetimilisekundového průměru P1 přicházejí o 20 ms později než v měření. Dříve to bylo 30 ms. Polovina impulsu je o 10 ms později než v měření. Chyba RMS průběhu P1 klesla ve všech pěti porovnaných bězích, ale jednotlivá maxima z podkroků se ve čtyřech z nich zvýšila. I příchod vody na H2 má ještě zpoždění 13–14 ms.

**Horní plocha.** Na síti 2,78 cm s krokem do 0,5 ms kleslo maximum P7 z 18,13 na 1,26 kPa při naměřených 0,90 kPa. Na síti 2,5 cm se stejným krokem ale zbývá 5,11 kPa a chyba RMS tlaku mírně vzrostla. Na obou sítích začíná výrazné zatížení P7 o 190–240 ms později než v měření. Polovina impulsu přichází o 60–80 ms později. Na síti 3,33 cm s krokem do 1 ms se chyba impulsu P7 zvýšila z 14,92 na 53,05 %. Z časového rozkladu je vidět, proč celkový impuls nestačí. Mezi 0,90 a 1,20 s bylo naměřeno 19,28 Pa·s, tedy asi 21 % celého impulsu P7. Na všech čtyřech jemných bězích je v této části méně než 0,001 Pa·s. Výpočet téměř vše dohání v posledních 200 ms. Jde o doplňující rozbor uvnitř původního okna.

**Vzduch.** U jemných sítí činí v okně P7 přímý příspěvek přetlaku plynu u sondy nulu. Při kroku do 1 ms vyšel po vypnutí přetlaku celkový impuls [88,08 Pa·s při 2,78 cm](v68-celo/vent-36-1000.csv) a [98,05 Pa·s při 2,5 cm](v68-celo/vent-40-1000.csv). Vypnutí mění i historii zaplavení a těsnění v modelu. Rozdíl mezi dvěma běhy proto nelze přičíst výhradně síle vzduchu na čidle.

### Proč jsme vyřadili dodatečné tlumení

[Alternativní výpočet](v68-naraz/marin.html) používal menší ze dvou souhlasných sklonů (minmod) a při sbíhání proudů vyměňoval mezi sousedními objemy opačné impulsy úměrné druhé mocnině rozdílu rychlostí. Koeficient byl ¼. Špička P7 při 2,5 cm a 0,5 ms sice klesla na 3,62 kPa, ale chyba H2 při krocích do 1 a 0,5 ms dosáhla 31,72 a 32,22 mm. Proto jsme dali přednost rekonstrukci omezené na rozbíhající se proud. Varianta s tlumením zůstává pouze v [záznamech pokusu](v68-naraz/results.txt), v konečném kódu se nepoužívá.

### Kontroly a další postup

- [Testy přenosu](../../Tests/Core/TransportTests.cpp) počítají tlak a přítok v odvětraném sloupci pro 36 kombinací zaplnění, kroku, předchozího zaplavení a zapnutého či vypnutého přetlaku vzduchu. Vodorovný proud v osách X a Y v obou směrech kontroluje zachování hybnosti, omezení sklonu i rychlosti na třech stěnách proti ručnímu výpočtu.
- Prošlo 296 testů v sestavení Release, 41 testů v ladicím sestavení Debug a deset skupin s kontrolou paměti AddressSanitizer. Po sestavení pro UE 5.9 prošly bez vykreslování kontroly `FluidJendaVolume67`, `FluidJendaVolume68`, `FluidJendaVolume68Air`, `FluidJendaTank69` a `FluidJendaSmoke`. Tyto kontroly ověřují propojení se stávajícím projektem. Novou volbu ověřují přímo testy jádra a laboratoř.
- Sadu jsme počítali samostatně sestavenou verzí laboratoře. Opakování z konečného sestavení CMake na síti 2,78 cm s krokem do 1 ms se ve všech uložených hodnotách shodovalo od začátku až do 1,40 s. Na síti 3,33 cm s krokem do 1 ms jsme zopakovali celé dvě sekundy s volbou vypnutou i zapnutou. Všech 201 uložených řádků se shodlo s příslušným původním a novým záznamem. Porovnání časových řad ověřilo integrály a poloviny impulsu pro měření i deset původních a deset nových běhů na obou čidlech.
- Syntetická část [61 běhů](v68-celo/runs.txt) včetně přenosu tvaru po 60 periodách prošla. Z 14 běhů s měřením prošlo v oknech nárazu 7. Neprošly všechny čtyři běhy na síti 5 cm včetně hustšího vzorkování a všechny tři na síti 3,33 cm včetně pokusu s odvětráním. Původní interval P7 0,40–0,90 s neprošel ani v jednom z deseti základních běhů. Celá sada proto vrací kód 1.
- Další zkouška by měla současně měřit průtok přes horní hranu, polohu dopadající vrstvy a první smáčení P7. U stejné geometrie je potřeba oddělit vliv polohy hrany vůči buňkám od vlivu časového kroku. Pouhé zjemnění kroku na síti 2,5 cm zvýšilo špičku více než trojnásobně.
