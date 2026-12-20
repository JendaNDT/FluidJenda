# v68 · Rozlišení hrany a dopad na P7

[Interaktivní graf](v68-hrana/marin.html) · [Přímé porovnání](v68-hrana/porovnani.md) · [Úplné výsledky](v68-hrana/results.txt) · [Běhy](v68-hrana/runs.txt) · [Předchozí pokus](Naraz-v68.md) · [Jak zkoušky zopakovat](../../Lab/Volume3D/README.md)

**D05 zůstává otevřené.** Při příčném kroku 5 cm a časovém kroku do 0,5 ms klesla chyba impulsu P7 z 257,6 % na 5,2 %. Výrazné zatížení ale začíná o 110 ms později než při měření. Zejména u horní plochy překážky je nutné sledovat i průběh tlaku. Na obrázku jsou při stejném konečném čase vidět různé průběhy.

![Tlak a impuls P7 při dvou rozlišeních a časových krocích](Hrana-v68.svg)

## Co se změnilo

Pro [nádrž MARIN](https://www.math.rug.nl/~veldman/comflow/dambreak.html) používáme [měření SPHERIC 2](https://www.spheric-sph.org/tests/test-02). Voda teče ve směru osy X, výška je Z. Překážka má délku a výšku 16 cm. Poloha P7 je (0,733 m, 0,026 m, 0,165 m). Stavidlo se v modelu otevře okamžitě. Buňky přiřazujeme překážce podle polohy středu.

- Nová volba [`--crest`](../../Lab/Volume3D/SurfaceLab.cpp) zjemní celou rovinu proudu X/Z na alespoň 32 buněk na metr. To odpovídá zaokrouhlení požadavku pěti buněk na 16 cm nahoru. Počet buněk napříč nádrží se nemění. Volba zůstává pokusná, původní krychlovou síť lze dál spustit bez ní. Běžná nádrž v69 zůstává beze změny.
- [Tlakový výpočet](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Projection.cpp) a [viskózní přenos](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Advection.cpp) používají poměr s = Δy/Δx. Ve výpočetních souřadnicích dělíme příčnou polohu i rychlost číslem s. Objemový podíl a divergence se nemění. Příčná tlaková vazba i difuze dostávají faktor 1/s². V tlakové matici se přepočítá diagonála i obě sousední vazby. Pro posouzení délky kroku zůstávají rychlosti v souřadnicích sítě. Laboratoř hlásí fyzický objem a fyzickou mez rychlosti.
- Odečet sond, naměřená data, časová osa i meze zůstávají původní. Bez posunu nebo ořezu tlaku. Začátek zatížení odpovídá konci prvního 10ms intervalu s průměrem alespoň 86,27 Pa, tedy desetiny nejvyššího naměřeného průměru. Smáčení poloviny plochy je samostatný údaj ze simulace. Měření tlaku neurčuje přesný čas prvního dotyku vody.

### Cena a poloha hrany

| Příčný krok | Buňky v polovině nádrže před → po | Výška před → po (cm) | Poloha čela X před → po (cm) | Počáteční objem před → po (m³) |
|---|---:|---:|---:|---:|
| 5 cm | 16 000 → 41 200 | 15 → 15,625 | 85 → 84,375 | 0,6600 → 0,6703125 |
| 3,33 cm | 53 835 → 61 800 | 16,667 → 15,625 | 83,333 → 84,375 | 0,67833 → 0,6703125 |

Počet buněk v prvním případě narostl 2,58krát, ve druhém 1,15krát. Na zjemněné síti připadá na délku překážky šest buněk a na výšku pět. Hrana zůstává navázaná na síť a u 3,33 cm se čelo dokonce vzdálilo skutečné poloze 83 cm. Zaokrouhlení délky zásobníku mění počáteční objem při neměnné výšce 55 cm. Jmenovitý objem je 0,671 m³. Změnu počátečního objemu je třeba odlišit od chyby zachování vody během běhu.

## Co prošlo a co selhalo

V okně 0,90–1,40 s je naměřený impuls P7 **92,98 Pa·s**. Limit chyby impulsu na každém čidle je 15 %, střední kvadratická chyba hladin H2 a H4 smí být nejvýše 30 mm za dvě sekundy a relativní změna objemu nejvýše 10⁻⁶.

| Příčný krok | Nejdelší krok | P7 před → po (Pa·s) | Chyba po | H2 / H4 po (mm) | Výsledek |
|---|---:|---:|---:|---:|---|
| 5 cm | 2 ms | 328,23 → 113,26 | 21,80 % | 20,68 / 6,63 | mimo mez |
| 5 cm | 1 ms | 332,20 → 110,14 | 18,46 % | 21,10 / 6,65 | mimo mez |
| 5 cm | 0,5 ms | 332,53 → 97,84 | 5,23 % | 21,41 / 6,70 | vyhověl |
| 3,33 cm | 1 ms | 142,31 → 114,61 | 23,26 % | 21,12 / 6,66 | mimo mez |
| 3,33 cm | 0,5 ms | 122,98 → 116,98 | 25,81 % | 20,83 / 6,70 | mimo mez |

**Časový průběh.** Při 3,33 cm začíná zatížení o 10 ms dřív než před změnou (1,18 místo 1,19 s). Při kroku 0,5 ms se smáčení poloviny sondy posunulo z 1,47 na 1,37 s. Při 5 cm se původní předčasný nástup v 1,05 s naopak opozdil na 1,18 s. Naměřený práh je v 1,07 s. Na jemných sítích 2,78 a 2,5 cm se výpočet nemění, zpoždění zůstává 190–240 ms. U 3,33 cm se navíc při 1 ms zvýšila okamžitá špička z 1 013 na 1 522 Pa. Na P1 se při 5 cm a 2 ms zvýšila z 12 047 na 19 604 Pa.

**Proč ani úspěšný impuls nestačí.** Při 5 cm a 0,5 ms připadá do 1,20 s jen 4,86 Pa·s proti změřeným 19,28. Později přibylo 92,98 místo 73,70 Pa·s. Z celkových 97,84 Pa·s tvoří 80,90 příspěvek odhadu tenké vrstvy a 16,94 přímý kontakt. Přetlak uzavřeného vzduchu na P7 v tomto okně nepřispěl. U 3,33 cm a 1 ms dalo úplné odvětrání 117,40 místo 114,61 Pa·s. Model kapsy sám chybějící časný dopad nevysvětluje.

## Kontroly a rozhodnutí

- Z deseti základních běhů MARIN prošlo šest, z celkem čtrnácti včetně kontrol osm. Původní interval P7 0,40–0,90 s zůstává neúspěšný ve všech deseti základních bězích. Zkoušky s předepsaným pohybem, kanálem, pádem a proudem nad hladinou prošly. U všech 14 měření byl relativní drift objemu pod 10⁻¹⁰.
- [Další dvě sítě](v68-hrana/overeni/vysledky.txt) po volbě metody, obě při 1 ms, nevyhověly. Při 24 příčných buňkách na metr vyšel impuls 132,08 Pa·s (chyba 42,05 %), při 28 buňkách 129,97 Pa·s (39,77 %). Obě měly přijatelné hladiny a P1. Nejde o prokázanou konvergenci. [Příkazy](v68-hrana/overeni/runs.txt) používají stejný formát jako hlavní matice.
- Druhý nezávislý běh 20/2000 vytvořil totožné CSV. U 20/1000 se při ukládání po 1 ms místo po 10 ms změnil impuls P7 ze 110,14 na 109,68 Pa·s. Změna výstupní frekvence může ovlivnit rozdělení podkroků.
- U všech základních a odvětraných běhů se 32 a více buňkami na metr jsou datové řádky shodné s [předchozím během](v68-celo/runs.txt). V běžném výpočtu se žádná tlaková konstanta ani pravidlo pro smáčení nepřelaďuje podle čidla. Zkouška s přidaným lokálním útlumem u hrany sice uspíšila nástup zatížení, ale příliš zvýšila impuls. Zůstala mimo kód.
- [Analytické testy](../../Tests/Core/TransportTests.cpp) ověřují příčný tlakový rozdíl, viskozitu v obou směrech, hydrostatiku i odmítnutí nepodporovaných režimů. Prošlo 297 testů Release, 42 testů Debug, 11 skupin s kontrolou paměti AddressSanitizer a pět kontrol v UE 5.9 bez grafiky. Tyto kontroly ověřují chování programu. Přesnost vůči experimentu posuzujeme samostatně.

**Další krok.** Změřit v řezu nad překážkou spodní okraj souvislého proudu a podíl oddělených kapek. V pokusném řezu při 1,05 s nad souřadnicí X čidla a u roviny symetrie na sítích 36 a 40 buněk na metr byly mezi překážkou a první buňkou s alespoň 10 % vody tři téměř prázdné vrstvy. Je nutné rozlišit přenos tlaku vzduchem od skutečného návratu vody. Další zkouška by měla držet stěny v přesné fyzické poloze i při změně dělení a porovnat současně P5 až P8. Pět vrstev zatím není obecné doporučení pro produkční simulaci.
