# v68 · Průřezy překážky a svislá hybnost kapek

**P7 nesplnilo požadavek na žádné z deseti hlavních kombinací sítě a kroku. D05 zůstává otevřené.** Geometrie kvádru a předání hybnosti v samostatných zkouškách souhlasí s výpočtem. Při skutečném přelití je však horní plocha ještě téměř suchá v době, kdy už měření zaznamenalo významný tlak. Nové volby jsou experimentální a v nádrži v69 zůstávají vypnuté.

[Interaktivní graf a řez](v68-prurezy/marin.html) · [Před změnou a po ní, rozklad impulsu](v68-prurezy/porovnani.md) · [Vyhodnocení](v68-prurezy/results.txt) · [Příkazy a průběh](v68-prurezy/runs.txt) · [Opakování pokusu](../../Lab/Volume3D/README.md)

## Co se v jádře změnilo

- [Objemy a plochy](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/Volume3D.h) se pro jeden pevný kvádr rovnoběžný s osami počítají z délek průniku intervalů v souřadnicích sítě. Součin tří délek určuje obsazený objem buňky, na stěně uvnitř překážky součin dvou délek určuje neprůtočnou plochu. [Laboratoř](../../Lab/Volume3D/SurfaceLab.cpp) s volbou `--cut` vkládá překážku od 0,67 do 0,83 m, do výšky 0,16 m a šířky 0,40 m. Po zrcadlení poloviny nádrže musí mít objem 0,01024 m³. Polohy čidel zůstávají stejné. V každém směru se vyhledá první volná vrstva u stěny.
- [Přenos vody](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Advection.cpp) účtuje objem vody jako αβ krát objem buňky. α je zaplnění volného prostoru vodou a β je volný podíl celé buňky. Tok vychází ze skutečné otevřené plochy. Při přečerpání dostupného prostoru se tok omezí současně u dárce i příjemce. Pokud by přes jednu stěnu za krok prošlo víc než objem volného prostoru, jádro vyžádá kratší krok. Omezení posunu podle rychlosti na původní síti zůstává samostatné.
- [Tlak](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Projection.cpp) vychází z otevřených ploch. Ořez zmenšuje také objem vzduchu a mění vzdálenost vodorovné stěny od původního tlakového bodu. U rovinného řezu je tato vzdálenost (β − ½) Δz. Tlakové body zůstávají na pravidelné síti. **Přesné jsou rozměry kvádru, objemy a průtočné plochy.** Rekonstrukce rozhraní vody a vzduchu nad složitějším rohem stále používá ekvivalentní šířku přenesené vrstvy. Také délka zásobníku je nadále zaokrouhlena na celé buňky.
- Volba `--deposit` přenáší dolů směřující hybnost řídké vody při vstupu do buňky přímo nad pevným dnem. Obě buňky před přesunem musí být pod hranicí 10 % pro zapojení do tlakového výpočtu. Použije se jen skutečně přijatý objem po omezení toků. Polovina přenesené hmotnosti již opustila oblast svislé rychlosti, která na střídavé síti zahrnuje polovinu každé ze sousedních buněk. Zbývající polovinu zastavíme v normálovém směru a započítáme obě části reakce. Tečné rychlosti se tímto členem nemění. Jde o přiblížení dopadu v měřítku buňky. Jednotlivé kapky nemají samostatné polohy, průměry ani čas letu uvnitř poslední vrstvy.
- `depositedNs` je impuls na všech vodorovných dnech ve výpočetní oblasti v N·s. Při natažení příčné osy se pro fyzický impuls násobí stejným měřítkem jako objem. `drop7_Pa_s` je místní příspěvek do časového integrálu tlaku P7 v Pa·s. V celku je započten právě jednou. Druhé čidlo nemění stav vody.

## Stejné měření, stejné meze

