# v68 · Let vody nad překážkou a návrat proudu

**P7 stále nesplňuje mez 15 % na všech sítích. D05 zůstává otevřené.** Opravili jsme chybu dráhy samostatně vypuštěné vody. Při přelití kvádru se tlak na horní ploše objevuje pozdě a jeho rozložení se stále liší od měření. Obě úpravy jsou volitelné. Výchozí řešič a ukázka v69 je nezapínají.

[Průběh výstřiku](v68-vystrik/let.html) · [Tabulka P5 až P8](v68-vystrik/let.md) · [Tlak a hladiny](v68-vystrik/marin.html) · [Rozklad impulsu P1 a P7](v68-vystrik/porovnani.md) · [Výsledky](v68-vystrik/results.txt) · [Příkazy](v68-vystrik/runs.txt) · [Postup opakování](../../Lab/Volume3D/README.md)

## Co bylo špatně s dráhou

[Geometrický přenos](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Advection.cpp) předpokládal uvnitř částečně zaplněné buňky jediné rovinné rozhraní mezi vodou a vzduchem. Tenký list vody nebo kapka mohou mít rozhraní po obou stranách. Nepatrný rozdíl zaplnění sousedů pak otočí rovinu a z buňky odejde celý přenášený pás místo jeho části. Těžiště vody se posune příliš daleko, i když sama rychlost zůstane správná.

- `--flight` používá pro takovou vodu podíl α z objemu přenášeného otevřenou plochou. Platí jen pro částečně naplněnou buňku s otevřenou dolní stěnou, pokud součet jejího zaplnění a zaplnění nejplnějšího přímo přístupného souseda nepřesáhne 1. Jde o místní odhad. U oříznutých buněk porovnáváme podíly zaplnění volného prostoru. Není zaručená izolace celé kapky. Omezení toku, dostupného objemu a přenos hybnosti zůstávají společné. Přenos prvního řádu může rozptýlit drobné útvary do většího počtu buněk.
- `--plume` odděluje ztráty tečného pohybu u vnějších stěn od ztrát při obtékání překážky. V každém směru se sčítá příspěvek stěn kolmých k dalším dvěma osám. Používáme rozdíl otevřených průřezů, poměrné zaplnění a hmotnost obou buněk sousedících s rychlostí. Má-li vrstva uzavřené obě protilehlé stěny, započtou se obě. Rovinu souměrnosti u Y = 0 vynecháváme. Pro pevnou geometrii a zaplnění se každá tečná složka u mění podle u / (1 + Δt K |u|), kde K zahrnuje odpor a poměr plochy k objemu v m⁻¹. Odpor nezmění znaménko a nemůže sám dodat energii. Jde o složkové přiblížení. U obecného členitého povrchu rozdíl průřezů neurčuje skutečnou smáčenou plochu.
- Koeficienty 0,003 pro vnější stěny a 0,1 pro překážku jsou průzkumné, zvolené i podle výsledků MARIN. Nejsou to naměřené vlastnosti materiálu ani nezávislá předpověď. Platí beze změny pro všechny sítě, časy i polohy sond. Pokus s odporem 0,04 na všech stěnách posunul při 1 ms na některých sítích P7 k cíli, ale snížil P1 přibližně na 1 040 Pa·s proti 1 640 Pa·s. Proto jsme jej odmítli.

## Nezávislá kontrola letu

[Test Flight](../../Tests/Core/TransportTests.cpp) sleduje těžiště a průměr rychlosti vody v jediné příčné vrstvě bez odporu vzduchu. Počáteční rychlost je ±0,6 m/s podél X a 1,5 m/s vzhůru, zrychlení 9,81 m/s² dolů. Počátek je ve středu vypouštěcí buňky. Po každých 10 ms až do 0,31 s porovnáváme posun s u₀t a w₀t − gt²/2 a obě rychlosti s u₀ a w₀ − gt. Místo návratu těžiště do výchozí roviny získáme lineární interpolací mezi posledními vzorky. Skutečné smáčení překážky testujeme zvlášť.

[Devět dvojic měření](v68-vystrik/let-test.csv) používá 20, 32 a 40 buněk/m. Pro počáteční zaplnění 4 %, 50 % a 100 % volíme postupně kroky 0,5, 1 a 2 ms. Sloupec `let` rozlišuje zapnutou (1) a vypnutou (0) opravu. Prázdné pole označuje chybějící návrat. Při 4 % původní přenos neposlal těžiště včas zpět. Při 50 % vycházela výška až 224,5 mm a dráha návratu až 363,0 mm.

