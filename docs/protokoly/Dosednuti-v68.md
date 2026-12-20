# v68 · Dosednutí spodního rozhraní vodního listu

**Dílčí oprava.** V samostatných zkouškách se podařilo oddělit volný let, reakci překážky a tlak vzduchu. Při protržení hráze je příchod souvislé vody na P7 stále opožděný. Volba `--contact` je pokusná, výchozí režim jádra a [nádrž v69](../Nadrz-v69.md) se nezměnily.

[Graf P7 na všech sítích](v68-dosednuti/porovnani.html) · [Výsledky P5 až P8](v68-dosednuti/porovnani.csv) · [Stav při nástupu tlaku v experimentu](v68-dosednuti/prichod.csv) · [Časování](v68-dosednuti/casovani.csv) · [Opakování](../../Lab/Volume3D/README.md)

## Co se změnilo

- [Tlaková projekce](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Projection.cpp) rozlišuje odvětranou mezeru pod listem a uzavřenou vzduchovou kapsu. V původně suché buňce nad vodorovnou stěnou s otevřeným horním průřezem smí sbíhající se proud vyplnit ještě volný objem. Při zaplnění α a volném podílu buňky β je to (1 − α) β Δx³ ve výpočetních souřadnicích. Zbývající tok musí vyrovnat tlak. Pohyb vody dál určují omezené toky přes skutečné stěny buněk. Uzavřený plyn může předat tlak i bez dotyku vody.
- Když je nad mezerou plná vrstva, [rekonstrukce rozhraní](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Advection.cpp) na rovném dně určí sklon ze sousedních výšek. Původní odhad ze změny zaplnění ve svislém směru se při dosedání blížil nule a nakláněl rozhraní příliš strmě. Na složitějším rohu a při neúplné horní vrstvě zůstává původní místní odhad.
- Odhad reakce tenké vrstvy přes suchou část horní plochy se v nové variantě nepřičítá. U dosud suché mezery se první reakce ověří po přenosu skutečnou smáčenou částí sondy. Nad plně mokrou stěnou se při přenosu normálové hybnosti počítá také vzdálenost mezi středem první buňky a stěnou. U zaplnění v mezích zaokrouhlení se používá stejná hranice jako při zjišťování cesty vzduchu. Impuls kapek a tlak plynu se evidují odděleně.
- Na rozdíl mezi okamžikem zásahu a časem záznamu je potřeba pamatovat i tady. Porovnáváme konce intervalů. První dotyk šikmé vrstvy uvnitř buňky se odhaduje z jejího tvaru a zaplnění. Řešič nesleduje každou kapku samostatně.

## Kontrolované dopady

[Samostatné zkoušky](../../Tests/Core/TransportTests.cpp) používají nulovou tíži a zadanou svislou rychlost U. Pro počáteční mezeru h a tloušťku vody H má být čas zásahu h/U a tlakový impuls ρ H U. Značka ρ označuje hustotu vody. Dělení je 20, 22, 24, 26, 28, 30, 32, 36 a 40 buněk na metr, časové kroky 2 / 1 / 0,5 ms.

| Zkouška | Výsledek |
|---|---|
| [Krátké dosednutí](v68-dosednuti/Contact.csv) při volné výšce 100, 88 a 16 % buňky | 81/81, největší chyba impulsu 0,461 %, žádný předčasný impuls, zpoždění nejvýše jeden krok |
| Náklon ve čtyřech směrech na dělení 20, 32 a 40 | 12/12, správná strana prvního smáčení, bez předčasného zatížení |
| Odvětraná mezera a uzavřená kapsa při přibližování a vzdalování | 4/4, při otevřené mezeře nulový impuls, v uzavřené odpovídá lineárnímu modelu plynu |
| [Delší let](v68-dosednuti/Slab.csv) přes 25 a 75 mm při tloušťce vody 95 a 160 mm | 108/108 v mezích 15 % a 10 ms, největší chyba impulsu 14,04 %, času 4,5 ms |

Při delším letu je výsledek méně přesný, pokud tloušťka vrstvy vychází jen na několik buněk. Ve čtyřech případech na dělení 20 s vrstvou 95 mm přišel první impuls o 4 až 4,5 ms dřív. Časová mez 10 ms je kontrola této zkoušky, nikoli nová tolerance P7. U krátkého dosednutí se zkouší také zahození rozpracovaného kroku a shoda vybraných veličin při rozděleném i souvislém výpočtu bez vlivu čidla.


## Porovnání s experimentem MARIN

Výchozí řada pro porovnání je [pokus s izolovanými kapkami](Stopa-v68.md) s přesným objemem 0,671 m³. U všech 28 kombinací se změnila pouze volba kontaktu. Použili jsme stejné polohy sond, dělení, časové osy a [původní vyhodnocení](../../Tests/Reference/SurfaceChecks.py). V intervalu 0,90–1,40 s je změřený impuls na P7 92,983 Pa·s. Přijatelné rozmezí při ±15 % je přibližně 79,04 až 106,93 Pa·s.

| Řada | P7 dříve | P7 po úpravě | Celý náraz dříve | Celý náraz po úpravě |
|---|---:|---:|---:|---:|
| Hlavní | 3/10 | 4/10 | 3/10 | 3/10 |
| Mezilehlá | 10/12 | 12/12 | 10/12 | 12/12 |
| Krychlová | 3/6 | 2/6 | 2/6 | 1/6 |
| **Celkem** | **16/28** | **18/28** | **15/28** | **16/28** |

