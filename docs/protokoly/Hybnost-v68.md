# v68 · Hybnost a dráha souvislého proudu

**Impuls P7 vyhověl na všech deseti hlavních kombinacích. Přes všechny řady dál vyhovuje 18 z 28.** Na některých mezilehlých sítích se výsledek zhoršil. Celý náraz splnilo 15 z 28 běhů, původní D05 žádný. Volba `--momentum` zůstává pokusná a vypnutá. [Nádrž v69](../Nadrz-v69.md) tím nemění chování.

[Interaktivní graf P7](v68-hybnost/porovnani.html) · [P5 až P8 a hladiny](v68-hybnost/porovnani.csv) · [Pořadí nárazu](v68-hybnost/poradi.csv) · [Řez v 1,07 s](v68-hybnost/prichod.csv) · [Časování](v68-hybnost/casovani.csv) · [Opakování](../../Lab/Volume3D/README.md)

## Tlak a pohyb

Pro vodu v letu musí být při zanedbání odporu vzduchu celková vodorovná hybnost stálá. Svislá se mění o tíhu krát čas. Vnitřní tlak může měnit tvar i jednotlivé rychlosti. Dřívější [tlaková projekce](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Projection.cpp) používala na volném rozhraní odhad vzdálenosti k hladině. [Přenos hybnosti](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Advection.cpp) váží rychlost podle hmotnosti vody na obou stranách stěny. Tyto dva postupy dávaly u částečně naplněných buněk rozdílné impulsy i bez vnějších sil.

- U vnitřní stěny nově působí rozdíl tlaků krát otevřená plocha na polovinu vodní náplně z každé sousední buňky. Hmotnost je úměrná součinu zaplnění α a volné části buňky β. Stejná váha se používá při řešení tlaku i opravě rychlosti. Při součtu přes rozhraní volně letící vody se vnitřní tlakové síly vyruší.
- Pokud opačnou stěnu buňky uzavírá pevná překážka, při výpočtu tlaku se celá náplň té buňky přiřadí první otevřené stěně v daném směru. Zatížení na překážce se pak odečítá přímo. Dodatečná extrapolace by znovu započetla část stejného impulsu. Předběžná varianta s poloviční náplní u stěny nevyhověla zkoušce stlačeného vzduchu a byla vyřazena.
- Skutečné smáčení, přijatý objem a samostatný tlak plynu se stále kontrolují podle [předchozího pokusu](Dosednuti-v68.md). Zachování hybnosti celého volného útvaru samo nezaručuje správnou dráhu každé části listu po odtržení od hrany. U stěny působí také odpor, reakce překážky a případně tlak vzduchu.

## Samostatné zkoušky

[Testy](../../Tests/Core/TransportTests.cpp) počítají těžiště a průměr rychlosti vážený hmotností. Od počátečního diskrétního stavu je očekávaný posun (u₀ t, w₀ t − g t²/2) a rychlost (u₀, w₀ − g t). Hodnotíme největší absolutní chybu za celou dobu, po 10 ms. Vrh v řezu má délku listu 240 mm, tloušťku 120 mm, základní rychlosti ±0,7 a 1,2 m/s, zrychlení 9,81 m/s². Zkoušíme rovnoměrný pohyb i počáteční gradient rychlosti ±2 s⁻¹, který vyvolá zásah tlakové projekce. Tři dělení 20, 32 a 40 buněk/m, tři kroky 2, 1 a 0,5 ms a oba směry dávají 54 kombinací.

| Největší chyba v 54 vrzích | [Před úpravou](v68-hybnost/SheetBefore.csv) | [Po úpravě](v68-hybnost/Sheet.csv) |
|---|---:|---:|
| Podélná rychlost | 0,00118 m/s | pod 2 × 10⁻¹⁵ m/s |
| Svislá rychlost | 0,01644 m/s | pod 5 × 10⁻¹⁵ m/s |
| Podélná poloha těžiště | 3,07 mm | 2,05 mm |
| Výška těžiště | 6,72 mm | 4,33 mm |