| Veličina | Analytická hodnota | Po opravě |
|---|---:|---:|
| Výška nad počátkem | 114,68 mm | 113,16–114,27 mm |
| Vodorovná vzdálenost při návratu | 183,49 mm | 181,96–183,13 mm |
| Největší chyba polohy X / Z v průběhu zkoušky | 0 | 0,36 / 3,05 mm nebo méně |
| Největší chyba rychlosti u / w | 0 | 0,0042 / 0,0003 m/s nebo méně |

Samostatný test `Drag` porovnává útlum s výpočtem pro oba směry pohybu i klid, dvě délky kroku, různou šířku buňky, vnější stěny, vnitřní překážku a rovinu souměrnosti. Ověřuje též odmítnutí neplatných koeficientů.

## Dopad na pevnou plochu

[Test Landing](v68-vystrik/dopad-test.csv) používá 16 čidel přes celé dno a měří reakci na řídkou vodu vypuštěnou vzhůru rychlostí 1,5 m/s s vodorovnou složkou 0,3 m/s. Počáteční výška je střed buňky s indexem ⌊n/5⌋ nad dnem. Pro každý vzorek 10 ms kontrolujeme, že součet svislých impulsů předaných dnu souhlasí s účtem v jádře. Čas a místo dopadu vážíme tímto impulsem. Kontrolou je průsečík dráhy těžiště s rovinou dna při vrhu bez odporu vzduchu. Délka záznamu je 0,65 s. Test neověřuje první dotyk jednotlivé kapky.

Při všech devíti kombinacích 20, 32 a 40 buněk/m a mezního kroku 0,5, 1 a 2 ms vyšel střed zásahu do 2,53 mm a vážený čas do 1,85 ms od výpočtu. Test připouští 5 mm a 5 ms. Na nejjemnější síti při 2 ms vyžádalo jedno okno kratší krok. První pokus nezměnil stav a okno se zopakovalo s polovičním limitem. **Směrodatná odchylka polohy zásahu** při kroku 1 ms klesá s rostoucím rozlišením z 82,1 na 63,5 a 55,7 mm. To je stále široká stopa ve srovnání s přibližně 37 mm mezi čidly na kvádru. Zkouška sleduje sbližování šířky při zjemnění, nedokládá věrnou šířku reálného proudu.

## Kde se voda vrací

[Řezy z laboratoře](../../Lab/Volume3D/SurfaceLab.cpp) s volbou `--track` sledují v rovině buňky obsahující y = 0,026 m nejvyšší střed buňky s alespoň 10 % vody nad úrovní kvádru pro x od 0,50 do 0,95 m. Sledují rovněž nejnižší takový střed nad sloupcem P7. Výška je vztažená ke dnu. Jde o obálku vody v řezu. Jednotlivé body nemusí patřit stejné kapce. Nula v pomocných sloupcích při chybějícím proudu neoznačuje polohu dopadu.

Přes první vodorovnou stěnu sítě nad z = 0,16 m počítáme okamžitý průtok na jednotku šířky ze svislé rychlosti, otevřené plochy a zaplnění dárce. Pro vzestup v rozsahu x = 0,75–0,95 m vážíme tímto průtokem rychlosti u a w. Pro sestup při x = 0,50–0,83 m vážíme polohu x. Interaktivní graf skrývá polohy a rychlosti při průtocích do 10⁻⁵ m²/s. Tabulka používá všechny průtoky. **Sestup přes rovinu není ještě náraz do stěny.** Proto ukládáme také skutečné smáčení a podepsané tlakové impulsy u čtyř sond.

