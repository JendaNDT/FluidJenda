# v68 · Proud nad vzduchem, kapky a tlak na P7

[Interaktivní graf s řezem nad P7](v68-rozstrik/marin.html) · [Čas a špičky před úpravou a po ní](v68-rozstrik/porovnani.md) · [Výsledky](v68-rozstrik/results.txt) · [Běhy](v68-rozstrik/runs.txt) · [Další sítě](v68-rozstrik/overeni/vysledky.txt) · [Opakování pokusu](../../Lab/Volume3D/README.md)

**Všech pět původních hrubších běhů splnilo meze v okně nárazu. D05 zůstává otevřené.** Potřebují směrové zjemnění v rovině proudu. Při dalším dělení nádrže se objevuje podhodnocení tlaku a první výrazné zatížení má dál zpoždění. Volba `--spray` je proto pokusná. V nádrži v69 je vypnutá.

## Změna výpočtu

- [Přenos vody](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Advection.cpp) dosud rekonstruoval i velmi malý zbytek vody jako jednu vrstvu. Ta se mohla držet nahoře v buňce, zatímco obě vodorovné stěny měly rychlost dolů. U izolovaných stop pod hranicí aktivace kapaliny (10 % objemu) používáme jako minimum tok rovnoměrně rozptýlené vody. Podmínkou je pád přes obě otevřené stěny a nepřítomnost kapalné sousední buňky spojené průtočnou stěnou. Odečet dárci a přírůstek příjemci mají stejnou velikost, tok prochází omezením kapacity a používá se i pro hybnost. Nevytváříme novou vodu. Toto přiblížení nerozlišuje průměr ani dráhu jednotlivé kapičky.
- [Odhad zatížení](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Projection.cpp) rozlišuje přímé smáčení, přetlak vzduchu a odhad reakce tenké vrstvy. Dosud se poslední člen započetl i tam, kde proud přes suchou část přelétal. U vodorovné plochy s otevřenou mezerou nově odhadujeme, kolik vody zůstane nad původní buňkou po pádu těžiště vrstvy. Při vzdalování proudu od stěny tento příspěvek mizí. Přímý kontakt a uzavřenou kapsu počítáme stejně jako dříve.
- Je-li A smáčený podíl a C objemový podíl ve sloupci nad stopou, pro C > A odhadneme tloušťku nad suchou částí jako h = Δz (C − A)/(1 − A). Z výšky d = Δz − h/2 při rychlosti w směrem dolů dostaneme dobu letu t = 2d/(w + √(w² + 2gd)). Příspěvek vrstvy násobíme překryvem max(0, 1 − |u|t/Δx) × max(0, 1 − |v|t/Δy). Vzorec je místní odhad. Nepřesouvá impuls na sousední sondu ani v čase, nezpůsobí dřívější dopad. Samotné odečítání tlaku nemění pohyb vody.
- [Řez nad P7](../../Lab/Volume3D/SurfaceLab.cpp) počítá vrstvy s méně než 10 % vody před první hustší vrstvou. Součet výšek vody v nich zahrnuje i okraj rozhraní a numerické zbytky. Z řezu nelze určit počet fyzických kapek ani spojitost proudu ve třech rozměrech.

## Pět původních hrubších běhů

