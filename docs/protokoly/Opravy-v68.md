# v68 · Přenos tvaru a měření tlaku při nárazu

> Historický protokol před zavedením kontaktu přes tenký film. [Navazující měření](Kontakt-v68.md) rozlišuje přímý kontakt, film a uzavřenou vzduchovou kapsu.

[Původní protokol](Povrch-v68.md) · [Interaktivní graf](v68-opravy/marin.html) · [Příkazy a diagnostika](v68-opravy/runs.txt) · [Vyhodnocení](v68-opravy/results.txt) · [Spuštění](../../Lab/Volume3D/README.md)

**D04 a D06 prošly. U D05 zbývá P7.** Přenos bez deformace zachoval tvar po dobu jedné minuty. Na síti 2,5 cm se chyba impulsu P1 při maximálním kroku 1 ms snížila z 15,12 % na 6,24 %. U P7 v intervalu dopadu klesla z 30,41 % na 18,29 %. Při polovičním kroku je chyba P7 ještě větší. Pro odhad nejvyššího zatížení překážky výpočet zatím nedoporučuji.

## D04 · Tvar po 60 periodách

[Přenos](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Advection.cpp) ukládá objemové zlomky původních materiálových prvků, jejich posun a úhel. Nový podíl vody v buňce je součet překryvů transformovaných prvků s buňkou. V rovině rotace se ořezává mnohoúhelník, v třetím směru se počítá délka překryvu. Tím odpadá opakované převzorkování rozmazané hranice. Stav patří konkrétnímu snímku a započítává se do paměti. Při změně osy nebo středu se vychází z aktuálního pole.

U předepsaného pohybu lze složit posuny a rotaci kolem jedné souřadnicové osy přes celou dobu s konstantní rychlostí. Podmínka CFL se kontroluje pro nejdelší podkrok. Počty kroků v logu těchto běhů tedy udávají dělení času. Samotné překryvy se počítají při každém požadovaném výstupu, zde po půl sekundě. U `FreeSurface` se metoda použije po jednotlivých projekcích, jen když mají všechny mokré stěny jednotnou rychlost v dané ose a nehrozí kontakt se stěnou. Při deformaci, překážkách, složitější rotaci či průchodu rotující dávky přes periodický šev zůstává lokální PLIC. Pro tyto případy nelze z minutové zkoušky odvodit nulovou difuzi.

| Pohyb 9 kg vody | Původní L1 po 60 s při 5 cm a 2 ms | Nová konečná L1 na všech sítích | Konečná chyba hmotnosti |
|---|---:|---:|---:|
| [Posun](v68-opravy/translate-60-20-500.csv) | 0,898 | 0 | 0 kg |
| [Rotace a návrat](v68-opravy/rotate-60-20-500.csv) | 0,933 | 0 | 0 kg |

Ve 24 bězích se kombinují dvě délky (1 a 60 s), tři sítě (5, 2,5 a 1,25 cm), dva časové kroky (2 a 1 ms) a oba pohyby. Těžiště po celé periodě nemělo měřitelný posun. Největší relativní chyba L1 vůči nezávislé poloze v půlperiodách byla 1,28 × 10⁻¹⁷. Původní požadavek přísného poklesu s rozlišením by odmítal trojici nul. Pro nový formát proto kontroluji mez 10⁻¹⁰ na všech sítích i v mezilehlých polohách. Pro starý formát zůstává původní zkouška.

[Testy jádra](../../Tests/Core/TransportTests.cpp) ověřují také přesný průnik při 45° pro každou ze tří os, neceločíselný posun při změně směru a průchodu periodickou hranicí. V samostatném minutovém běhu `FreeSurface` se dávka pohybuje rychlostí 0,005 m/s bez předepsaného posunu. Test každou sekundu porovná obsazené délky s analytickým řešením a ověří neměnnost původního snímku.

## D05 · Co měří sonda

