# v68 · Tenká vrstva vody a zachycený vzduch

[Graf MARIN](v68-kontakt/marin.html) · [Číselné výsledky](v68-kontakt/results.txt) · [Příkazy a diagnostika](v68-kontakt/runs.txt) · [Spuštění](../../Lab/Volume3D/README.md) · [Minulá verze](Opravy-v68.md)

**Chyba impulsu P7 na síti 2,5 cm klesla při kroku 1 ms z 18,29 % na 4,90 % a při 0,5 ms z 28,62 % na 3,00 %.** V obou případech se do 15 % vešel také P1. Rozhodující změnou je přenos zatížení přes vrstvu vzduchu tenčí než buňka. V okně prvního dopadu výpočet u P7 nezjistil uzavřenou kapsu rozlišenou mřížkou.

Tento výsledek má omezený rozsah. Ověřená veličina je časový integrál přetlaku. Polovina impulsu P7 přichází asi o 70 ms později a krátké špičky jsou výrazně nadhodnocené. Pro dimenzování překážky podle okamžitého maxima je model nevhodný.

## Co se změnilo

### Kontakt u stěny

[Rekonstrukce rozhraní](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Advection.cpp) používá pro stejnou část čidla dva průniky s rovinou PLIC. První dává smáčený podíl plochy A, druhý objemový podíl C ve sloupci vysokém Δx přímo nad touto plochou. Pro vodu přicházející od protější stěny buňky může být C větší než A. V předchozím výpočtu přitom projekce už měnila hybnost vody, ale čidlo na suché části hlásilo nulu.

- Přímý kontakt přispívá hodnotou A krát přetlak na stěně. Při překrytí sondy několika stěnami se sčítají příspěvky vážené plochou průniku.
- Je-li v následující vrstvě aktivní voda, použije se na nepokryté části příspěvek max(C − A, 0) krát přetlak ve smíšené buňce. Jde o aproximaci přenosu reakce přes nerozlišený film. Tato část ovlivňuje odečet sondy. Proudění vzduchu uvnitř tak malé mezery se samostatně neřeší. Vzorec nezávisí na názvu sondy, čase nárazu ani referenční hodnotě.
- Klidná vrstva na dně s α pod prahem 0,1 nese vlastní tíhu i bez samostatné tlakové neznámé. Gravitace už nezrychluje její nehybnou horní stěnu směrem do dna.

### Uzavřená kapsa

[Tlaková projekce](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Projection.cpp) spojuje průchodné vzduchové buňky přes otevřené stěny. Spojení s horní vrstvou znamená odvětrání. Každá oddělená oblast s alespoň jednou vzduchovou buňkou pod prahem aktivace vody má jednu tlakovou neznámou. Ta vstupuje do stejné symetrické soustavy jako voda. Přetlak působí zpět na rychlosti kapaliny a na suché stěny uvnitř kapsy.

Pro malou změnu objemu platí Δp = −K ΔV / V. Použitý objemový modul je K = 1,4 × 101 325 Pa. Diskrétní člen na diagonále má velikost V* ρ Δx² / (K Δt²), kde V* označuje součet plynných podílů vzduchových buněk. Člen s minulým tlakem vstupuje na pravou stranu. Při spojení oblastí se tlak průměruje podle objemu. Po odvětrání je přetlak nulový. Stav patří zkušebnímu snímku, odmítnutý krok nemění potvrzené tlaky. Jde o linearizovaný model s rovnoměrným tlakem v kapse. Neřeší teplotní pole, rychlosti uvnitř plynu ani přesnou bilanci plynu při rozpadu rozhraní pod rozlišení mřížky.

**Rozlišení uzavřeného prostoru je podstatné.** V pokusné variantě, kde k utěsnění stačilo α ≥ 0,1, vyšel na síti 2,5 cm při 1 ms impuls P7 přibližně 198 Pa·s. Při prahu 0,9 to bylo 144 Pa·s. Obě pravidla připisovala vzduchu téměř celý náraz. Pokud se naopak při každém malém pohybu původně plné buňky okamžitě obnovilo větrání, ztratil tlak i souvislý vodní píst. Proto nová bariéra vyžaduje plnou buňku s tolerancí zaokrouhlení 10⁻¹². U již vzniklé kapsy vodní stěna těsní do poklesu α pod 0,5. Jde o numerické pravidlo ověřené na pístu a otevření stavidla. Skutečnou těsnost tenké vodní blány nelze odvodit jen z objemových zlomků.

## D05 · Experiment MARIN