- [Šest prostorových vrhů](v68-hybnost/Sheet3D.csv) zahrnuje rotaci, smyk, změnu směru i protažení příčné osy 1, 1,25 a 2. Během 0,10 s byla největší chyba složky rychlosti pod 2 × 10⁻¹⁵ m/s a polohy 2,40 mm. Po stranách je rezerva pro rozptýlený okraj. Podíl vody v krajních buňkách jsme kontrolovali samostatně.
- [Krátké dopady](v68-hybnost/SheetContact.csv) vyhověly v 81/81 případech. Impuls se v přesnosti výpisu shoduje s hmotností na jednotku plochy krát rychlost. Prošlo i 12 náklonů, čtyři případy odvětrání a stlačení a tři klidové tlaky nad oříznutým dnem.
- [Delší lety](v68-hybnost/SheetSlab.csv) vyhověly ve 108/108 případech. Největší chyba impulsu klesla ze 14,04 % na 2,16 % po zaokrouhlení nahoru. Na nejhrubší síti zůstává předčasný nástup až o 4,5 ms. Tato zkouška připouští 10 ms a 15 %, pro novou variantu kontroluje navíc chybu impulsu pod 3 %.

## Náraz na překážku MARIN

Měření P7 od 0,90 do 1,40 s je 92,983 Pa·s. Mez ±15 % odpovídá přibližně 79,04 až 106,93 Pa·s. Ve všech případech zůstávají shodné rozměry, nastavení odporu, sondy, časování, [vyhodnocení](../../Tests/Reference/SurfaceChecks.py) i počáteční objem 0,671 m³. Porovnáváme dříve uloženou řadu s kontaktem a nový výpočet včetně hybnosti. Výsledky obou oken všech 56 řádků jsme porovnali s původním ověřením.

| Řada | P7 dříve | P7 nyní | Celý náraz dříve | Celý náraz nyní |
|---|---:|---:|---:|---:|
| Hlavní | 4/10 | 10/10 | 3/10 | 8/10 |
| Mezilehlá | 12/12 | 6/12 | 12/12 | 6/12 |
| Krychlová | 2/6 | 2/6 | 1/6 | 1/6 |
| **Celkem** | **18/28** | **18/28** | **16/28** | **15/28** |

Na hlavních sítích je nový rozsah P7 od 88,02 do 105,54 Pa·s. Pro celý náraz se současně posuzují P1, hladiny H2 a H4 i objem. U dělení 36 v obou krocích a u krychlové řady 24 překročila chyba hladiny H2 mez 30 mm i přes správný impuls P7. Největší relativní změna objemu byla pod 1,02 × 10⁻¹¹. Původní D05 s oknem P7 od 0,40 do 0,90 s vychází v obou řadách 0/28.

**Deset nesplněných případů P7.** Při dělení 32 v osách X a Z nevyhovují všechna tři časová dělení pro 24 a 28 buněk/m napříč. Impulsy dosahují 155,89 až 165,53 a 116,32 až 126,43 Pa·s. V krychlové řadě s krokem do 1 ms nevyhovují dělení 20, 22, 26 a 30. Po řadě dávají 154,03, 30,11, 154,32 a 115,21 Pa·s. Přes všechna dělení klesl medián absolutní procentní chyby P7 z 12,25 na 6,95 %, ale průměr vzrostl z 15,07 na 22,50 %.

### Dráha, smáčení a tlak

- První odečet alespoň 10 % mokré plochy na P7 má medián 1,060 s proti dřívějším 1,305 s. V čase 1,070 s je P7 zcela suché ve 4 případech proti původním 27. I malé množství vody na sondě stačí k částečnému smáčení.
- Nástup výrazného tlaku hodnotíme koncem prvního intervalu 10 ms s alespoň desetinou největšího měřeného impulsu za 10 ms na dané sondě. Na P7 se medián posunul z 1,300 na 1,285 s proti 1,070 s v měření. Do 1,20 s vychází medián impulsu 0,53 Pa·s proti měřeným 19,28 Pa·s. Nejjemnější hlavní síť při kroku do 0,5 ms má nástup 1,08 s a impuls v celém okně 89,40 Pa·s.
- Střed zatížení z kladných impulsů P5 až P8 má medián odchylky −37,7 mm proti dřívějším −45,5 mm. V měření přichází výrazný tlak na P8 až po P7. V simulaci se pořadí obrátilo ve 21 případech proti předchozím 24. Medián P8 vzrostl ze 168,42 na 178,84 Pa·s proti měřeným 47,09 Pa·s.

