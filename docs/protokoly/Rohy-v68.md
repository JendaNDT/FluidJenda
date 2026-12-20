# v68 · Tlak a obtékání svislých hran

**P7 vyhověl ve 24 z 28 případů, dříve v 18.** Uspěly všechny hlavní i mezilehlé kombinace. Zbývají čtyři krychlové sítě. `--corners` zůstává pokusná, standardně vypnutá volba. [Nádrž v69](../Nadrz-v69.md) se tím nemění.

Pokus navazuje na [přenos hybnosti ve volném letu](Hybnost-v68.md). Sledujeme impuls na P7 od 0,90 do 1,40 s. Měření je 92,983 Pa·s, přípustné rozmezí při ±15 % přibližně 79,04 až 106,93 Pa·s. Zůstává i původní zkouška D05 s jiným oknem od 0,40 do 0,90 s. Žádné z těchto oken se neposouvá podle vypočteného dopadu.

[Časové průběhy](v68-rohy/porovnani.html) · [P5 až P8, hladiny a objem](v68-rohy/porovnani.csv) · [Pořadí](v68-rohy/poradi.csv) · [Příchod](v68-rohy/prichod.csv) · [Krok a záznam](v68-rohy/casovani.csv) · [Opakování](../../Lab/Volume3D/README.md)

## Porovnání P7

| Řada | S hybností | Navíc s opravou rohů |
|---|---:|---:|
| Hlavní | 10/10 | 10/10 |
| Mezilehlá | 6/12 | 12/12 |
| Krychlová | 2/6 | 2/6 |
| Celkem | 18/28 | 24/28 |

Průměr absolutních procentních chyb P7 klesl z 22,50 na 13,90 %, medián z 6,95 na 6,50 %. Mez platí pro každý případ zvlášť. Při podélném a svislém dělení 32 buněk/m a příčném dělení 24 klesl impuls ze 155,89–165,53 na 102,76–104,73 Pa·s. Při příčném dělení 28 klesl ze 116,32–126,43 na 102,30–104,34 Pa·s. Těchto šest běhů nově vyhovuje i kontrole celého nárazu. Výrazné zatížení P7 v nich začíná až v 1,29–1,30 s, v měření už v 1,07 s.

### Co udělá poloha na síti

[Samostatný pokus](v68-rohy/posun.csv) používá krok do 1 ms. V druhém sloupci je vždy původní případ. Třetí sloupec posouvá příčnou síť o polovinu buňky, na obou koncích zůstávají poloviční buňky a celý průřez nádrže je zachován. Polohy překážky, stavidla i sond se v tomto pokusu nemění. Poslední dva sloupce ponechávají původní síť a posouvají překážku se sondami ve směru X. Tím se mění i vzdálenost od stavidla. Všechny impulsy jsou v Pa·s.

| Krychlová síť (buněk/m) | Původní poloha | Posun sítě Y | Překážka −10 mm | Překážka +10 mm |
|---:|---:|---:|---:|---:|
| 20 | 154,03 | 140,80 | 161,95 | 155,97 |
| 22 | 30,11 | 175,49 | 41,66 | 21,96 |
| 24 | 91,70 | 72,13 | 46,08 | 148,10 |
| 26 | 154,32 | 151,56 | 63,15 | 145,23 |
| 28 | 90,21 | 53,07 | 67,85 | 83,30 |
| 30 | 115,21 | 2,79 | 79,77 | 98,50 |

Na síti 22 je při posunu příčné sítě P1 téměř stejný (1686,70 a 1686,13 Pa·s). P7 se přesto výrazně mění. I před vážením smáčením se mění ze 69,05 na 194,21 Pa·s. U sítě 30 naproti tomu posunutá síť dává před vážením 87,01 Pa·s a po vážení jen 2,79 Pa·s. Odhad doby smáčení z posledních odečtů po 10 ms tam odpovídá pouhým 3,06 ms plného pokrytí. To ukazuje na dva problémy, rozložení tlaku v proudu a stav kontaktu u dna. Přímý příspěvek kapek na P7 je v obou případech pod 0,01 Pa·s. Vliv kapek na další pohyb tím není vyloučen.

Samostatný běh s volbou `--crest` zachová u všech šesti dělení původní polohu překážky, příčné dělení a krok do 1 ms. Podélné a svislé dělení se zvýší na 32 buněk/m, tedy přes pět buněk na výšku překážky. V této řadě vyhoví všech šest impulsů P7. Jde o případy již zahrnuté v hlavní a mezilehlé řadě. Hrubé krychlové případy se hodnotí dál ve vlastním rozlišení.

## Co samotný impuls P7 nepostihne