Použili jsme [měření SPHERIC 2](https://www.spheric-sph.org/tests/test-02) v nádrži [MARIN](https://www.math.rug.nl/~veldman/comflow/dambreak.html) a stejnou geometrii jako při [zkoušce hrany](Hrana-v68.md). Pro P7 v čase 0,90–1,40 s je referenční impuls **92,98 Pa·s**, mez relativní chyby je 15 %. Totéž procento platí pro čelní P1 v čase 0,30–0,65 s. Obě hladiny musí mít střední kvadratickou chybu nejvýše 30 mm v prvních dvou sekundách a relativní změna objemu musí zůstat do 10⁻⁶. Špička a čas prahu se posuzují zvlášť. Měření, polohu čidel, časový počátek a meze jsme neměnili.

| Příčný krok | Nejdelší krok | P7 před → po (Pa·s) | Chyba po | Špička po (Pa) | H2 / H4 po (mm) |
|---|---:|---:|---:|---:|---:|
| 5 cm | 2 ms | 113,26 → 87,83 | 5,54 % | 772 | 20,73 / 6,58 |
| 5 cm | 1 ms | 110,14 → 89,01 | 4,27 % | 968 | 21,08 / 6,66 |
| 5 cm | 0,5 ms | 97,84 → 81,10 | 12,78 % | 890 | 21,31 / 6,70 |
| 3,33 cm | 1 ms | 114,61 → 86,58 | 6,88 % | 958 | 21,13 / 6,64 |
| 3,33 cm | 0,5 ms | 116,98 → 93,86 | 0,94 % | 1 158 | 20,88 / 6,70 |

Při 5 cm a 0,5 ms se chyba zhoršila z 5,23 % na 12,78 %. Nejlepší shoda celkového impulsu při 3,33 cm a 0,5 ms má špičku o 29 % vyšší než naměřených 901 Pa. Všech pět běhů má Δx = Δz = 3,125 cm. **Bez zjemnění** vyšlo při 1 ms na krychlích 5 cm celkem 321,30 Pa·s a na krychlích 3,33 cm celkem 120,63 Pa·s. Ani jeden výsledek nevyhovuje.

## Proč správný impuls ještě neznamená správný dopad

U běhu 5 cm a 1 ms jsou v čase měřeného nástupu 1,07 s nad stěnou dvě téměř prázdné vrstvy. V čase 1,17 s zbývá jedna vrstva s ekvivalentem 1,91 mm vody. V 1,18 s je v buňce těsně u stěny 17,55 % vody, geometrické smáčení sondy je přitom stále nulové. Voda pokryje alespoň polovinu plochy sondy až v 1,39 s. Tyto veličiny lze procházet posuvníkem v grafu.

Ze součtu 89,01 Pa·s dává přímý kontakt 16,54, model vrstvy 72,47 a přetlak uzavřeného vzduchu 0 Pa·s. V pomocném výpočtu s přenosem kapek a starým odečtem vyšlo přibližně 109,2 Pa·s. **Většina zlepšení pochází z odhadu zatížení.** Do 1,20 s vyšlo pouze 3,28 Pa·s proti naměřeným 19,28 a dřívějším 6,14 Pa·s. První výrazné zatížení pěti hrubších běhů přichází v 1,18–1,19 s, tedy o 110–120 ms později. Původní interval 0,40–0,90 s zůstává neúspěšný ve všech deseti základních případech.

## Citlivost na síť a časový krok

[Ve druhém grafu](v68-rozstrik/overeni/marin.html) lze porovnat doplňkové běhy v tabulce i dvě původní krychlové sítě. V tabulce je Δx = Δz = 3,125 cm. Čísla uvádějí impuls P7 v Pa·s. Tučně jsou výsledky mimo toleranci. Zvolený postup jsme vyvíjeli podle měření MARIN včetně rozlišení 24 a 28 při 1 ms. Další příčné kroky 22 a 26 a změny časového kroku ukazují, jak se tatáž metoda chová mimo původní případy.

| Buněk na metr v Y | Šířka modelované překážky | 2 ms | 1 ms | 0,5 ms |
|---|---:|---:|---:|---:|
| 22 | 36,36 cm | **72,88** | **69,35** | **68,80** |
| 24 | 41,67 cm | 99,78 | 103,47 | 89,40 |
| 26 | 38,46 cm | 86,21 | 93,54 | **161,15** |
| 28 | 42,86 cm | 104,09 | 101,20 | **110,18** |

- [Počítaná šířka](../../Lab/Volume3D/SurfaceLab.cpp) se liší od skutečných 40 cm kvůli přiřazení celých buněk podle středu. Při 20 i 30 buňkách na metr vychází přesně. U 22 je překážka o 3,64 cm užší. Souběžně se mění poloha čidla uvnitř buňky, samotná šířka není prokázanou příčinou chyby.
- [Běh 26 při 0,5 ms](v68-rozstrik/overeni/marin-26-2000.csv) v 1,11 s krátce smočil 68 % sondy, v 1,13 s byla opět suchá. Od 1,23 s se smáčení drželo nad polovinou. Přímý kontakt přispěl 147,34 Pa·s, odhad vrstvy pouze 13,81 Pa·s. Další útlum vrstvy by tento případ nevyřešil.
- Na jemnějších sítích předchozí postup v okně nárazu vyhověl. Nový pokus při 36 buňkách na metr dává 70,31 a 73,73 Pa·s, při 40 buňkách 70,27 a 100,52 Pa·s v pořadí 1 a 0,5 ms. Jen poslední z těchto čtyř impulsů vyhověl. Současně má okamžitou špičku 4 567 Pa. Zpřesňování sítě zatím nevede ke spolehlivému přiblížení k měření.
- Odvětrání změnilo při 30 buňkách a 1 ms impuls z 86,58 na 90,78 Pa·s. V běhu 28 při 1 ms bylo přímo na P7 od vzduchu 1,77 Pa·s. Tlak v uzavřené kapse může změnit i pohyb jinde ve vodě. Model zatím neřeší proudění vzduchu podél otevřené mezery.

## Kontroly a závěr

- Z 61 běhů tvoří 47 syntetické kontroly a 14 měření včetně odvětrání a hustšího výstupu. Syntetická sada prošla. V okně nárazu vyhovělo 10 ze 14 měření. [Další kontroly](v68-rozstrik/overeni/runs.txt) přidaly 14 běhů, z nichž vyhovělo 7. U všech 28 výpočtů byla největší relativní změna objemu pod 10⁻¹⁰.
- Druhý běh 5 cm a 0,5 ms vytvořil totožné CSV. Po novém sestavení se při 5 cm a 1 ms reprodukovala stejná data se zapnutou volbou i předchozí data při jejím vypnutí. Při ukládání po 1 ms místo po 10 ms vyšlo 89,69 místo 89,01 Pa·s, okamžitá špička 1 616 místo 968 Pa. Častější výstup může změnit rozdělení podkroků.
- [Testy přenosu](../../Tests/Core/TransportTests.cpp) ověřují jednotlivé toky, objem, uzavřenou stěnu, spojení s hlavním proudem, směr letu a překryv při bočním pohybu, včetně protažené sítě. Tlak uzavřené vzduchové vrstvy se kontroluje s oběma nastaveními. Proud přes polici se oddělil nad vzduchem při obou rozlišeních. Prošlo 300 testů Release, 45 testů Debug, 12 skupin s kontrolou paměti AddressSanitizer a pět kontrol v Unreal Enginu 5.9 bez grafiky.
- Pro opakování viz [návod laboratoře](../../Lab/Volume3D/README.md). U doplňkových případů vycházej z [příkazů a protokolů](v68-rozstrik/overeni/runs.txt). Při vyhodnocení zachovej shodné okno nárazu, nevylučuj případy s pozdním dopadem.

**Další krok.** Nejdřív oddělit vliv zaokrouhlení šířky překážky od přenosu přes spodní okraj proudu. Při zachované geometrii sledovat současně polohu rozhraní a přenos hybnosti na P5 až P8. Před nasazením musí jedna metoda obstát i při změně kroku a rozlišení. Samotný souhlas celkového impulsu k tomu nestačí.
