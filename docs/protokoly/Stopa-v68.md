# v68 · Šířka stopy při návratu vody na překážku

**D05 zůstává otevřené.** Při samostatném vrhu se podařilo zmenšit rozptyl místa zásahu a předat dnu přes 98 % očekávaného svislého impulsu. Při protržení hráze je zatížení P7 dál silně závislé na rozlišení. Samotné zúžení stopy nestačí. Nové postupy jsou pokusné, výchozí režim jádra a [nádrž v69](../Nadrz-v69.md) je nezapínají.

[Graf všech sítí a zatížení P5 až P8](v68-stopa/porovnani.html) · [Tabulka 140 porovnání](v68-stopa/porovnani.csv) · [Postup opakování](../../Lab/Volume3D/README.md) · [Předchozí pokus](Vystrik-v68.md)

## Kde se stopa rozšiřovala

[Dosavadní přenos](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Advection.cpp) dokázal správně posouvat těžiště oddělené vody a přitom ji rozptylovat. V rovnoměrném proudu zvětší jeden krok rozptyl polohy o `C(1 − C) Δx²`. Číslo `C = |u| Δt / Δx` říká, jakou část buňky voda za krok urazí. Při dělení času na stále menší kroky tato chyba za celý let nezmizí.

Volba `--compact` upraví dvě po sobě jdoucí přenesená množství ve stejném směru. První zvýší o stejné množství, o jaké druhé sníží. Změny objemu v trojici buněk jsou `−q, +2q, −q`. Mají nulový součet i první moment a zmenší druhý moment o `2q Δx²`. Korekce vychází z místního toku a je omezena zásobou dárce, průřezem a směrem toku. Konečný limit zaplnění příjemce má přednost a může změnit polohu těžiště. Metoda nezavádí samostatné trajektorie každé kapky. V testu krychle s osmi naplněnými buňkami kontrolujeme první i druhý moment pro všech osm kombinací směrů pohybu.

Volba `--isolated` navíc vyžaduje, aby dárci i jejich sousedé přes otevřené stěny měli zaplnění pod 10 %. Tím se omezuje zásah do hustšího listu vody. Hranice vychází z dosavadního prahu tlakové projekce. Nezávisí na poloze čidel ani na měřeném tlaku.

## Co se dělo u povrchu

- Rychlost pádu na společné stěně se dříve mísila s klidným filmem. Volba `--capture` oddělí svislou rychlost řídkého přítoku od filmu a započítá nárazu jen přijatou hmotu krát její příchozí normálovou rychlost. Část vody zadržená omezením toku impuls nepředá.
- Poslední svislá dráha ze středu dárce k vodorovné stěně je `(0,5 + β) Δx`, kde β je volný podíl přijímající buňky. U mělkého řezu rozhoduje o přechodu filmu do tlakové projekce výška vody `α β Δx`. Zcela zaplněná buňka zůstává v projekci. Platí pro vodorovné dno s otevřeným horním průřezem. V prostorově složitém rohu jde stále o aproximaci.
- `--reservoir` zachovává poslední necelou buňku zásobníku včetně jejích příčných průřezů. Voda začíná na x = 2 m, končí na x = 3,22 m, má výšku 0,55 m a objem 0,671 m³. Kvádr má objem 0,01024 m³. Obě hodnoty kontroluje laboratoř při přípravě každé sítě.

## Zkouška samostatného vrhu

Z jedné buňky se 4 % vody vypouštíme vodu rychlostí 1,5 m/s vzhůru a 0,3 m/s do strany. Na šestnácti ploškách pod celým vrhem sčítáme svislý impuls a jím vážíme místo a čas kontaktu. Značka σ udává směrodatnou odchylku polohy zásahů. Menší hodnota znamená užší stopu. Počáteční rozměr dávky se mění s velikostí buňky, proto porovnáváme vždy dvě metody na stejném dělení.

| Dělení na metr, krok 1 ms | Původní σ | Po korekci a oddělení filmu | Zúžení |
|---:|---:|---:|---:|
| 20 | 82,05 mm | 45,64 mm | 44 % |
| 32 | 63,50 mm | 32,06 mm | 50 % |
| 40 | 55,66 mm | 27,22 mm | 51 % |

[Dosavadní dopad](v68-stopa/Landing.csv) · [Pouze korekce rozptylu](v68-stopa/Compact.csv) · [Oddělení filmu](v68-stopa/Capture.csv) · [Opačný směr](v68-stopa/CaptureReverse.csv)

