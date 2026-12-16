# E05 · Kdy se plovoucí nádoba potopí?

[Video](https://github.com/JendaNDT/FluidJenda/releases/download/v29/Plneni.mp4) · [Přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v29/Plneni.html) · [Souhrn 32 pokusů](volnost/summary.csv) · [Zopakovat měření](../../Lab/Free/README.md)

**Částicový model při pozvolném plnění nadhodnocuje nosnost.** Nádoba plavala i s 540 ml přidané vody, tedy 115 g nad statickou mezí. Rozdíl přetrval při zjemnění z 15 na 10 mm. Pro odhad okamžiku zaplavení má zatím smysl použít svislý výpočet a uvést jeho předpoklady. Všechny výsledky pocházejí ze samostatného jádra mimo Unreal Engine.

## Tři různé okamžiky

Vnější rozměry jsou 150 × 150 × 90 mm, dutina 120 × 120 × 75 mm, suchá hmotnost při plnění 1 600 g. Vodorovná nádoba ponořená právě po okraj vytlačí 2 025 ml. Při hustotě 1 000 kg/m³ unese v klidu dalších **425 g**. Objem samotné dutiny je 1 080 ml. Statická rezerva je rozdíl mezi 425 g a hmotností aktuálního obsahu. Jde o výpočet pro vodorovnou nádobu bez opory.

Obě varianty začínají s 9 342 ml okolní vody na ploše 0,0891 m². Zdroj začne dodávat vodu v čase 0,50 s. Záznam pokračuje do jedné sekundy po plánovaném konci dávky se zaokrouhlením nahoru na snímek. U svislého modelu zdroj při naplnění dutiny přestane dodávat vodu. Například při cíli 540 ml a 180 ml/s dodal jen 524,25 ml. Zbytek zůstal ve zdroji.

| Svislý model, cíl 432 ml | První snímek bez rezervy | První přítok nad 0,001 ml | První opora dna |
|---|---:|---:|---:|
| [20 ml/s při 480 Hz](volnost/calm-432.csv) | 21,750 s | 21,781 s | 22,683 s |
| [180 ml/s při 480 Hz](volnost/ref-432.csv) | 2,867 s | 2,829 s | 3,535 s |
| [20 ml/s při 960 Hz](volnost/check-20.csv) | 21,750 s | 21,791 s | 22,686 s |
| [180 ml/s při 960 Hz](volnost/check-180.csv) | 2,867 s | 2,820 s | 3,531 s |

První sloupec časů vychází z uložených vzorků po 1/60 s. Další dva vycházejí přímo z kroků simulace. Hodnota −1 značí, že událost nebyla v záznamu zachycena. Změna kroku posunula první kontakt o méně než 5 ms. Tím se ověřuje citlivost na časový krok. Fyzickou přesnost je potřeba změřit ve skutečné nádrži.

Při rychlejším plnění přivedl svislý pohyb okraj pod hladinu ještě s kladnou rezervou. [Při dávce 424 ml](volnost/ref-424.csv) to stačilo k zaplavení. [Při stejné dávce pomalu](volnost/calm-424.csv) přibylo do konce jen 0,024 ml. V obou bězích s cílem 432 ml při 480 Hz doplnila okolní voda 648 ml. Ustálená opora po dosednutí vychází na (2,680 − 2,025) × 9,81 = **6,426 N**. Model předpokládá přístup tlaku vody i pod dno nádoby. Utěsnění a přisátí ke dnu neřeší.

## Co se počítá při plnění

- Svislý model používá čtyři stejné buňky s celkovou plochou nádrže a rovnovážnou výchozí polohu. Počítá vytlačený objem, odpor, tíhu, setrvačnost, přítok přes obvod otvoru a jednostrannou oporu dna. Průtok je úměrný výšce vody nad okrajem umocněné na 1,5, součinitel výtoku je 0,62. Voda vstupuje s nulovou svislou hybností. Obsah a plášť pak sdílejí svislou rychlost. Nezachycuje náklon ani vlnění v dutině.
- Při částicovém plnění je nádrž 330 × 270 × 360 mm. Počáteční výška vody je 120 mm a dno nádoby začíná v 60 mm. Plášť se nejprve usazuje. Může se pohybovat svisle a otáčet kolem Y. Dávkovač přidává celé částice v dostupném prostoru nad lokálním povrchem náplně, bez proudu padajícího z výšky. Nedodaná část zůstává ve zdroji. Částice se počítají uvnitř podle polohy středu. Pomocný doraz jednu rozteč nad podlahou se během těchto deseti běhů neaktivoval.
- Za 0,50 s se poloha ještě přesně nesrovnala se svislým modelem. Proto porovnáváme dvě různé aproximace při stejném objemu okolní vody a stejném programu dávkování. Z rozdílu samotného nelze určit příčinu.

Při 432 ml a 180 ml/s zůstala střední výška dna na konci [48,39 mm při 15 mm](volnost/edge.csv) a [44,87 mm při 10 mm](volnost/edge10.csv). V obou případech zůstalo uvnitř 432 ml a žádná okolní voda. Při rozteči 15 mm se výsledek lišil i s krokem. [Při 960 Hz](volnost/fine.csv) skončilo uvnitř jen 421,875 ml ze 432 ml, zbylých 10,125 ml bylo mimo dutinu. Žádné částice se kvůli překročení meze automaticky nepřesouvají.

## Volný pohyb ve třech rozměrech

V samostatných pokusech se těleso posouvá podél tří os a kolem všech tří se otáčí. Orientaci určuje jednotkový kvaternion. Při volném letu se zachovává moment hybnosti ve světových souřadnicích. Impulzy od vody působí na posun i otáčení. Osm rohů pláště může narazit na šest stěn nádrže. Impulzy působí ve směru normály, bez tření a bez pružného odrazu.

| Pokus | Stav po 2 s |
|---|---|
| [Prázdná nádoba 750 g na pevném dně](volnost/dry.csv) | Opora 7,358 N. Těleso může dál klouzat a rotovat. |
| [Pád s 432 ml na pevné dno](volnost/load.csv) | Uvnitř zůstalo 394,875 ml. Ven se dostalo 11 částic po 3,375 ml. Opora 11,231 N odpovídá zatížení zbývající vodou a pláštěm. |
| [Plování 750 g](volnost/swim.csv) | Nejnižší roh je 95,31 mm nad dnem. Voda působí vzhůru silou 7,356 N. |
| [Nádoba 2 200 g na roštu](volnost/deck.csv) | Voda působí vzhůru silou 17,442 N a rošt silou 4,140 N. Součet odpovídá tíze 21,582 N. |

Rošt je ideální podpěra ve výšce 65 mm, kterou voda volně protéká. Náraz vnějšího dna nádoby do pevného dna nádrže jsme ověřili v původně suché nádrži. Při testu s náplní se po každém kroku kontrolovalo, že žádná částice neopustila dutinu bez předchozího dosažení roviny otvoru. Vytlačení poslední vrstvy vody mezi dvěma nepropustnými plochami v zatopené nádrži zůstává neověřené. Při příliš úzké mezeře může částicový výpočet krok odmítnout.

## Kontroly a další postup

Archiv obsahuje 17 921 vzorků. Kontrola sleduje čas, konečnost hodnot, dodané a zbývající objemy, výšku hladiny, rovnováhu po dosednutí a při volném pohybu také délku kvaternionu a bilanci hybnosti ve třech osách. Výšky ve sloupci `min_z_mm` označují nejnižší roh. V souborech plnění je `base_mm` výška středu vnějšího dna. Při volném pohybu je čas dotyku v souhrnu první vzorek s kladnou svislou reakcí.

**Další krok** je změřit sílu na pevně držené nádobě v několika známých hloubkách, nejprve bez náplně. Porovnat rozdíl proti Archimédovu zákonu při stejné výšce, více roztečích a různých počátečních polohách částic. Tím půjde oddělit chybu tlaku u stěny od vlivu dávkování a pohybu. Po opravě zopakovat tyto běhy, zkusit dotyk se zaplaveným pevným dnem a porovnat s fyzickým měřením. Integraci s Chaosem a výkon v Unreal Enginu je třeba ověřit zvlášť.