Použili jsme záznam [SPHERIC 2](https://www.spheric-sph.org/tests/test-02) pro [nádrž MARIN](https://www.math.rug.nl/~veldman/comflow/dambreak.html) a [původní kritéria](../../Tests/Reference/SurfaceChecks.py). Pro P7 v čase 0,90–1,40 s vychází 92,98 Pa·s, přípustné rozmezí při chybě do 15 % je 79,04–106,93 Pa·s. P1 se posuzuje od 0,30 do 0,65 s proti 1 640,34 Pa·s se stejnou tolerancí. Obě hladiny mají za první dvě sekundy mez střední kvadratické chyby 30 mm, relativní změna objemu musí být do 10⁻⁶. Pro srovnání uvádíme i konec prvního 10ms intervalu s průměrným tlakem alespoň 10 % naměřeného maxima takových průměrů. V měření je to 1,07 s.

| Buňky na metr X/Z × Y | Krok do (ms) | P7 dříve → nyní (Pa·s) | Chyba P7 | Práh (s) | H2 / H4 (mm) |
|---|---:|---:|---:|---:|---:|
| 32 × 20 | 2 | 87,83 → 27,43 | 70,50 % | 1,26 | 30,84 / 6,58 |
| 32 × 20 | 1 | 89,01 → 25,49 | 72,59 % | 1,28 | 30,42 / 6,64 |
| 32 × 20 | 0,5 | 81,10 → 21,64 | 76,72 % | 1,32 | 30,23 / 6,70 |
| 32 × 30 | 1 | 86,58 → 34,40 | 63,00 % | 1,32 | 28,26 / 6,66 |
| 32 × 30 | 0,5 | 93,86 → 30,32 | 67,39 % | 1,31 | 28,74 / 6,70 |
| 32 × 32 | 1 | 85,76 → 27,98 | 69,91 % | 1,33 | 30,23 / 6,70 |
| 36 × 36 | 1 | 70,31 → 60,21 | 35,24 % | 1,35 | 34,00 / 6,66 |
| 36 × 36 | 0,5 | 73,73 → 53,09 | 42,90 % | 1,36 | 34,48 / 6,69 |
| 40 × 40 | 1 | 70,27 → 46,85 | 49,62 % | 1,36 | 27,18 / 6,54 |
| 40 × 40 | 0,5 | 100,52 → 35,25 | 62,09 % | 1,37 | 27,23 / 6,63 |

Předchozí metoda se [zaokrouhlenou překážkou](Rozstrik-v68.md) vyhověla v prvních pěti případech. Při 32 buňkách na metr měla čelo v 0,84375 m a horní plochu v 0,15625 m. Změna tvaru a polohy mění celý výstřik. Ve všech deseti hlavních případech je první výrazné zatížení nyní o 190–300 ms později. Do 1,20 s bylo naměřeno 19,28 Pa·s, v hlavních bězích vyšlo nejvýše 0,04 Pa·s. Původní samostatné okno P7 od 0,40 do 0,90 s rovněž nevyhovělo.

V čase 1,07 s nad středem P7 ve všech deseti případech zbývaly dvě až tři vrstvy buněk s méně než 10 % vody před první hustší vrstvou. V čase 1,20 s to byla stále jedna až tři vrstvy. Nejde o přesné měření tloušťky vzduchu. Buňky mohou obsahovat rozptýlenou vodu a rovněž část souvislého rozhraní. Tento rozdíl proti měření nelze vysvětlit pouze výpočtem tlaku na již smáčené ploše.

### Proč nestačí změnit odečet čidla

Při dělení 32 × 20 a kroku 1 ms by odečet bez vážení smáčením dal 93,87 Pa·s. Započítal by i zatížení na suché části plochy. V odečtu podle kontaktu připadá z 25,49 Pa·s asi 1,27 na přímý kontakt, 22,71 na odhad pro tenkou vrstvu a 1,52 na vzduch. Při dělení 32 × 30 byl z 34,40 Pa·s přímý příspěvek kapek pouze 0,034 Pa·s. Vypnutí celého přenosu hybnosti současně mění pohyb vody, takže rozdíl mezi běhy nelze pokládat za přímý příspěvek kapek.

- [Bez dopadu kapek](v68-prurezy/bez-dopadu/marin.html) · [výsledky](v68-prurezy/bez-dopadu/vysledky.txt). U dělení Y 20, 22 a 30 při 1 ms vychází bez dopadu 24,76 / 8,92 / 35,78 Pa·s a s dopadem 25,49 / 7,20 / 34,40 Pa·s.
- [Mezilehlé sítě](v68-prurezy/mezisite/marin.html) · [výsledky](v68-prurezy/mezisite/vysledky.txt). Dvanáct běhů na čtyřech příčných děleních a třech časových krocích má 3,22–45,57 Pa·s.
- [Krychle bez směrového zjemnění](v68-prurezy/krychle/marin.html) · [výsledky](v68-prurezy/krychle/vysledky.txt). Šest běhů s krokem 1 ms má 9,91–138,96 Pa·s. Na nejhrubší síti je tlak naopak nadhodnocen.
- Tři odvětrané kontroly mají 33,51 / 64,24 / 45,70 Pa·s. Při ukládání po 1 ms místo po 10 ms má případ 32 × 20 impuls 25,14 místo 25,49 Pa·s. Četnost ukládání může změnit i rozdělení podkroků.

## Kontroly a závěr

[Samostatné testy](../../Tests/Core/TransportTests.cpp) ověřují tři průměty kvádru, jeho objem, tlak nad posunutým dnem, průtok, odmítnutí příliš dlouhého kroku a bilanci hybnosti včetně dvou čidel a dvaceti po sobě jdoucích kroků se souběžnou kontrolou bez čidel. Proběhlo 25 kontrol inicializace a prvního kroku. Prošly také všechny syntetické kontroly matice, 302 testů v sestavení Release, 47 vybraných testů v Debug, 14 skupin s kontrolou paměti AddressSanitizer a pět základních kontrol v UE 5.9 bez grafiky. Opakování případu 32 × 20 s krokem 1 ms reprodukovalo po řádcích původní záznam při vypnutých nových volbách i nový záznam při jejich zapnutí.

Z 61 běhů matice je 14 měření proti experimentu včetně odvětrání a hustšího výstupu. Žádné nevyhovělo P7. Totéž platí pro 21 doplňkových kontrol. Čelní impuls P1 a hladina H4 vyhověly u všech deseti hlavních případů, hladina H2 u čtyř. Největší relativní změna objemu vody ze všech 35 porovnání byla 7,66 × 10⁻¹².

V krátkých průzkumných výpočtech jsme zkoušeli i posun tlakových bodů, vážení tlakového gradientu hmotností, ořez roviny hladiny v rohu, tření u stěny, dodatečné mísení a přenos hybnosti prvního řádu. Žádná varianta nezajistila shodu napříč zkoušenými sítěmi. Tyto prototypy nejsou součástí jádra ani součtů výše.

Další rozhodující zkouškou je řez od čela po zadní hranu. Porovnat průtok a rychlost před čelem, výšku výstřiku, spodní okraj proudu, dobu návratu a současné zatížení P5 až P8. To pomůže rozlišit příliš vysoký let proudu od chybného určení místa dopadu. Časová okna ani prahy kvůli výsledku neposouváme.