Na rovném dně původně chybělo 32,5 až 33,8 % očekávaného impulsu. Po oddělení filmu je chyba nejvýše 1,41 %. Pro obě orientace a kroky 0,5 / 1 / 2 ms je chyba místa do 0,61 mm a času do 1,95 ms. Makroskopická stopa je pořád rozložená přibližně přes jednu buňku v měřítku σ. Na nejhrubší síti přesahuje rozteč sousedních čidel přibližně 37 mm.

Na [desce ve výšce 16 cm](v68-stopa/Plate.csv) a v [opačném směru](v68-stopa/PlateReverse.csv) kontrolujeme dělení 20, 22, 24, 26, 28, 30, 32, 36 a 40 buněk/m. Prošlo všech 54 případů i [27 opakování s omezením na řídké kapky](v68-stopa/Isolated.csv). Na dělení 24 zbývá nad deskou pouhých 16 % výšky buňky. Chyba impulsu zde před opravou hranice filmu při kroku 0,5 ms dosahovala 18,3 %. Po opravě klesla pod 0,7 %.

## Srovnání s měřením MARIN

Výsledky níže používají nezměněné [vyhodnocení](../../Tests/Reference/SurfaceChecks.py). P7 má mezi 0,90 a 1,40 s naměřeno 92,98 Pa·s, přípustné pásmo je 79,04 až 106,93 Pa·s. Samostatně zůstává původní interval D05 od 0,40 do 0,90 s s referencí 2,99 Pa·s. U úplného posouzení se zároveň požaduje impuls P1 s chybou nejvýše 15 %, střední kvadratická odchylka hladin H2 a H4 nejvýše 30 mm a relativní změna objemu do 10⁻⁶.

V hlavní řadě a na mezisítích je dělení na metr ve směrech X a Z nejméně 32. U krychlí je dělení stejné ve všech třech směrech. Každý řádek přidává k předchozímu jednu změnu. První tři číselné sloupce hodnotí jen impuls P7 v okně nárazu. Poslední dva hodnotí celou sadu v příslušném okně.

| Varianta | Hlavní / 10 | Mezisítě / 12 | Krychle / 6 | Vše při nárazu / 28 | Původní D05 / 28 |
|---|---:|---:|---:|---:|---:|
| Původní odpor a let | 6 | 9 | 3 | 14 | 0 |
| Stopa, korekce rozptylu | 4 | 12 | 0 | 16 | 0 |
| Objem, přesná délka nádrže | 5 | 11 | 0 | 16 | 0 |
| Dopad, oddělení filmu | 5 | 9 | 0 | 14 | 0 |
| Kapky, omezení korekce na řídkou vodu | 3 | 10 | 3 | 15 | 0 |

Samotné P7 v poslední variantě vyhovělo v **16 z 28** běhů oproti původním **18 z 28**. Na hlavní síti 32 × 20 × 32 při 1 ms se výsledek přiblížil měření ze 41,36 na 64,77 Pa·s. Na 36 × 36 × 36 při stejném kroku naopak vzrostl z 98,61 na 113,09 Pa·s a překročil horní mez. Ani při jednotném počátečním objemu tedy nelze předpokládat sbíhavost. Největší relativní změna objemu poslední varianty byla menší než 8,1 × 10⁻¹².

Průměr absolutních relativních chyb P7 přes všech 28 kombinací klesl z 19,33 % na 18,09 %. Menší průměrná chyba se tedy v tomto případě pojí s menším počtem vyhovujících běhů. V poslední variantě vyhověly P1 a H4 ve všech 28 případech, H2 ve 22. Na žádné hlavní síti nedosáhl příspěvek P7 do 1,20 s ani 0,001 Pa·s.

## Proč nestačí celkový impuls P7

Pro poslední variantu na síti 32 × 30 × 32 při kroku 1 ms vyjde chyba celkového impulsu P7 pouze +5,37 %. Sousední čidla však ukazují, že výpočet přesouvá příliš mnoho zatížení k zadní hraně. P5 je nejblíž přitékající vodě, P8 nejdál.

| Impuls od 0,90 do 1,40 s [Pa·s] | P5 | P6 | P7 | P8 |
|---|---:|---:|---:|---:|
| Měření | 96,64 | 81,48 | 92,98 | 47,09 |
| Původní přenos | 31,75 | 15,78 | 90,86 | 169,49 |
| Poslední varianta | 32,61 | 15,45 | 97,98 | 177,57 |

