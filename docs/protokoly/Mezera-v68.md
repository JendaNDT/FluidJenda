# v68 · Tlak vody a vzduchu v mezeře u překážky

[Porovnání průběhů](v68-mezera/marin.html) · [Číselné výsledky](v68-mezera/results.txt) · [Parametry a diagnostika](v68-mezera/runs.txt) · [Jak zkoušky zopakovat](../../Lab/Volume3D/README.md) · [Předchozí výpočet](Kontakt-v68.md)

**Na sítích 2,78 a 2,5 cm splnil impuls P7 při obou časových krocích mez 15 %.** Na síti 2,5 cm vyšlo 102,72 Pa·s při kroku do 1 ms a 86,73 Pa·s při kroku do 0,5 ms. Chyba je 10,47 % a 6,72 %. Na obou nejjemnějších sítích prošel také P1, obě výšky hladiny a objem. U H2 je rezerva malá. Největší chyba RMS na těchto sítích činí 29,11 mm při limitu 30 mm.

[Předchozí protokol](Kontakt-v68.md) uváděl na síti 2,5 cm menší chyby 4,90 % a 3,00 %. Nový výpočet lépe popisuje stlačení uzavřené mezery a přesněji určuje velmi tenké řezy. Shoda s jedním měřením se tím nezlepší při každém rozlišení. Například na síti 3,33 cm při kroku do 0,5 ms je chyba 19,26 % a při 5 cm přesahuje 225 %. Neprokázali jsme tedy obecnou nezávislost výsledku na síti a kroku.

## Co měříme

P1 je čidlo na čele překážky a P7 na její horní ploše. Tlakový impuls je časový integrál přetlaku. Dva průběhy proto mohou mít stejný impuls a přitom jinou špičku i dobu dopadu. Čidlo v simulaci pokrývá čtverec o straně jedné buňky. Jeho skutečná plocha i poloha hran překážky vůči mřížce se při zjemnění mění.

