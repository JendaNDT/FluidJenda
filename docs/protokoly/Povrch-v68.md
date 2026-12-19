# v68 · Pohyb vody ve 3D nádrži

> Původní měření před opravami. [Nový protokol](Opravy-v68.md) obsahuje minutové zkoušky na všech sítích, integraci tlaku přes podkroky a srovnání obou oken P7.

[Plán a kritéria](../Plan-3D.md) · [Spuštění](../../Lab/Volume3D/README.md) · [Graf MARIN](v68/marin.html) · [Příkazy a diagnostika](v68/runs.txt)

**Výsledek** — D04 a D06 prošly. U D05 prošel vlastní kanál a výškové měrky v experimentu MARIN. Tlak při nárazu zůstává otevřený. Pro další vývoj volím MAC s VOF. Zapnutí ve hře zatím nedoporučuji. Výpočet umí oddělit proud od tůně, ale zatížení překážky podle něj zatím nelze spolehlivě určit.

## Co se počítá

- [FreeSurface](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Projection.cpp) pro každý podkrok obnoví soustavu tlaku, přidá gravitaci, opraví rychlost projekcí, ověří divergenci, přenese vodu a hybnost a aplikuje viskozitu. Jde o časově posunuté pořadí proti náčrtu v plánu. Díky tomu už první průtok po otevření vychází z opravených rychlostí. Tlak a reziduum popisují projekci těsně před transportem. Zveřejněná rychlost po přenosu a difuzi projde další projekcí na začátku příštího podkroku.
- [Geometrický přenos](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Advection.cpp) používá objemový zlomek α, normálu z rozdílu sousedních α a rovinu PLIC s polohou určenou z objemu. U nulové normály se přenáší rovnoměrný podíl. Každá stěna má jeden podepsaný tok. Při překryvu odchozích částí nebo nedostatku místa se sníží stejný tok u dárce i příjemce. Po vyčerpání průchodů se krok odmítne. Zaokrouhlení do mezí se účtuje v `roundoffM3`, odchylka přes 10⁻¹² mimo rozsah ukončí pokus.
- Kontrolní objem rychlosti na stěně dostává poloviny toků přilehlých buněk. Hybnost používá rychlost dárce. Explicitní výměna viskozitou je párová s volným skluzem a mezí Δx²/(6ν). Test symetrického víru odhalil chybějící polovinu toku u horního indexu osy. Po opravě vyšel poměr rychlostí s viskozitou a bez ní 0,96 podle diskrétního vztahu.
- Při α < 0,1 se voda dále přenáší a padá, ale netvoří tlakovou neznámou. Vzdálenost k nulovému přetlaku u volné hladiny se odhaduje jako větší z hodnot 0,1 Δx a (α − 0,5) Δx. To je aproximace citlivá na tenké vrstvy. Vzduch nemá vlastní dynamiku. Překážky obsazují celé buňky, stavidlo mění průchodnost stěn ve směru X od dna přes celou šířku. Obecné pohyblivé stěny, zdroje s volnou hladinou a vazba na Údolí jsou mimo tento režim.
- `Advection` je oddělený test předepsaného pohybu v periodickém boxu s průchody po osách. `Dynamics` z v67 zůstává výchozí. [Doménové rozhraní](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/Volume3D.h) zahrnuje pracovní paměť transportu, diagnostiku, příkazy stavidla a stejný společný mechanismus potvrzení jako v67.

## D04 · Kvádrová dávka

V periodickém boxu 1 × 1 × 0,25 m je 9 kg vody v kvádru 0,30 × 0,20 × 0,15 m. Posun rychlostí (1; 0; 0,25) m/s trvá 1 s. Při rotaci kolem svislé osy středem boxu je úhlová rychlost první polovinu sekundy π rad/s, druhou −π rad/s. Tabulka uvádí součet absolutních změn α dělený počátečním součtem α.

| Zkouška | Δt (ms) | 5 cm | 2,5 cm | 1,25 cm |
|---|---:|---:|---:|---:|
| Posun | 2 | 0,5034 | 0,2500 | 0,1606 |
| Posun | 1 | 0,5069 | 0,2566 | 0,1688 |
| Rotace | 2 | 0,1414 | 0,0641 | 0,0315 |
| Rotace | 1 | 0,1421 | 0,0642 | 0,0288 |