[Experiment MARIN](https://www.math.rug.nl/~veldman/comflow/dambreak.html) a [polohy čidel, tabulka 4.2](https://deepblue.lib.umich.edu/bitstream/handle/2027.42/162867/hxye_1.pdf?isAllowed=y&sequence=1#page=120) dávají pořadí od čela překážky P5, P6, P7 a P8 s x = 0,806 / 0,769 / 0,733 / 0,696 m. U pomocných sond na rohu používáme nejbližší dostupný sloupec s uzavřenou spodní stěnou. Skutečné polohy P5, P6 a P8 jsou zapsané v `probes_x`, polohy rovin v `section_y` a `section_z`. P7 zůstává na původním místě. [Záznam SPHERIC 2](https://www.spheric-sph.org/tests/test-02) používáme pro tlaky a hladiny. Neobsahuje nezávislé časové řady místní rychlosti ani trajektorie kapek nad kvádrem.

## Co vysvětluje změnu výsledku

Celý pokus se stejnou geometrií vyhodnocujeme podle [předchozího protokolu](Prurezy-v68.md). Sledujeme impuls P1 v 0,30–0,65 s a P7 v 0,90–1,40 s, v obou případech s relativní chybou nejvýše 15 %. P7 má naměřeno 92,98 Pa·s, přípustné meze jsou přibližně 79,04 až 106,93 Pa·s. Zvlášť hodnotíme odmocninu ze střední kvadratické chyby hladin H2 a H4 za dvě sekundy do 30 mm a relativní změnu objemu do 10⁻⁶. Původní interval P7 0,40–0,90 s v protokolu zůstává. Neměníme místo P7, filtr, čas počátku ani naměřené hodnoty.

**Samotná oprava letu nevysvětluje většinu rozdílu.** Krok 1 ms, 32 buněk/m podél kanálu a na výšku. Tabulka ukazuje impuls P7 v Pa·s.

| Y | [Původní](v68-prurezy/runs.txt) | [Jen přenos výstřiku](v68-vystrik/bez-odporu/vysledky.txt) | [Jen odpor](v68-vystrik/let.md) | Obě úpravy |
|---:|---:|---:|---:|---:|
| 20 | 25,49 | 35,19 | 45,57 | 41,36 |
| 24 | 5,70 | 4,72 | 85,35 | 79,89 |
| 30 | 34,40 | 89,41 | 92,89 | 90,86 |

Při dělení Y = 24 o výsledku rozhoduje hlavně odpor. Naproti tomu pro Y = 30 už samotná změna přenosu posune impuls do tolerance. Účinky se nesčítají. [Kontrola bez odporu](v68-vystrik/bez-odporu/marin.html) a řady s odporem používají stejné meze.

| Sada | P7 jen odpor | P7 odpor a let | Vše jen odpor | Vše odpor a let |
|---|---:|---:|---:|---:|
| [Hlavní](v68-vystrik/odpor/vystup/vysledky.txt) | 7/10 | 6/10 | 5/10 | 4/10 |
| [Mezilehlé](v68-vystrik/mezisite/odpor/vystup/vysledky.txt) | 8/12 | 9/12 | 3/12 | 9/12 |
| [Krychlové](v68-vystrik/krychle/odpor/vystup/vysledky.txt) | 2/6 | 3/6 | 1/6 | 1/6 |

Sloupce „Vše“ vyžadují současně správné impulsy, hladiny a objem v hodnocení s pozdějším oknem nárazu. **Při 40 × 40 a kroku 1 ms se přidáním opravy letu zhoršil impuls P7 ze 104,72 na 123,61 Pa·s.** Při stejném kroku na 32 × 30 se nástup oproti samotnému odporu opozdil z 1,27 s na 1,31 s. Výsledek na celé řece nelze odvozovat ze samostatného testu vrhu.

## Hlavní řada

V tabulce je dělení X a Y v buňkách na metr, Z odpovídá X. Nástup je konec prvního intervalu 10 ms s průměrným tlakem aspoň 10 % nejvyššího naměřeného desetimilisekundového průměru v okně nárazu. Měření tuto mez překročí v 1,07 s. Jde o časovou diagnostiku navíc.

| X × Y | Krok nejvýše [ms] | P7 dříve → nyní [Pa·s] | Chyba P7 | Nástup [s] | H2 / H4 [mm] |
|---|---:|---:|---:|---:|---:|
| 32 × 20 | 2 | 27,43 → 52,51 | 43,52 % | 1,34 | 28,32 / 6,22 |
| 32 × 20 | 1 | 25,49 → 41,36 | 55,52 % | 1,36 | 27,81 / 6,29 |
| 32 × 20 | 0,5 | 21,64 → 48,38 | 47,97 % | 1,35 | 27,83 / 6,37 |
| 32 × 30 | 1 | 34,40 → 90,86 | 2,29 % | 1,31 | 26,84 / 6,27 |
| 32 × 30 | 0,5 | 30,32 → 92,88 | 0,11 % | 1,30 | 26,32 / 6,36 |
| 32 × 32 | 1 | 27,98 → 98,22 | 5,63 % | 1,30 | 26,34 / 6,32 |
| 36 × 36 | 1 | 60,21 → 98,61 | 6,05 % | 1,32 | 32,45 / 6,32 |
| 36 × 36 | 0,5 | 53,09 → 98,29 | 5,71 % | 1,32 | 32,50 / 6,35 |
| 40 × 40 | 1 | 46,85 → 123,61 | 32,94 % | 1,31 | 22,69 / 6,33 |
| 40 × 40 | 0,5 | 35,25 → 106,24 | 14,25 % | 1,32 | 23,43 / 6,39 |

**Výsledek** P7 vyhovělo v 6 z 10 případů proti původním 0 z 10. Celé podmínky v okně nárazu splnily 4 z 10. P1 vyhovělo ve všech deseti případech, stejně jako H4 a bilance vody. H2 vyhovělo v osmi. Největší relativní změna objemu v hlavní řadě byla menší než 8 × 10⁻¹². Syntetické kontroly prošly. Původní interval před dopadem dál nevyhovuje.

## Co ještě nesouhlasí

- Při 32 × 30 a 1 ms se nejvyšší bod řezu snížil z poslední vrstvy pod stropem (1,234 m) na 0,672 m. Průtokem vážené místo sestupu v 0,9–1,2 s se posunulo z x = 0,551 m na 0,575 m. To je ještě asi 9,5 cm za hranou x = 0,67 m. Nově vychází P5 až P8 přibližně 31,75 / 15,78 / 90,86 / 169,49 Pa·s proti 96,64 / 81,48 / 92,98 / 47,09 Pa·s v experimentu. Zatížení je posunuté k zadní hraně. Případná záporná hodnota je podepsaný impuls přetlaku, nevynulovali jsme ji.
- Naměřený impuls P7 do 1,20 s už činí 19,28 Pa·s. Výpočet v hlavní řadě do té doby přenáší nejvýše 0,037 Pa·s. Následuje pozdní ostrá špička. Na dělení 36 × 36 může i při celkovém impulsu v toleranci chyba hladiny H2 překročit 30 mm. Při 40 × 40 už výsledek závisí na délce kroku natolik, že 0,5 ms projde limitem P7 a 1 ms nikoli.
- [Mezilehlé sítě](v68-vystrik/mezisite/marin.html) · [Výsledky](v68-vystrik/mezisite/vysledky.txt). Uspělo 9 z 12 běhů. Všechny tři kroky na dělení Y = 22 tlak podhodnocují. [Krychle bez směrového zjemnění](v68-vystrik/krychle/marin.html) · [Výsledky](v68-vystrik/krychle/vysledky.txt). Samotný impuls P7 vyhověl na 3 ze 6 sítí, všechny podmínky současně pouze na jedné. Na síti 20 buněk/m je nástup v 1,09 s blízko měření, ale impuls 152,76 Pa·s je příliš vysoký.
- Při odvětrání vychází pro Y = 30 / 36 / 40 při 1 ms impuls 87,72 / 96,72 / 123,24 Pa·s. Při ukládání po 1 ms místo po 10 ms má případ 32 × 20 a 1 ms impuls 58,13 místo 41,36 Pa·s. Jiná četnost záznamu může ovlivnit rozdělení podkroků.

## Kontroly a další práce

Prošlo 305 testů Release, 50 kontrol přenosu, projekce a objemu v Debug a 17 skupin přenosu s kontrolou paměti AddressSanitizer. Projekt se sestavil pro UE 5.9. Bez grafiky prošly kontroly Volume67, Volume68, Volume68Air, Tank69 a Smoke. Numerická zkouška v laboratoři má vlastní výsledky a těmito kontrolami ji nelze nahradit.

Při opakování případu 32 × 20 s krokem 1 ms bez sledování řezu jsou data po řádcích shodná s běhy s přídavnými sondami, jak u původního řešiče, tak u obou zapnutých úprav. Na pěti sítích se původní záznamy po přidání sond číselně shodují s archivem. [Kontrola řezů](../../Tests/Reference/JetComparison.py) současně ověřuje časovou osu, rozsah hodnot a shodu P7 s tabulkou hlavních čidel.

Příště je třeba ověřit, zda rozptýlení vody při přenosu vysvětluje šířku stopy na překážce. Otestovat přenos s uloženou polohou těžiště a druhým momentem oddělené vody na stejně vypuštěném proudu, včetně místa, času, šířky a velikosti impulsu na dně. Před vyvozováním závěrů o sbíhavosti sjednotit objem zásobníku pomocí poslední necelé buňky. V pokusu MARIN kontrolovat zároveň první i druhou část impulsu, souběh P5 až P8, hladiny a původní D05. Vhodné je získat nezávislé časované snímky výšky a spodního okraje proudu.