[Geometrie ComFLOW](https://www.math.rug.nl/~veldman/comflow/dambreak.html) a [měření SPHERIC 2](https://www.spheric-sph.org/tests/test-02) jsou shodné s [původním protokolem](Povrch-v68.md). Archiv v1.1, list `Experimental_data`, ověření SHA-256, 2 000 vzorků v prvních dvou sekundách, rozteč přibližně 1 ms. Výšky jsou v metrech, tlaky v Pa. Čas se neposouvá, pozadí se neodečítá. Otevření brány je okamžité. Přesná nejistota času otevření a rozměr čidel nejsou v použitých časových řadách. Výpočetní stopa čidla má stranu Δx a překážka je zarovnána na mřížku.

[Vyhodnocení](../../Tests/Reference/SurfaceChecks.py) zachovává všechny předchozí intervaly. Pro P1 je reference 1 640,34 Pa·s v 0,30–0,65 s. Pro P7 se v tabulce používá okno dopadu 0,90–1,40 s s referencí 92,98 Pa·s, zveřejněné již před touto úpravou. Pro stejná data se porovnávaly různé varianty modelu. Výsledek proto potřebuje ověření i na jiném experimentu.

| Δx (cm) | Max. Δt (ms) | H2 / H4 RMS (mm) | P1 chyba | P7 kontakt (Pa·s) | P7 film (Pa·s) | P7 celkem (Pa·s) | P7 chyba |
|---|---:|---:|---:|---:|---:|---:|---:|
| 5 | 2 | 24,22 / 8,97 | 19,15 % | 289,39 | 14,02 | 303,41 | 226,30 % |
| 5 | 1 | 24,06 / 8,90 | 19,65 % | 289,71 | 13,86 | 303,57 | 226,48 % |
| 3,33 | 1 | 15,89 / 6,31 | 10,10 % | 70,31 | 33,13 | 103,44 | 11,25 % |
| 2,78 | 1 | 16,90 / 6,96 | 6,98 % | 84,28 | 13,28 | 97,56 | 4,92 % |
| 2,78 | 0,5 | 16,09 / 6,97 | 7,22 % | 73,80 | 15,51 | 89,31 | 3,95 % |
| 2,5 | 1 | 29,23 / 6,84 | 5,73 % | 75,97 | 21,56 | 97,54 | 4,90 % |
| 2,5 | 0,5 | 29,22 / 6,87 | 5,99 % | 66,37 | 23,82 | 90,19 | 3,00 % |

Na síti 2,78 cm se v nádrži poprvé zaznamenala rozlišená kapsa v intervalu končícím v 1,51 s při kroku 1 ms a v 1,43 s při 0,5 ms. Na síti 2,5 cm to bylo v 1,53 s pro oba kroky. Všechny tyto události jsou za koncem hodnoceného okna. Příspěvek rozlišeného plynu k P7 v tabulce je nulový. Samotné zlepšení impulsu P7 tedy nedokazuje správnost modelu kapes.

**Původní interval P7 0,40–0,90 s** obsahuje zejména pozadí měření. Integrál je 2,991 Pa·s, simulace dává prakticky nulu a relativní chyba zůstává 100 %. Tato kontrola stále vrací kód 1. S volbou `--impact` projde pět běhů na sítích 3,33 až 2,5 cm. Celá matice včetně hrubé sítě a jejího rychlejšího odečtu vrací kód 1. Meze 15 % pro oba impulsy a 30 mm pro obě výšky se nezměnily.

### Časový průběh na nejjemnější síti

| Signál | Špička P1 (Pa) | Špička P7 (Pa) | Nejvyšší průměr P7 za 10 ms (Pa) | Polovina impulsu P7 (s) |
|---|---:|---:|---:|---:|
| Měření | 11 239 | 901 | 863 | 1,28 |
| [Krok do 1 ms](v68-kontakt/marin-40-1000.csv) | 13 573 | 23 729 | 2 684 | 1,35 |
| [Krok do 0,5 ms](v68-kontakt/marin-40-2000.csv) | 17 196 | 37 797 | 2 605 | 1,35 |

Špička P7 se proti [minulé verzi](Opravy-v68.md) zvýšila ze 17,0 na 23,7 kPa a z 27,9 na 37,8 kPa. Přepnutí na maxima v grafu ukazuje nejvyšší hodnotu mezi všemi přijatými podkroky za každých 10 ms. Přepnutí na impuls ukazuje narůstající integrál přes stejné intervaly bez vyhlazení nárazu. Načasování poloviny impulsu se udává na konci prvního 10ms intervalu, kde součet dosáhl poloviny celku.

## Testy

- [Vzduch a film](../../Tests/Core/TransportTests.cpp) pokrývají stlačení i expanzi, dvě oddělené komory, propojení s atmosférou, tenký průchod, rušení pokusu, paměť předchozího tlaku a otevření bočního stavidla. Test filmu mění tloušťku mezery i krok a kontroluje tlak klidné vody od 0,2 mm, nulovou rychlost a suché dno.
- Samostatný píst s plošnou hmotností 100 kg/m², hloubkou plynu 0,2 m a počáteční rychlostí 0,001 m/s má při malých výchylkách frekvenci ω = √(K / (H M)). V čase 18 ms dává analytické řešení tlak 8,409 Pa. Pro kroky 1, 0,5 a 0,25 ms vychází 7,889, 8,144 a 8,276 Pa. Relativní chyba klesá z 6,19 % přes 3,15 % na 1,59 %.
- Znovu proběhlo 55 scénářů. Syntetická kontrola prošla včetně 60 period posunu a rotace, kanálu, pádu a odděleného proudu. [Výstup po 1 ms](v68-kontakt/sensor-20-1000.csv) slouží ke kontrole četnosti odečtu. Všechny běhy mají původní časovou osu.
- Windows, MSVC 19.52, Release 293/293, Debug 38/38 prostorových testů, deset skupin pod AddressSanitizerem, inventura a krátký profil. UE 5.9 sestavil FluidJendaLabEditor Win64 Development. Režim `-FluidJendaSmoke -NullRHI -NoSound` potvrdil i nový test pístu `FluidJendaVolume68Air PASS`. Experiment MARIN se vyhodnocuje zvlášť.

Další fyzikální ověření by mělo použít nezávislý záznam s časem otevření, rozměrem a frekvenční odezvou čidel. Pro ověření špiček je potřeba vyřešit pohyb plynu v mezeře i zpětnou vazbu filmu na kapalinu a zkontrolovat citlivost na geometrii překážky.