Do celého nárazu vstupují i tlak P1, hladiny H2 a H4 a zachování objemu. U dělení 36 a 24 ve všech směrech při 1 ms překročila chyba hladiny H2 mez 30 mm i přes vyhovující P7. Největší relativní změna objemu v nové řadě byla 8,14 × 10⁻¹². Původní D05 s oknem P7 od 0,40 do 0,90 s nesplnila ani jedna varianta v žádném běhu.

- Příliš malý impuls má dělení 32 × 20 × 32 při všech třech krocích, 40 × 40 × 40 při 0,5 ms a krychlové buňky při děleních 22 a 26 s krokem 1 ms. Příliš velký impuls má dělení 32 ve všech směrech při 1 ms, 36 při 0,5 ms a krychlové řady 20 a 30 při 1 ms. Uvedené kroky jsou horní meze. Například při dělení 40 vyšlo 82,31 Pa·s při 1 ms a 63,49 Pa·s při 0,5 ms.
- Medián nástupu tlaku se posunul z 1,285 na 1,300 s. V měření je nástup v 1,070 s. Za nástup považujeme konec prvního intervalu 10 ms, který dosáhne desetiny největšího změřeného impulsu za 10 ms. Do 1,20 s vychází v nové řadě nejvýše 7,96 Pa·s oproti měřeným 19,28 Pa·s.
- Střed zatížení vážený kladnými impulsy P5 až P8 je v měření na x = 758,9 mm. Medián odchylky se zhoršil z −37,7 na −45,5 mm. Jde o odhad ze čtyř sond. Samotná shoda celkového impulsu nevylučuje chybu času ani místa zásahu.
- Při 1,070 s ve 27 z 28 případů v obou řadách vychází sonda P7 suchá. V řezu nad ní má nejnižší buňka s alespoň 10 % vody v těchto případech stále kladnou svislou rychlost. Výjimkou je krychlová řada 20. V nové řadě je medián svislé rychlosti +0,277 m/s a podélné −1,132 m/s. Mediány okrajů této buňky jsou 58,75 a 90 mm nad deskou. Tyto hodnoty popisují vzorek rychlostního pole a interval výšek. Přesná poloha rozhraní ani původ vody z nich určit nejdou.
- Při dělení 32 × 30 × 32 a kroku do 1 ms vychází 95,74 Pa·s, při vynuceném odvětrání 97,70 Pa·s. Přímý příspěvek plynu k impulsu P7 je v tomto běhu nulový. Tlak v kapsách jinde může změnit pohyb vody.

### Pořadí nárazu na horní ploše

[Časy jednotlivých běhů](v68-dosednuti/poradi.csv) používají pro každou sondu desetinu jejího největšího **změřeného** impulsu za 10 ms. Prázdné pole označuje nedosažený práh. Medián časů zahrnuje jen běhy s dosaženým prahem. Impulsy zahrnují všechny běhy včetně záporných hodnot.

| Sonda | Nástup v měření | Medián s kontaktem | Práh dosažen | Měřený impuls | Medián s kontaktem |
|---|---:|---:|---:|---:|---:|
| P5 | 1,07 s | 1,29 s | 21/28 | 96,64 Pa·s | 0,00 Pa·s |
| P6 | 1,05 s | 1,34 s | 27/28 | 81,48 Pa·s | 14,47 Pa·s |
| P7 | 1,07 s | 1,30 s | 28/28 | 92,98 Pa·s | 91,08 Pa·s |
| P8 | 1,22 s | 1,28 s | 28/28 | 47,09 Pa·s | 168,42 Pa·s |

V měření se P8 zatíží o 150 ms později než P7. Ve 24 z 28 výpočtů s kontaktem přijde výrazný impuls nejprve na P8, v jednom současně a jen ve třech nejprve na P7. Také v dosavadní řadě je pořadí obrácené ve 23 případech. Společný posun časového počátku tuto chybu nemůže odstranit.

## Ověření a další postup

Při šesti porovnáních ukládání po 1 a 10 ms se shodují kroky, opakování i kontrolní řezy. Největší rozdíl integrovaných zatížení je pod 6 × 10⁻¹² Pa·s. Například při dělení 32 × 20 × 32 a kroku do 1 ms v nové řadě oba záznamy uvádějí 2 622 kroků, 68 opakování a 63,2502 Pa·s.

Prošlo 320/320 přenosných testů v sestavení Release, 65/65 vybraných testů v Debug a 27 skupin s kontrolou paměti AddressSanitizer. Sestavení UE 5.9 a pět kontrol včetně vzduchu a nádrže v69 prošly bez grafiky. Pokusnou fyziku jsme ověřovali v samostatné laboratoři. Kontroly UE pokrývají dosavadní výchozí režim. Srovnávací skript pro MARIN správně vrací kód 1 kvůli nesplněným mezím.

**P7 i D05 zůstávají otevřené.** V další zkoušce sledovat souvislý list od náběžné hrany ještě před časem 1,07 s. Oddělit vzestupnou a sestupnou větev podle směru toku, bilancovat objem a obě složky hybnosti v několika řezech nad P5 až P8 a ověřit tvar proti časově přiřazeným záběrům experimentu. Zvlášť prověřit, zda se při sloučení obou větví v hrubé buňce neztrácí dopředná rychlost. Zachovat kontrolní výpočet bez nové volby, obě okna i původní tolerance.