Pro [D05](../Plan-3D.md) se používá stejný archiv [SPHERIC 2](https://www.spheric-sph.org/tests/test-02) a beze změny [výpočet chyb](../../Tests/Reference/SurfaceChecks.py). Ten ověřuje kontrolní součet archivu. Referenční impuls P1 je 1 640,34 Pa·s v intervalu 0,30–0,65 s a P7 je 92,98 Pa·s v intervalu 0,90–1,40 s. Mez relativní chyby je pro každý impuls 15 %. Pro obě výšky hladiny H2 a H4 je mez střední kvadratické chyby (RMS) 30 mm v prvních dvou sekundách. Maximální relativní odchylka objemu smí být 10⁻⁶. Časy ani nuly snímačů se nedorovnávají.

| Síť (cm) | Krok do (ms) | H2 / H4 RMS (mm) | Chyba P1 | Kontakt P7 (Pa·s) | Film P7 (Pa·s) | Celkem P7 (Pa·s) | Chyba P7 |
|---|---|---|---|---|---|---|---|
| [5](v68-mezera/marin-20-500.csv) | 2 | 23,84 / 8,88 | 19,15 % | 290,48 | 14,12 | 304,60 | 227,58 % |
| [5](v68-mezera/marin-20-1000.csv) | 1 | 24,06 / 8,90 | 19,65 % | 289,68 | 13,89 | 303,56 | 226,47 % |
| [5](v68-mezera/marin-20-2000.csv) | 0,5 | 24,62 / 8,95 | 19,89 % | 288,78 | 14,03 | 302,81 | 225,66 % |
| [3,333](v68-mezera/marin-30-1000.csv) | 1 | 16,00 / 6,31 | 10,10 % | 75,22 | 31,63 | 106,85 | 14,92 % |
| [3,333](v68-mezera/marin-30-2000.csv) | 0,5 | 15,64 / 6,35 | 10,26 % | 82,27 | 28,62 | 110,89 | 19,26 % |
| [3,125](v68-mezera/marin-32-1000.csv) | 1 | 25,83 / 7,09 | 8,77 % | 65,21 | 33,03 | 98,24 | 5,65 % |
| [2,778](v68-mezera/marin-36-1000.csv) | 1 | 16,97 / 6,96 | 6,99 % | 90,81 | 12,40 | 103,21 | 11,00 % |
| [2,778](v68-mezera/marin-36-2000.csv) | 0,5 | 16,11 / 6,97 | 7,19 % | 71,78 | 20,83 | 92,62 | 0,39 % |
| [2,5](v68-mezera/marin-40-1000.csv) | 1 | 28,93 / 6,85 | 5,73 % | 84,28 | 18,43 | 102,72 | 10,47 % |
| [2,5](v68-mezera/marin-40-2000.csv) | 0,5 | 29,11 / 6,86 | 5,98 % | 59,60 | 27,13 | 86,73 | 6,72 % |

## Jak počítáme velmi tenký řez

Při přenosu vody se objem uvnitř buňky určuje řezem rovinou. Je-li jedna složka řezu z velmi malá, rozdíl téměř stejných krychlí t³ − (t − z)³ ztrácí přesnost. Nepřesný výsledek může stále ležet v povoleném intervalu. Pouhá kontrola rozsahu ho proto nezachytí. Pro z < t v této části výpočtu nyní používáme součin z [3t(t − z) + z²] a z krátíme ještě před dělením. Pro t ≤ z se násobí malé bezrozměrné poměry.

Nová zkouška přenosu tenkým řezem vyžaduje chybu pod 10⁻¹⁰. V jednom případě vyšel před úpravou podíl přibližně 0,202495 místo 0,202500. Změna působí při každém toku přes stěnu buňky, tedy i daleko od čidla. Dopad na časování vlny a na číselné výsledky může být mnohem větší než chyba jediného řezu.

## Co dělá vzduch

[Projekce tlaku](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Projection.cpp) rozlišuje tři situace.

1. **Odvětraná mezera.** Má-li vzduch průchod k hornímu okraji, jeho přetlak je nula. Při částečném smáčení se stále používá geometrický odhad zatížení filmem. Tento odhad sám nemění rychlost vody.
2. **Společná kapsa.** Oblast s alespoň jednou vzduchovou buňkou s podílem vody α pod 0,1 sdílí jeden tlak. Do jejího objemu teď vstupuje i volná část propojených smíšených buněk. Starý tlak se váží objemem vzduchu. Při spojení jedné prázdné a jedné napůl zaplněné buňky s tlaky 90 a 30 Pa proto vyjde 70 Pa.
3. **Uzavřená mezera tenčí než buňka.** Pokud už kapsa nemá vlastní tlakovou buňku, [geometrická rekonstrukce rozhraní](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Advection.cpp) hledá úplně suchou stěnu pod souvislou vodní vrstvou. Přítok může stlačit zbylý vzduch. Pro malou změnu objemu platí Δp = −K ΔV / V, kde K = 141 855 Pa je objemový modul vzduchu. Změna tlaku vstupuje do rovnice vody i do kontroly objemového toku. Tlak tedy ovlivní pohyb i bez připojené sondy. Každý takový sloupec se počítá samostatně, bez proudění vzduchu mezi sloupci.

Při přesunu rozhraní mezi těmito případy se uchová tlak i informace o těsnící vrstvě. Souvislá vrstva může dál těsnit, dokud podíl vody neklesne pod polovinu. Dřívější zaplavení buňky brání tomu, aby drobná chyba objemu vytvořila novou místní vzduchovou mezeru. Samo o sobě neblokuje boční únik vzduchu. Tuto odlišnost ověřuje zkouška s jediným bočním průchodem. Varianta, která všechny dříve plné buňky považovala za těsnění, dala při 2,78 cm a 1 ms na P7 celkem 112,11 Pa·s, z toho 107,02 Pa·s ze vzduchu. Proto byla vyřazena.

Pro smáčený podíl plochy A a podíl vody C ve sloupci nad stejným výřezem čidla se přímo přičítá A krát tlak na stěně. Na suchý zbytek působí přetlak plynu. Je-li za buňkou další voda, k filmu patří jen max(C − A, 0) krát rozdíl tlaku vody v buňce a přetlaku plynu. Stejná síla se tak nezapočte dvakrát. U vrstvy pod prahem aktivace se smáčení měří i při vypnuté gravitaci.

### Stejný pokus s vypnutým přetlakem

| Síť (cm) | Vzduch zapnutý (Pa·s) | Odvětráno (Pa·s) | Rozdíl (Pa·s) |
|---|---|---|---|
| [3,333](v68-mezera/vent-30-1000.csv) | 106,852 | 106,833 | 0,019 |
| [2,778](v68-mezera/vent-36-1000.csv) | 103,213 | 103,213 | 0,000 |
| [2,5](v68-mezera/vent-40-1000.csv) | 102,715 | 102,715 | 0,000 |

Rozdíl je impuls se vzduchem po odečtení odvětrané varianty. V celém intervalu dopadu na P7 byl přímý příspěvek uzavřeného vzduchu u čidla ve všech deseti základních bězích nulový. Na obou nejjemnějších sítích při kroku 1 ms se první uzavřená kapsa v nádrži objevila až po konci intervalu. Na síti 3,33 cm se změna tlaku jinde v nádrži projevila na P7 nepřímo přes pohyb vody. Hlavní roli při dopadu na P7 zde hraje geometrie smáčení a přenos zatížení přes film. Toto měření samo o sobě nepotvrzuje správnost modelu zachyceného vzduchu. Ten ověřujeme zvlášť na uzavřené a odvětrané vrstvě.

## Co zůstává otevřené

**Původní interval P7 0,40–0,90 s** má referenci 2,991 Pa·s. Z 500 měření v tomto okně vychází průměr 5,98 Pa se směrodatnou odchylkou 19,72 Pa. V prvních 0,30 s je průměr 6,07 Pa. Simulace dává v původním okně prakticky nulu a relativní chyba zůstává 100 %. To odpovídá signálu blízkému pozadí, jeho původ ale bez další kalibrace čidla nelze určit. Výchozí test stále vrací kód 1.

**Krátké tlakové špičky a čas dopadu.** Polovina impulsu přichází o 70 až 80 ms později. Okamžitá maxima tlaku rostou při zmenšování kroku. I po zprůměrování za 10 ms jsou příliš vysoká. Podle těchto maxim nelze spolehlivě navrhovat pevnost překážky.

| Síť a krok | Maximum P7 (Pa) | Nejvyšší průměr za 10 ms (Pa) | Polovina impulsu P7 (s) |
|---|---|---|---|
| Měření | 901 | 863 | 1,28 |
| 2,778 cm · 1 ms | 11825 | 1938 | 1,35 |
| 2,778 cm · 0,5 ms | 18134 | 1496 | 1,36 |
| 2,5 cm · 1 ms | 23542 | 2755 | 1,35 |
| 2,5 cm · 0,5 ms | 37490 | 2557 | 1,35 |

K ověření okamžitých maxim ještě chybí přesnější popis úniku plynu v tenké vrstvě, geometrie hran a odezvy měřicí plochy. Na citlivost má vliv i čas otevření brány. Zkouška s jediným experimentem použitým během vývoje nestačí k nezávislému ověření modelu.

## Kontroly

- [Testy jádra](../../Tests/Core/TransportTests.cpp) porovnávají uzavřenou mezeru s řešením jednoho implicitního kroku. Pro výšku vzduchu H, počáteční rychlost směrem ke stěně U a plošnou hmotnost diskrétního sloupce M = 1,5 ρ Δx je nový přetlak (p₀ H + K Δt U) / (H + K Δt² / M). Ve 40 kombinacích test mění dobu kroku, směr pohybu, tloušťku mezery i počáteční tlak. Kontroluje také objem vody, obě orientace os X a Y, odvětrání, přechod přes α = 0,1, odmítnutí kroku a shodu běhu se sondou a bez ní.
- Nezávislou kontrolou je kmitání malého vodního pístu na vrstvě vzduchu vysoké 5 cm při M = 150 kg/m². Po 11 ms má být přetlak 20,5946 Pa. Při krocích 0,5 / 0,25 / 0,125 ms vyšlo 19,5509 / 20,0661 / 20,3291 Pa. Chyba klesá z 5,07 % přes 2,57 % na 1,29 %. Při nejkratším kroku vyšel impuls 0,141403 oproti 0,141307 Pa·s.
- [Obnova nádrže](../../Source/FluidJendaLab/Public/TankCheckpoint.h) používá pro dřívější zaplavení druhý bit existujícího slova příznaků. Velikost záznamu se nemění. Starší soubory mají nový bit nulový. Starší verze programu nemusí nové soubory přečíst. [Zkouška filmu](../../Tests/Core/TankFilmTests.cpp) kontroluje oba příznaky při obnově snímků. Samostatně prošlo načtení záznamů původního formátu ze snímků 0, 10, 30 a 59 a pokračování ze současného formátu se shodným následujícím snímkem.
- Prošlo všech 296 testů v sestavení Release, 41 testů v ladicím sestavení Debug a deset skupin s kontrolou paměti AddressSanitizer. Po sestavení modulu pro UE 5.9 prošly bez vykreslování kontroly `FluidJendaVolume67`, `FluidJendaVolume68`, `FluidJendaVolume68Air`, `FluidJendaTank69` a `FluidJendaSmoke`.
- [Celá sada](../../Tools/surface_cases.py) s volbou `--air-control` obsahuje 61 běhů. Syntetická část včetně přenosu tvaru po 60 periodách prošla. V oknech nárazu prošlo všech pět kontrolních běhů z minulého protokolu na sítích 3,33 až 2,5 cm. V rozšířeném porovnání prošlo 9 ze 14 běhů včetně tří odvětraných kontrol. Neprošly tři kroky na síti 5 cm, dodatečné vzorkování na téže síti a běh na síti 3,33 cm s krokem do 0,5 ms. Celá matice proto vrací kód 1. Při opakování na síti 2,78 cm s krokem do 1 ms se shodly všechny uložené hodnoty od začátku do konce okna nárazu (1,40 s).