Celé zkoušce nárazu vyhovuje 21/28 případů oproti 15/28 dříve. Vedle P7 se kontroluje P1, hladiny a objem. U dělení 36 při 1 a 0,5 ms a krychlové sítě 24 je P7 v mezích, ale odmocnina ze střední kvadratické chyby hladiny H2 přesahuje 30 mm. Na krychlové síti 30 nevyhoví H2 ani P7. Největší chyba H2 vzrostla z 31,36 na 32,32 mm. H4 zůstává pod 6,43 mm. Původní zkoušce D05 nevyhověl žádný případ ani před úpravou, ani po ní.

| Sonda | Naměřený impuls (Pa·s) | Medián před úpravou (Pa·s) | Medián po úpravě (Pa·s) |
|---|---:|---:|---:|
| P5 | 96,64 | 31,54 | 31,54 |
| P6 | 81,48 | 22,54 | 20,24 |
| P7 | 92,98 | 95,90 | 94,58 |
| P8 | 47,09 | 178,84 | 178,67 |

Medián nástupu výrazného tlaku na P7 je 1,29 s, tedy o 220 ms později než v měření. Medián polohy zatížení je posunut o 37,7 mm k nižšímu X. P5 a P8 jsou pomocné sondy. Pokud jejich poloha vychází do řady bez celé spodní stěny, laboratoř vypisuje skutečnou náhradní polohu ve sloupcích `x5_m` a `x8_m`. P7 zůstává na původním místě. Přesnější impuls P7 proto sám o sobě nepotvrzuje správné rozložení síly.

## Kdy vzniká chyba na hrubé síti

[Rozklad podle smáčení](v68-rohy/smaceni.csv) přiřazuje každý přijatý podkrok do jedné ze tří skupin podle pokrytí P7 vodou. Meze 1 % a 99 % slouží pouze k rozboru. Do výsledného impulsu vstupují všechny podkroky beze změny.

| Buněk/m | Doba s pokrytím od 99 % (ms) | Impuls při pokrytí od 99 % (Pa·s) | Celý impuls P7 (Pa·s) |
|---:|---:|---:|---:|
| 20 | 307,0 | 150,80 | 154,03 |
| 22 | 0,0 | 0,00 | 30,11 |
| 24 | 0,0 | 0,00 | 91,70 |
| 26 | 178,3 | 147,18 | 154,32 |
| 28 | 43,1 | 51,48 | 90,21 |
| 30 | 43,5 | 49,64 | 115,21 |

Na sítích 20 a 26 je i samotný příspěvek při téměř úplném pokrytí nad horní mezí. Změna odečtu při částečném smáčení by to nevyřešila. Na sítích 22 a 24 se naopak takové pokrytí během sledované půlsekundy vůbec nevyskytlo. Už před vážením vychází na síti 22 jen 69,05 Pa·s. Je třeba sledovat také pohyb vody v sousedních sloupcích a dobu, po kterou zůstává na horní ploše.

V samostatných pokusech jsme sledovali postup spodního rozhraní podle svislé rychlosti a polohu těžiště tenké vrstvy v buňce. Ani jeden odhad sám neopravil sítě 20 a 22. Další pokus zohlednil, zda už má buňka při výpočtu tlaku otevřenou cestu ke vzduchu. U částečně smáčené stěny bez takové cesty jsme odhadli průřez mezery ze suché části a vzdálenost k rozhraní z poloviny výšky vody. Na síti 22 se impuls zlepšil na 101,27 Pa·s, ale na 28 vzrostl na 121,30 Pa·s. Tyto pokusy do výsledné metody ani tabulky úspěšnosti nezahrnujeme.

## Proč záleží na průřezu

Na síti, kde hranou kvádru prochází jedna buňka, mohou mít její protilehlé stěny velmi různá otevření. Při dosavadním výpočtu tlaku se náplň dělila napůl, pokud byly obě stěny alespoň trochu otevřené. Malým otvorem pak musí tlak urychlovat stejnou hmotnost jako velkým. Při úplném uzavření přitom celá hmotnost připadá na zbývající otvor.

V [tlakové projekci](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Projection.cpp) zkoušíme pro obě otevření stejně dlouhý sloupec vody. Z hmotnosti m připadají na protilehlé stěny podíly m A₁/(A₁ + A₂) a m A₂/(A₁ + A₂). Součet je opět m. Při stejně velkých otvorech zůstává dělení napůl. Nenásobíme impulsy čidel žádnou opravnou konstantou.

- Úprava se použije v buňce protnuté svislou hranou, pokud půdorys pevné části zakrývá střed sloupce. U kvádru rovnoběžného s osami lze délku pevné části v každém vodorovném směru určit z objemu pevné části a rozdílu ploch protilehlých otvorů. Stačí tak porovnat obě délky s polovinou rozměru buňky. Na horní vrstvě se výška pevné části v poměru vykrátí. Okraje nádrže a rovina symetrie se za hranu nepovažují.
- Jde o geometrický odhad setrvačnosti při působení tlaku. Přenos rychlostí s proudem nadále používá původní poloviny sousedních buněk. Odhad nepředstavuje samostatné rozlišení obou proudů kolem rohu. Není ověřen pro šikmé stěny ani více těles uvnitř jedné buňky.
- Při vývoji jsme na stejných případech zkoušeli i dělení podle ploch na všech svislých hranách. Zlepšilo obě citlivé mezisítě, ale zhoršilo krychlovou síť 28 na 69,67 Pa·s a hlavní síť 36 při 1 ms na 108,14 Pa·s. Celou sadu proto nelze považovat za nezávislé ověření volby pravidla. Přechod přes střed buňky je skokový. Před nasazením je nutná kontrola dalších poloh.