[Přetlak na stěně](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Projection.cpp) se nyní odečítá po tlakové projekci před posunem hladiny. Dřívější postup kombinoval tlak před transportem s obsazením po transportu a při řídkém ukládání vynechával krátké špičky. Nová sonda ukládá poslední hodnotu, nejvyšší kladný přetlak s časem, součet p Δt se znaménkem a podíl plochy nesoucí tlak. Odmítnuté pokusy se do výsledku nezapočítají.

- Na pevné stěně se použije normálová složka gravitace. Pokud je připojená další mokrá vrstva, rozdíl tlaků zpřesní extrapolaci kvadratickým členem. Pro mělkou vrstvu na dně se opraví hydrostatická výška podle α.
- Čtverec o straně Δx se vystředí na tečných souřadnicích čidla. Každá z až čtyř stěn přispěje podle skutečného překryvu se smáčenou částí určenou rovinou PLIC. U zdi je rozdíl α jednostranný s délkou Δx. Aktivní tlakové buňky stále vyžadují α ≥ 0,1. Velikost výpočetní plochy odpovídá rozlišení sítě. Skutečná plocha čidla a nejistota kalibrace v použitých časových řadách chybějí.
- Iterace PCG nyní přeskakují nulové řádky v původním pořadí aktivních buněk. U všech čtyř původních konfigurací MARIN se ve všech uložených řádcích shodují čas, obě výšky, původní bodové tlaky, objem, mez rychlosti i reziduum. Změny naměřeného zatížení tedy pocházejí z odečtu a integrace. Pohyb vody při tomto experimentu zůstal stejný.

### Nezávislé měření