Do 1,20 s bylo na P7 naměřeno 19,28 Pa·s. Výpočet do stejné chvíle přenesl jen 0,00045 Pa·s. To je současně celý příspěvek samostatných kapek v okně nárazu. Tlak v intervalu 10 ms poprvé překročí desetinu nejvyššího naměřeného průměru v 1,27 s, v experimentu už v 1,07 s. Průtokem vážené místo sestupu v řezu do 1,20 s je na x = 0,573 m, přibližně 9,7 cm za hranou kvádru. Zúžení stopy samostatných kapek nemůže samo doplnit chybějící první část nárazu souvislé vody.

## Co ovlivní výsledek

[Kontrolní běhy s jinou četností výstupu a s odvětráním](v68-stopa/kontrola.csv) mají vždy maximální krok 1 ms. V laboratoři lze zopakovat příkaz z [návodu](../../Lab/Volume3D/README.md) pro `marin 20 1000 200` a `sensor 20 1000 200` nebo pro `marin 30 1000 200` a `vent 30 1000 200`. Pro řadu „dopad“ vynech `--isolated`, pro řadu „kapky“ ho ponech.

- **Časování.** Na síti 32 × 20 × 32 vychází při výstupu po 10 a 1 ms v řadě „dopad“ 85,10 a 98,07 Pa·s. V řadě „kapky“ je to 64,77 a 48,13 Pa·s. Po sečtení deseti po sobě jdoucích milisekundových vzorků se integrál v obou případech zachoval. Rozdíl vzniká už při výpočtu. [Laboratoř](../../Lab/Volume3D/SurfaceLab.cpp) požaduje postup vždy na čas dalšího záznamu. [Plánovač kroku](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/VolumeStep.cpp) rozdělí každé okno podle aktuální meze stability. Při neúspěchu se okno půlí. U poslední varianty se tím rozvrh změnil z 2 614 podkroků s 57 opakováními na 3 337 s 9 opakováními.
- **Vzduch.** Na síti 32 × 30 × 32 po odvětrání vzrostl impuls v řadě „dopad“ ze 104,75 na 106,52 Pa·s. V řadě „kapky“ stoupl z 97,98 na 98,73 Pa·s. Tato jednotlivá kontrola nevysvětluje rozdíly mezi všemi sítěmi.
- **Umístění sond.** P7 leží na x = 0,733 m. U P5, P6 a P8 může zvolený bod zasáhnout roh bez uzavřené dolní stěny. Laboratoř v takovém případě měří ve středu nejbližší dostupné plošky a vypíše souřadnice `probes_x`. Některé odečty na hrubé síti proto nejsou nezávislé. Průtokem vážené x sestupu v řezu nad kvádrem je ukazatel dráhy, skutečné místo nárazu z něj samotného nelze určit.

## Ověření a nejbližší postup

- Prošlo 314 testů v sestavení Release, 59 kontrol přenosu, projekce a objemu v Debug a 24 skupin přenosu s kontrolou paměti AddressSanitizer. Prošel samostatný soubor syntetických kontrol hladiny. Seznam testů pro průběžnou kontrolu nyní zahrnuje i 12 dříve registrovaných testů, které v něm chyběly.
- V UE 5.9 se projekt sestavil. V režimu bez grafiky prošly Volume67, Volume68, Volume68Air, Tank69 a Smoke. Přesnost P7 se ověřuje samostatně v laboratoři.
- Při opakování krychlové sítě 20 buněk/m a kroku 1 ms bez sledování řezu se všech 201 časových vzorků shodovalo ve všech 28 sloupcích u původní varianty i postupně přidaných voleb pro stopu, objem a dopad. Stejnou kontrolu u poslední varianty jsme provedli pro dělení 32 × 20 × 32.
- Další pokus má nejprve oddělit rozvrh fyzikálních podkroků od ukládání výsledků. Nad stejným uloženým průběhem vyhodnotit intervaly 1 a 10 ms a samostatně ověřit shodu po přerušení a obnovení. Potom sledovat čelo souvislého listu od odtržení po první kontakt, porovnat spodní okraj, průtok a rozložení P5 až P8 s časovanými snímky. Zachovat společné parametry pro všechny sítě a oddělit oba intervaly P7.