Na všech sítích α zůstalo v [0, 1], chyba těžiště po periodě byla nejvýše 0,517 buňky a L1 s prostorovým zjemněním klesala. Půlení Δt samo o sobě tvar soustavně nezlepšilo. Při dodatečné minutové zkoušce B1 na síti 5 cm vyšla chyba hmotnosti [při posunu](v68/translate-60-20-500.csv) 6,01 × 10⁻¹² kg nebo menší a [při rotaci](v68/rotate-60-20-500.csv) 7,20 × 10⁻¹³ kg nebo menší vůči mezi 9 × 10⁻⁶ kg. Po 60 periodách už L1 dosáhla 0,898 a 0,933, při rotaci se těžiště odchýlilo o 2,08 buňky. Jednoperiodová přesnost se dlouhodobě neudrží.

## D05 · Otevření kanálu

Voda z prostoru 1 × 0,5 × 0,5 m se v čase nula uvolní do kanálu 4 × 0,5 × 1 m. Odečet každých 10 ms do 1,15 s před návratem vlny. Výška je objem vody ve sloupci dělený plochou dna, mezi sloupci lineárně interpolovaný. Čas příchodu je první překročení 1 cm s lineární interpolací. Průběh je příčně symetrický. Jedna vrstva Y se přepočítá na šířku 0,5 m. [Výpočet přes celou šířku](v68/full-20-2000.csv) se od [symetrického](v68/channel-20-2000.csv) při Δx = 5 cm liší na měrkách nejvýše o 1,18 × 10⁻¹⁰ m.

| Δt (ms) | x (m) | Příchod při 5 cm (s) | 2,5 cm | 1,25 cm | Rozdíl posledních dvou | RMS (mm) |
|---|---:|---:|---:|---:|---:|---:|
| 0,25 | 1,5 | 0,24678 | 0,24293 | 0,24095 | 0,82 % | 2,19 |
| 0,25 | 2,5 | 0,54563 | 0,52086 | 0,50813 | 2,50 % | 4,04 |
| 0,125 | 1,5 | 0,24688 | 0,24305 | 0,24104 | 0,83 % | 2,16 |
| 0,125 | 2,5 | 0,54593 | 0,52119 | 0,50821 | 2,55 % | 4,04 |

Oba pevné kroky proběhly bez opakování a splnily 5 % a 20 mm. V doplňkovém běhu s maximem 0,5 ms se na nejjemnější síti opakovalo 16 pokusů kvůli rychlosti. Nejkratší přijatý krok byl 0,3125 ms. Běh proto do dvojice pevných kroků nepočítám.

### Výběr metody

Srovnání v celé šířce, 250 kg, stejná geometrie, okamžik otevření a měrky. PBF používá zrcadlené stěny, fyzikální viskozitu a odečet objemu částic v pásu širokém 2 Δx. Reference je [jemný VOF](v68/channel-80-8000.csv). Měří se shoda s tímto výpočtem, takže výsledek může zvýhodnit VOF. Časy jsou p95 výpočtu 10 ms simulace při maximálním kroku 1 ms na Ryzen 9 9950X3D, po jednom běhu s dalšími úlohami na PC. Výsledky nejsou zárukou herního výkonu.

| Metoda | Δx (cm) | RMS v 1,5 m (mm) | RMS v 2,5 m (mm) | p95 (ms) |
|---|---:|---:|---:|---:|
| VOF | 10 | 13,90 | 13,47 | 7,64 |
| VOF | 6,25 | 8,14 | 8,40 | 53,03 |
| VOF | 5 | 5,27 | 6,18 | 122,44 |
| PBF | 10 | 31,69 | 24,61 | 3,61 |
| PBF | 5 | 15,02 | 8,38 | 64,70 |

Pro mez 20 mm na obou měrkách byl nejrychlejší VOF 10 cm. Při společném rozpočtu 65 ms měl VOF 6,25 cm menší nejhorší RMS než PBF 5 cm. PBF 10 cm byl nejrychlejší celkově, ale obě měrky překročily mez. Objem zůstal zachován. Výsledky podporují další vývoj VOF. Přesnost nárazu, obnova stavu a průjezd v Údolí vyžadují další ověření.

## D05 · Nezávislý pokus MARIN