[Geometrie ComFLOW](https://www.math.rug.nl/~veldman/comflow/dambreak.html) a [data SPHERIC 2](https://www.spheric-sph.org/tests/test-02) jsou shodné s [prvním protokolem](Povrch-v68.md). Verze 1.1, list `Experimental_data`, čas v sekundách, hladina v metrech, tlak v Pa. Kontrola SHA-256 před načtením. Prvních 2 000 bodů v 0–2 s, rozteč přibližně 1 ms, bez posunu času a odečítání pozadí. Otevření brány je okamžité, jeho přesná časová nejistota není uvedena. Měření se integruje lichoběžníky, simulace součtem impulsů podkroků v příslušném okně.

P1 za 0,30–0,65 s dává 1 640,34 Pa·s. **Původní okno P7 0,40–0,90 s** leží před hlavním dopadem. Naměřeno 2,991 Pa·s, simulace 0 Pa·s, chyba 100 %. Tento výchozí test stále selhává. Následující tabulka uvádí zvlášť **P7 za 0,90–1,40 s** podle dodatečné diagnostiky zveřejněné už v prvním protokolu. Referenční impuls je 92,98 Pa·s. Pro obě čidla platí mez 15 %, pro obě výšky 30 mm.

| Δx (cm) | Max. Δt (ms) | H2 / H4 RMS (mm) | P1 (Pa·s) | Chyba P1 | P7 (Pa·s) | Chyba P7 |
|---|---:|---:|---:|---:|---:|---:|
| 5 | 2 | 24,22 / 8,97 | 1 313,22 | 19,94 % | 289,39 | 211,23 % |
| 5 | 1 | 24,06 / 8,90 | 1 305,37 | 20,42 % | 289,71 | 211,57 % |
| 3,33 | 1 | 15,89 / 6,31 | 1 467,21 | 10,55 % | 70,31 | 24,38 % |
| 2,78 | 1 | 16,88 / 6,96 | 1 517,31 | 7,50 % | 84,28 | 9,36 % |
| 2,78 | 0,5 | 16,11 / 6,97 | 1 514,79 | 7,65 % | 73,80 | 20,64 % |
| 2,5 | 1 | 29,23 / 6,84 | 1 538,00 | 6,24 % | 75,97 | 18,29 % |
| 2,5 | 0,5 | 29,22 / 6,87 | 1 525,50 | 7,00 % | 66,37 | 28,62 % |

U [2,78 cm při 1 ms](v68-opravy/marin-36-1000.csv) se oba impulsy vejdou do limitu. [Půlení kroku](v68-opravy/marin-36-2000.csv) shodu nepotvrdilo. Schodovitá překážka má podle sítě jiný rozměr. Horní plocha pro 36 a 40 buněk/m leží v 16,67 a 15 cm oproti 16 cm v popisu geometrie. Tím se mění i místo nárazu.

### Špičky a načasování

| Signál na síti 2,5 cm | Špička P1 (Pa) | Špička P7 (Pa) | Nejvyšší průměr za 10 ms P1 / P7 (Pa) | Polovina impulsu P1 / P7 (s) |
|---|---:|---:|---:|---:|
| Experiment | 11 239 | 901 | 9 943 / 863 | 0,50 / 1,28 |
| [Max. 1 ms](v68-opravy/marin-40-1000.csv) | 13 573 | 17 020 | 10 753 / 1 951 | 0,52 / 1,36 |
| [Max. 0,5 ms](v68-opravy/marin-40-2000.csv) | 17 196 | 27 869 | 10 765 / 1 908 | 0,52 / 1,36 |

Polovina impulsu označuje konec prvního 10ms intervalu, ve kterém součet dosáhl poloviny výsledku v daném okně. U P7 se opožďuje o 80 ms. Při 1 ms je chyba špičky P1 20,76 % a P7 1 789 %. Při 0,5 ms činí 53,00 % a 2 993 %. Průměrování je pouze doplňková diagnostika. V grafu lze přepnout na maxima.

Bez vážení smáčením vychází pro P7 na síti 2,5 cm při 1 ms impuls 118,23 Pa·s. V průběžných pokusech dalo vážení celou stěnou 74,41 Pa·s a přesný překryv se zrcadlenou okrajovou hodnotou α 79,50 Pa·s. Zrcadlení však půlilo normálový sklon. Po opravě vzdálenosti sousedů a kontrole šikmé hladiny vyšlo 75,97 Pa·s. Archiv obsahuje konečnou variantu.

## Kontroly a další postup

- Při zastavení sloupce vody vysokého 0,5 m s rychlostí 1 m/s se numerický impuls blíží 500 Pa·s. Pro Δx 10, 5 a 2,5 cm vychází 462,5, 481,25 a 490,625 Pa·s. Půlení kroku zdvojnásobí špičku okamžitého zastavení a zachová impuls. Samotná vyšší frekvence výpočtu proto u nestlačitelné kapaliny nezaručuje věrné maximum.
- [Test vzorkování](../../Tests/Reference/WallSampling.py) porovnává výstup po 1 a 10 ms při stejném kroku na síti 10 cm. Ověřuje též impuls zcela mezi dvěma uloženými okamžiky. V samostatném běhu na síti 5 cm se při změně výstupu z 10 na 1 ms impuls P7 změnil z 289,71 na 289,68 Pa·s.
- [Syntetické scénáře](../../Tests/Reference/SurfaceChecks.py) prošly včetně kanálu, pádu a odděleného proudu. Při maximálních krocích 0,25 a 0,125 ms v kanálu byl rozdíl příchodu na dvou jemnějších sítích do 2,56 % a RMS do 4,05 mm.
- Windows, MSVC 19.52, Release 291/291, Debug 36/36 prostorových testů, osm skupin pod AddressSanitizerem. Prošla i inventura a krátký profil. UE 5.9 sestavil FluidJendaLabEditor Win64 Development. Test bez grafiky a zvuku s `-FluidJendaSmoke` potvrdil `FluidJendaVolume68 PASS` a `FluidJendaSmoke PASS`. Nezávislý experiment je samostatná kontrola mimo CTest a vrací kód 1.

Další zásah musí řešit příchod tekutiny k horní stěně. Nejprve oddělit vliv zaokrouhlení výšky překážky a aktivace tlaku v tenké vrstvě při stejné geometrii. Poté porovnat vyřešený pohyb vzduchu v kapse s dnešním nulovým přetlakem ve vzduchu. Ponechat obě časová okna a sledovat průběh i impuls na obou jemných sítích. Z dosavadních dat nelze připsat chybu jedinému mechanismu.