## Bilance a příčný profil

Nová volba `--sides` využívá [odečet skutečně přijatých toků](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Advection.cpp) po omezení výtoku i přítoku. Uvažujeme celé sloupce nad horní plochou kvádru. Vylučujeme řady, které jsou nad ní jen částečně. V každém podkroku se přírůstek objemu musí rovnat čistému přítoku čelem minus odtok zadem a bokem plus návrat bokem. Součet zahrnuje zrcadlovou polovinu nádrže. Opakované neúspěšné pokusy se do bilance nezapočítají.

- [Bilance](v68-rohy/bilance.csv) uvádí i přesné polohy kontrolních rovin. Ty se s dělením mění. Odtok bokem je přechod přes rovinu uvnitř půdorysu nebo právě na hraně. Příčnou hybnost odchozí vody odhadujeme jako součet ρ ΔV vᵧ z rychlosti na stěně před přenosem. Nejde o celkovou reakci překážky.
- [Profil](v68-rohy/prurez.csv) zahrnuje sondy uprostřed každé řady v x = 0,733 m ve stejném časovém okně jako P7. P7 zůstává v y = 0,026 m. [Výchozí bilance](v68-rohy/puvodni/bilance.csv) a [výchozí profil](v68-rohy/puvodni/prurez.csv) jsou z kontrolních běhů po 1 ms do 1,40 s bez úpravy rohů.
- Při dělení 32 × 24 × 32 buněk/m a kroku do 1 ms klesl boční odtok z 8,43 na 8,21 l. Ve čtyřech příčných řadách klesl impuls ze zhruba 157, 131, 107 a 68 na 107, 87, 77 a 37 Pa·s. Malá změna celkového odtoku tedy provází podstatnou změnu rozložení zatížení.

## Samostatné kontroly

[SideFlow](../../Tests/Core/TransportTests.cpp) zahrnuje 40 průtoků podél boku v obou vodorovných osách, obou směrech, při dvou příčných měřítkách a pěti otevřeních. Ověřuje součin průřezu, rychlosti a času, nulový boční přenos a zachování rychlosti uvnitř proudu. Dalších 64 případů s jedinou plnou buňkou porovnává tlak s přímým řešením rovnice kontinuity pro čtyři otočení rohu, osm řezů a dvě měřítka. Tyto kontroly ověřují výpočet zvoleného pravidla. Jeho fyzikální přesnost se musí hodnotit zvlášť proti měření.

V 28 případech byla největší relativní změna celkového objemu menší než 1,02 × 10⁻¹¹. Největší rozdíl mezi změnou objemu nad překážkou a součtem toků v podkroku byl 9,61 × 10⁻¹⁷ m³. Všech 15 kontrolních běhů bez úpravy rohů dalo do 1,40 s stejný výstup jako původní řada. S úpravou se změnilo 7 z 28 výsledných souborů. Při dělení 32 × 24 × 32 a kroku do 1 ms se celý dvousekundový výstup shodoval bajt po bajtu i po vypnutí pozorování toků.

V šesti dvojicích záznamů po 1 a 10 ms souhlasily fyzikální kroky, opakování i kontrolní řezy. Největší rozdíl integrálů byl pod 5,01 × 10⁻¹² Pa·s. Zkouška odmítla tři posunuté případy vydávané za původní, šest záměrně poškozených bilancí a sedm vadných záznamů smáčení. Po přidání odečtů smáčení jsme zopakovali všech šest krychlových běhů. Hlavní výstup zůstal shodný bajt po bajtu a v každém bloku souhlasily součty impulsů před vážením i po něm.

Prošlo 327/327 testů sestavení Release, 72/72 vybraných testů Debug a 32 skupin s kontrolou paměti AddressSanitizer. Kontrolou paměti prošla i laboratoř. Sestavení editoru UE 5.9 a pět kontrol včetně vzduchu a nádrže v69 prošly bez grafiky. Pokusnou fyziku jsme ověřovali v laboratoři, v Unrealu výchozí režim. [Porovnání MARIN](../../Tests/Reference/StreamComparison.py) vrací kód 1. [Samostatné vyhodnocení](../../Tests/Reference/SurfaceChecks.py) potvrdilo shodná rozhodnutí o nárazu i D05 ve všech 56 záznamech.
