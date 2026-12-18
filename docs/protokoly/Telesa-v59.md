# Tělesa ve vodě · v59

[Ukázky a měření](https://github.com/JendaNDT/FluidJenda/releases/tag/v59) · [Reprodukce a popis dat](../../Lab/Bodies/README.md) · [Rozhraní jádra](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/BodyTank.h) · [Převzetí v59](../Plan-v58-v64.md#v59)

**Hlavní výsledek.** Uvolněný plovák předá energii vlnám. Při průjezdu lodi se druhá bedna pohne i bez přímého kontaktu. V nádrži 90 × 60 cm vytvořila loď tažená rychlostí 55 cm/s za zádí výchylku až 3,77 mm. Stojící trup žádnou brázdu nevytvořil.

Jde o samostatné výpočty C++ v uzavřené pravoúhlé nádrži. Plovák a koule mají svislé vedení. Loď je vedená podél osy x. Šest stupňů volnosti ověřuje oddělená částicová zkouška nádoby. Propojení s Chaos, testovací mapa, uspání, probuzení, změna vlastníka a zánik aktéra čekají na UE5. Naměřené hodnoty charakterizují tento model. Kalibrace proti opravdové lodi a kameni zůstává otevřená.

## Loď a bedna

Trup má hmotnost 180 g. Tah drží rychlost 0,60 s, pak loď dojíždí bez motoru. Celý pokus trvá 2 s. Kladné rychlosti míří doprava. Měrky jsou 7,8 cm před a za středem ve směru dráhy. Tabulka udává největší absolutní výchylky od průměru přes všechny fyzikální kroky. Rozsah bedny je rozdíl nejvyšší a nejnižší polohy. Bedna má půdorys 6 × 6 cm, výšku 4 cm a hmotnost 72 g.

| Tah (cm/s) | Hloubka (cm) | Příď (mm) | Záď (mm) | Rozsah bedny (mm) | Práce tahu (mJ) | Konec (cm/s) |
|---:|---:|---:|---:|---:|---:|---:|
| 0 | 12 | 0 | 0 | 0 | 0 | 0 |
| 30 | 12 | 0,748 | 0,863 | 0,345 | 18,83 | 1,94 |
| 55 | 12 | 1,171 | 3,767 | 2,041 | 62,35 | 3,46 |
| −55 | 12 | 1,171 | 3,767 | 2,041 | 62,35 | −3,46 |
| 30 | 7,5 | 0,848 | 0,872 | 0,488 | 18,77 | 1,80 |
| 55 | 7,5 | 1,554 | 3,743 | 2,202 | 62,08 | 3,44 |

### Jak se voda a tělesa ovlivňují

[BodyTank](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/BodyTank.cpp) používá stejné gravitační a kapilární módy jako [v57](Vlny-v57.md). Střední výška odpovídá součtu objemu vody a vytlačeného prostoru dělenému plochou nádrže. Vlny mají nulový průměr.

- Plovák měří výšku a svislou rychlost přes stejnou Gaussovu stopu, kterou předává tlakovou reakci. Statický vztlak vyvažuje tíhu. Při změně ponoru je tuhost ρg·S·A/(A−S), kde A je plocha nádrže a S půdorys bedny. Odpor je 0,85 N·s/m krát relativní rychlost.
- Trup měří podélnou rychlost z prostorové derivace rychlostního potenciálu. Stopu aproximuje elipsa se směrodatnými odchylkami 45 a 24 mm. Podélný odpor má koeficient 0,35 N·s/m. Stejná prostorová váha převádí opačnou sílu do módů. Brázdu tvoří změna výšky vody. Pěna ani vykreslený tvar trupu do výpočtu nevstupují.
- Implicitní metoda středního bodu řeší oba kontakty společně s vlnami. Na obou stranách používá stejné časové okno a vzájemně transponované váhy pro rychlost a sílu. Když se iterace neustálí nebo se překročí mez použitelnosti, původní stav včetně času zůstane platný. Volající může zmenšit krok. Pro nepodporované rozkmitání je nutné změnit model nebo vstup.
- Uvolnění plováku 4 mm nad rovnováhou předalo do vln v maximu 67,76 µJ. Při vypnuté zpětné vazbě se hladina nepohnula. Další dvojice začíná shodným impulzem 1,97835 mN·s z [v58](Dopad-v58.md). Rozsah pohybu činí 0,205 mm bez zpětné vazby a 0,146 mm se zpětnou vazbou. Obě varianty používají stejnou stopu v59. Kontrolní jednosměrný výpočet odebírá energii ze zadaného pohybu hladiny bez jejího odečtu z vln, proto se na něj nevztahuje uzavřená bilance.

## Kámen, překážka a momenty

**Koule.** Poloměr 24 mm, hustota 2 600 kg/m³, mezera nad hladinou 45 mm. Objem kulové úseče se řeší současně s výškou hladiny. Hydrostatická práce vychází z rozdílu potenciálu na obou koncích kroku. Dynamický odpor 0,30 N·s/m se zapojuje podle smáčení. Dno při dopadu odebere zbývající kinetickou energii. Plně ponořená koule vytlačí 57,91 ml, střední výška vzroste o 0,107233 mm. Odchylka od V/A je pod 10⁻¹² m na obou rozlišeních. Objem je analytický, shoda výšky sama nepotvrzuje přesnost lokální vlny. Model neřeší dutinu za kamenem, převracení vln ani vodní tříšť.

**Pevná překážka.** Samostatná mřížka Flow má 100 × 20 buněk po 1 cm. Obě koryta obsahují 16 l a počáteční rychlost je 22 cm/s. Statická úprava dna o 4 cm na ploše 6 × 6 cm zmenšila průchod středem za 0,2 s ze 704 na 657,65 ml. Impulz na překážku po odečtu vnějších stěn byl 0,05808 N·s. SetSubmergedBed před rozběhem proudu rozděluje vytlačený objem jen v dosažitelné mokré oblasti. Vyjmutí obnoví kapacitu. Pohybující se proud při vkládání, přelití přes práh, vysušení buňky a překročení okraje odmítne. Pro uzavřenou zeď je přenos mezi oddíly nulový.

**Náklon.** SampleHull rozdělí hranol na 4 × 4 sloupce se známou plochou. Síla a protisíla používají stejné rameno. Při náklonu 0,10 rad vznikl vratný moment −0,002370 N·m. Test ověřuje znaménka i součet momentů kolem společného počátku. Tento odečet platí při mírném náklonu. Skutečný volný pohyb používá [FreeVessel](Volnost-v29.md) s rotací kvaternionem a reakcí částic na OpenVessel. Po šikmém zásahu se ukládá poloha, orientace, síla a moment. Žádný druhý analytický vztlak se do částicového testu nepřičítá. Volnou loď s náklonem v modálním poli jsme tím ještě neověřili.

## Kontroly a citlivost

Výchozí běh používá 600 kroků/s a 32 × 22 módů. Srovnávací impulz v58 používá 48 × 32. V half.csv je krok poloviční, ve fine.csv je při původním kroku dvojnásobný počet módů v obou osách. Záznam přehrávače má vždy 60 snímků/s.

| Veličina v mm | Základ | Poloviční krok | Dvojnásobek módů |
|---|---:|---:|---:|
| Rozsah uvolněného plováku | 5,26978 | 5,26995 | 5,27012 |
| Vlna 20 cm od kamene | 1,89594 | 1,89712 | 1,75345 |
| Brázda při 55 cm/s a 12 cm | 3,76720 | 3,76726 | 3,76789 |
| Rozsah bedny při stejném průjezdu | 2,04104 | 2,04110 | 2,04117 |

Vlna od kamene je na jemnější síti módů o 7,5 % menší. Pro rozhodování podle špičky nárazu je třeba další ověření. Předložený model je vhodný pro porovnávání variant v laboratoři.

- **B1** Objem vody je při každém přijatém kroku stálý do 10⁻¹¹ m³. V klidu je ponořeno 50 % hranolu. Vstup i výstup koule a překážky mají samostatnou kontrolu.
- **B2** Zkoušky kontrolují změny hybnosti vedených těles včetně tahu a reakce dna, rovnováhu vzorkovaných sil a momentů a šikmý zásah volného tělesa. Modální pole má pevné odrazivé stěny. Nejde o volný izolovaný pár loď a oceán.
- **B3** Po 60 s plovák bez vnějšího buzení nezískává energii. Rozdíl součtu energie a ztrát vůči vstupu a práci pohonu v obousměrných dvousekundových bězích je pod 10⁻¹² J. Viskozita, odpor a ztráta při zastavení o dno mají vlastní sloupce. Zbytek je numerická odchylka bez uměle přidaného tlumení.
- **B4** Opakování při 30, 60 a 120 FPS dává totožné průběhy při pevném kroku. Obnova z kopie v paměti při odpojení tahu ověřuje další bilanci. Ukládání do souboru je úkolem v60.
- **B5** Chybný krok, nepřípustná poloha u stěny, průlet větší než půl poloměru za krok, přeplnění a příliš velká obálka vln nepublikují neplatný stav. Při rychlosti 70 cm/s, hloubce 7 cm a odporu 1,1 N·s/m zkouška záměrně dosáhne ochranné meze obálky 50 % střední hloubky. Tato nouzová mez nezaručuje fyzikální přesnost velkých vln.

Laboratoř běžela v Linuxu x86-64, GCC 14.2, CPU AMD EPYC 9V74, limit dvou jader a 8 GiB. GitHub Actions kontroluje i MSVC x64. Všechny nové testy prošly s AddressSanitizer a UndefinedBehaviorSanitizer. Blender 4.3.2 při otevření ověřil 726 snímků povrchu, těles a poloh lodě. Barevný kontrast zvýrazňuje sklon, výšky vycházejí z dat C++. Výkon v reálném čase na GPU a kompatibilita s UE5 zůstávají nezměřené.