[Popis a souřadnice ComFLOW](https://www.math.rug.nl/~veldman/comflow/dambreak.html) udávají otevřenou nádrž 3,22 × 1 × 1 m, bránu na x = 2 m a hloubku vpravo 0,55 m. Překážka má rozsahy x = 0,67–0,83 m, y = ±0,20 m a z = 0–0,16 m. H2 leží na x = 1 m a H4 na x = 2,66 m, obě v rovině y = 0. P1 leží v bodě (0,831; −0,026; 0,025) m, P7 v (0,733; 0,026; 0,165) m. Pohyb brány byl velmi rychlý. Přesná časová nejistota není v tomto popisu uvedena. Používám okamžité otevření v čase nula.

Výpočet používá polovinu šířky se symetrií kolem y = 0 a prázdný prostor nad horním okrajem místo otevřené hranice. Překážka se vybírá podle středů buněk. Délka se zaokrouhluje na celé buňky, proto počáteční objemy pro 20, 30 a 40 buněk/m jsou 0,6600, 0,67833 a 0,67375 m³ oproti geometrickým 0,671 m³. Tento rozdíl je chyba geometrie před prvním krokem. Bilance každého běhu je vztažena k jeho skutečné počáteční zásobě. Tlak se čte v buňce čidla nebo v první tekutinové buňce směrem od povrchu překážky. Sloupce `h1_m`, `h2_m` znamenají v tomto scénáři H2 a H4.

Zdroj dat je [SPHERIC 2](https://www.spheric-sph.org/tests/test-02), [archiv případu](https://9449af45-2363-44f6-8b03-03b6b7c2aee5.usrfiles.com/archives/9449af_6ce73873d6d04315853e481c337dbfca.zip), vydání 1.1 z března 2006. [Vyhodnocení](../../Tests/Reference/SurfaceChecks.py) ověřuje SHA-256 archivu. List `Experimental_data` v `test_case_2_exp_data.xls` obsahuje 7 395 vzorků v s, m a Pa. Rozteč je přibližně 0,981–1,007 ms. Prvních 2 000 bodů v intervalu 0–2 s porovnávám s lineárně interpolovanou simulací bez časového posunu a bez odečtení pozadí. Impuls je lichoběžníkový integrál přetlaku se znaménkem v původním vzorkování včetně interpolovaných konců. Údaje o prostorovém rozlišení čidel a jejich kalibrační nejistotě nejsou v použitých časových řadách. V prvních 0,1 s má P1 pozadí −26,8 ± 22,3 Pa, P7 má 6,9 ± 34,8 Pa (průměr ± směrodatná odchylka). To popisuje šum konkrétního záznamu.

### Předem zvolená okna

P1 od 0,30 do 0,65 s dává 1 640,34 Pa·s a špičku 11 239,4 Pa. U P7 jsem původní interval 0,40–0,90 s zvolil příliš brzy. Obsahuje zejména šum, integrál 2,991 Pa·s a maximum 72,6 Pa. Ve všech bězích v tomto okně vychází na P7 nula, tedy formálně 100% chyba impulsu i špičky. Výsledek ponechávám v hodnocení. Pozdější okno 0,90–1,40 s vybrané podle měření je dodatečná diagnostika. Dává 92,98 Pa·s a špičku 901 Pa. Nejde o nové akceptační kritérium.

| Δx (cm) | Max. Δt (ms) | H2 RMS (mm) | H4 RMS (mm) | P1 chyba impulsu | P1 chyba špičky | P7 později (Pa·s) | P7 později chyba špičky |
|---|---:|---:|---:|---:|---:|---:|---:|
| 5 | 2 | 24,22 | 8,97 | 22,18 % | 25,21 % | 246,93 | 58,84 % |
| 5 | 1 | 24,06 | 8,90 | 21,85 % | 21,70 % | 247,79 | 50,20 % |
| 3,33 | 1 | 15,89 | 6,31 | 6,34 % | 3,60 % | 241,86 | 616,83 % |
| 2,5 | 1 | 29,23 | 6,84 | 15,12 % | 19,56 % | 64,71 | 5,02 % |

Obě výšky splnily mez 30 mm. Chyba impulsu P1 splnila mez 15 % pouze na prostřední síti. Při Δx = 2,5 cm byl impuls 1 392,40 Pa·s a chyba 15,115 %. Pozdější impuls P7 se na této síti lišil o 30,41 %. Zjemnění zatím neukazuje soustavnou konvergenci. [Nejjemnější běh MARIN](v68/marin-40-1000.csv) trval 642 s pro 2 s děje. Po 165 opakováních přijal 2 354 podkroků v rozsahu 0,3125–1 ms. Nejvyšší relativní reziduum projekce nepřekročilo 5 × 10⁻⁸. To dokládá přesnost řešení sestavené soustavy, fyzikální chybu modelu tím nelze vyloučit.

[Kontrolní odečet po 1 ms](v68/sensor-20-1000.csv) na síti 5 cm při Δt = 1 ms dal špičku P1 17 989 Pa oproti 8 801 Pa při ukládání po 10 ms. Chyba impulsu P1 klesla na 20,62 %. Pozdější impuls P7 se změnil z 247,79 na 247,89 Pa·s. Častější výstup ovlivní i hranice potvrzovaných intervalů. Na této síti samotné zvýšení vzorkování neshodu neodstranilo. [Graf](v68/marin.html) pro čitelnost průměruje měření do 10ms úseků, číselné hodnocení výše používá původní vzorky.

## D06 · Proud nad vzduchem

[Oddělená dávka](v68/fall-80-8000.csv) má v řezu rozměr 0,30 × 0,20 m. Začíná s rychlostí 0,8 m/s v X a nulovou svislou rychlostí. Spodní okraj je 0,5 m nad hladinou tůně. U příčně symetrického případu počítám jednu vrstvu Y. Do kontaktu sleduji těžiště vody nad původní hladinou proti z(t) = 0,75 − 9,81 t²/2. Po kontaktu se tento odečet může míchat s vodou v tůni. Kontaktem rozumím první spojitý mokrý sloupec s α ≥ 0,5 od dna do výšky 5 cm nad hladinou v šířce dávky. Samotná osa dávky může zůstat nad vzduchovou kapsou. Časové rozlišení odečtu je 2 ms.

| Δt (ms) | Kontakt při 5 / 2,5 / 1,25 cm (s) | Největší chyba z do kontaktu (mm) |
|---|---|---|
| 0,250 | 0,310 / 0,312 / 0,314 | 5,69 / 1,42 / 0,58 |
| 0,125 | 0,308 / 0,312 / 0,314 | 5,55 / 1,32 / 0,50 |

Pro volný pád vychází 0,31928 s. Největší odchylka kontaktu byla 3,54 % nebo menší. Pokles těžiště o půl metru vyšel ve všech šesti případech na 0,320 s. V [samostatné prostorové nádrži s hranou](v68/jet-40-1000.csv) byl v čase 0,20 s ve sloupci x = 0,7125 m mokrý střed buněk do výšky 0,1375 m a znovu od 0,5875 do 0,7125 m. Mezi tůní a padajícím proudem byla vrstva s α < 0,01. Oddělení vyšlo i [na hrubší síti](v68/jet-20-1000.csv).

## Ověření a další postup

Na Windows prošlo 285/285 testů Release včetně inventáře a krátkého profilu, 30/30 prostorových testů Debug a pět skupin [testů transportu](../../Tests/Core/TransportTests.cpp) pod MSVC AddressSanitizerem. Kontroly pokrývají obousměrný průchod periodickou hranicí, hybnost ve třech osách, viskozitu, částečnou hladinu v klidu, limity paměti, nesprávné příkazy a společné odmítnutí dvou nádrží. UE 5.9 sestavil FluidJendaLabEditor Win64 Development a potvrdil `FluidJendaVolume68 PASS` i `FluidJendaSmoke PASS` v režimu bez grafiky a zvuku. Tyto kontroly prověřují kód a syntetické meze. Nezávislá zkouška vrací zvlášť neúspěch, dokud nebude splněn D05.

1. Před novým porovnáním určit z nezávislého záznamu okamžik otevření a okno prvního smáčení P7. Zachovat i původní protokol.
2. Ukládat každý podkrok při prvním dopadu na překážku. Změřit samostatně vliv schodovité geometrie, prostorového průměrování čidla, prahu α, práce tlaku a chybějícího vzduchu. Dnešní data příčinu neizolují.
3. Pro dlouhé transporty zpřesnit normály a přenos v rozích. Pokud se prokáže, že chybu působí rozmazání rozhraní nebo ztráta rotace, porovnat APIC na stejné tlakové mřížce. Znovu vyhodnotit všechny meze před rozhodnutím o integraci.