### Kam proudí souvislá voda

[Osm doplňkových běhů](v68-hybnost/vetve.csv) sleduje vodu spojenou přes otevřené stěny buněk s vodou na dně zásobníku. Každá buňka na cestě musí mít alespoň 10 % zaplnění. Jde o geometrický odhad spojení. Zbylá voda zahrnuje i příliš tenké části listu. Kontrola [SheetBranches.py](../../Tests/Reference/SheetBranches.py) ověřila shodu všech řádků hlavního výstupu do 1,40 s se zapnutým sledováním i bez něj.

Z řezu v x = 0,84375 m a v x = 0,71875 m bereme směr klesajícího X nad výškou 0,1875 m. Třetí řez sleduje sestup přes tuto výšku v půdorysu kvádru. Vždy počítáme celou šířku překážky včetně zrcadlené poloviny. Objem odhadujeme z průřezu, rychlosti a zaplnění dárce po 10 ms. Polohy i rychlosti vážíme průtokem. Tyto odhady nemají přesnost přímé bilance všech podkroků.

| Dělení Y při kroku do 1 ms | Sestup 1,07–1,20 s dříve | Sestup 1,07–1,20 s nyní | Sestup 1,20–1,40 s nyní | P7 nyní |
|---|---:|---:|---:|---:|
| 22 | 0,218 l | 0,674 l | 1,736 l | 87,25 Pa·s |
| 24 | 0,236 l | 0,741 l | 1,843 l | 155,89 Pa·s |
| 26 | 0,226 l | 0,702 l | 1,727 l | 87,66 Pa·s |
| 28 | 0,234 l | 0,728 l | 1,671 l | 118,67 Pa·s |

Mezi 1,07 a 1,20 s se průměrná svislá rychlost souvislé vody v řezu poblíž P7 změnila z +0,005 až +0,019 m/s na −0,122 až −0,105 m/s. Proud tedy v tomto řezu v průměru dřív klesá. Ve druhém intervalu se střed sestupu pohybuje jen mezi 700,6 a 701,1 mm. Rozdíly v zatížení sond jsou podstatně větší než rozdíly v celkovém sestupu přes šířku překážky. V čase 1,29 s je při dělení 24 smáčeno asi 80 % P7, při dělení 26 jen 12 %.

**Další kontrola** má rozlišit příčné rozložení zatížení, boční odtok kolem kvádru a vliv oříznutých buněk podél jeho boků. U dělení 24 a 28 zabírá voda vedle svislé stěny jen 20 a 40 % šířky okrajové buňky, u 22 a 26 je to 60 a 80 %. Souvislost je zatím hypotéza. Změřit impulsy a skutečné toky po jednotlivých pásech šířky. Zachovat společnou metodu pro všechny sítě, obě okna a stejné tolerance.

## Technická kontrola

Prošlo 326/326 testů v sestavení Release, 71/71 vybraných testů Debug a 31 skupin s kontrolou paměti AddressSanitizer. Kontrolou paměti prošla i laboratoř s řezy. Sestavení UE 5.9 a pět kontrol včetně vzduchu a nádrže v69 prošly bez grafiky. V UE jsme ověřovali výchozí režim. Novou projekci jsme testovali v laboratoři.

V šesti dvojicích záznamů po 1 a 10 ms se shodují kroky, opakování a kontrolní řezy. Největší rozdíl integrovaného zatížení je pod 6 × 10⁻¹² Pa·s. Předchozí srovnání hrany a kontaktu se podařilo z uložených dat reprodukovat beze změny. [Srovnávací skript](../../Tests/Reference/StreamComparison.py) vrací kód 1 kvůli nevyhovujícím případům MARIN.
