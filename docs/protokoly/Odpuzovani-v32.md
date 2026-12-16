# E05 · Brání odpuzování částic potopení nádoby?

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v32/Odpuzovani.mp4) · [Přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v32/Odpuzovani.html) · [Tabulka 40 pokusů](odpuzovani/summary.csv) · [Zopakovat měření](../../Lab/Repulsion/README.md)

**Zkrácení dosahu odpuzování z 13,5 na 12 mm snížilo rozdíl sil po opačném pohybu o 80 %. Samovolné potápění přetížené nádoby se tím nevyřešilo.** Při stejném nastavení od začátku plnění byla výška dna dokonce o něco větší než u původního výpočtu. Výchozí fyzika proto zůstává stejná jako ve [v31](Cyklus-v31.md).

## Co se měnilo

Částice mají rozteč 15 mm a objem 3,375 ml. Při vzdálenosti pod mezí se v každé iteraci obě posunou opačným směrem, každá o zvolený podíl chybějící vzdálenosti. Změna tohoto podílu nebo dosahu nezasahuje do výpočtu hustoty, geometrie nádoby, poloměru kontaktu se stěnou ani gravitace. Výchozí podíl je 0,42. Procenta v tabulkách jsou vztažená k němu.

Šest výchozích stavů pochází z v31. Ve dvou držíme prázdnou nádobu po spouštění nebo zvedání. Další čtyři kombinují náplň 405 nebo 756 ml s jednorázovým přidáním rychlosti 0 nebo 0,80 m/s dolů. V každém případě se šest variant větví z přesné kopie téhož stavu v paměti. Původní varianta zopakovala průběhy v31. Čtyři doplňkové pokusy začínají s jiným odpuzováním už při plnění.

Sledujeme 2,40 s, v tabulkách používáme průměr sil za posledních 0,30 s a koncovou výšku středu dna. Měření běží na CPU mimo Unreal Engine, s krokem nejvýše 1/480 s a záznamem 60 Hz. Model dovoluje svislý pohyb a naklánění kolem jedné osy. Plášť váží 1 600 g, statická rezerva vodorovné nádoby je 425 ml.

## Stejná výška 50 mm

Očekávaný vztlak po započtení vzestupu hladiny v uzavřené nádrži je 16,196 N. Chyba v posledním sloupci je průměr absolutních odchylek obou sil od této hodnoty.

| Varianta | Síla po spuštění | Po zvednutí | Rozdíl | Chyba |
|---|---:|---:|---:|---:|
| Původní, 13,5 mm · base | 15,993 N | 14,689 N | 1,304 N | 0,856 N |
| 10 % · ten | 15,806 N | 14,736 N | 1,069 N | 0,926 N |
| 1 % · one | 15,530 N | 15,068 N | 0,462 N | 0,897 N |
| Koeficient 0,001, asi 0,24 % · soft | 15,275 N | 14,929 N | 0,346 N | 1,095 N |
| Původní síla, dosah 12 mm · short | 15,661 N | 15,401 N | 0,260 N | 0,666 N |

U původní varianty se do rozdílu promítl přímý kontakt s plochou dna +1,365 N, zaoblením −0,005 N a příspěvek hustoty −0,056 N. Při dosahu 12 mm vyšly stejné složky +0,180 N, +0,011 N a +0,069 N. Svislá složka přímého kontaktu na bocích vodorovné nádoby byla zanedbatelná. Boční omezení mohou stále ovlivnit pohyb vody pod dnem.

## Co udělá postrčení

| Varianta | 405 ml bez zásahu | 405 ml po rázu | Rozdíl | 756 ml bez zásahu | 756 ml po rázu |
|---|---:|---:|---:|---:|---:|
| Původní | 44,71 mm | 34,68 mm | 10,03 mm | 32,87 mm | 27,22 mm |
| 10 % | 44,24 mm | 34,28 mm | 9,97 mm | 32,60 mm | 15,40 mm |
| 1 % | 39,92 mm | 33,87 mm | 6,05 mm | 32,54 mm | 15,23 mm |
| Asi 0,24 % | 37,07 mm | zastaveno | — | 31,82 mm | zastaveno |
| Dosah 12 mm | 41,48 mm | 34,15 mm | 7,33 mm | 32,70 mm | 15,51 mm |

Při 405 ml je očekávaná klidová výška vodorovné nádoby 38,24 mm. V dokončených pokusech zůstalo uvnitř 405 ml. Nejmenší rozdíl po postrčení poskytlo 1 %, ale při 756 ml po rázu se dvě částice přiblížily až na 4,41 mm. U kratšího dosahu zůstal nejmenší rozestup v tomtéž testu 11,46 mm.

Při 756 ml po rázu zasáhl u 10 %, 1 % i kratšího dosahu bezpečnostní doraz ve výšce 15 mm. Doraz se řídí nejnižším rohem. **Skutečné dosednutí na podlahu tyto pokusy neměří.** U [kratšího dosahu](odpuzovani/short-756-800.csv) klesl objem přiřazený částicím pod nádobou o 421,875 ml, u [původního](odpuzovani/base-756-800.csv) o 189 ml. Uvnitř zůstalo v první variantě 715,5 ml z náplně a 280,125 ml z nádrže. Obsah se během přelití mění, proto zde nelze přímo srovnávat ponor při stejné hmotnosti.

## Opakování bez přepnutí během pokusu

| Nastavení během celého plnění | 405 ml bez zásahu | 756 ml bez zásahu |
|---|---:|---:|
| Původní | 44,71 mm | 32,87 mm |
| Dosah 12 mm · initial | 45,12 mm | 33,28 mm |
| 1 % · gentle | 45,24 mm | 33,15 mm |

Zlepšení pozorované po změně pravidla v již usazené vodě se při použití stejného pravidla od začátku nepotvrdilo. V žádné z těchto variant se přetížená nádoba sama nepotopila během měřeného intervalu.

## Kontroly a další postup

Z celkových 40 běhů jich 32 dokončilo interval. Všech šest běhů bez odpuzování a oba silné rázy s koeficientem 0,001 skončily na diagnostické mezi rozestupu 1,5 mm. Bez odpuzování se to stalo do 0,067 s. Tato mez je varování před shlukováním, nikoliv fyzikální konstanta. Samotná hustota nestačí k odhalení problému. I při vzdálenosti středů 0,126 mm byl maximální poměr hustoty reálných částic jen asi 1,005.

Ve všech 4 687 vzorcích souhlasil celkový objem podle počtu částic. To nevylučuje místní stlačení. V měřeném úseku se po každém přijatém kroku kontrolovalo proniknutí středů do materiálu a přechod mezi dutinou a okolím mimo otvor. Po započtení zaokrouhlení na rovině okraje se průchod stěnou nezjistil. V prvním hlášení byl střed částice před přechodem jen 5,2 × 10⁻¹⁸ m pod rovinou. Kontrola používá toleranci 10⁻⁹ m. Jde o diskrétní kontrolu poloh po krocích, nikoli spojitou kontrolu trajektorií.

**Další test** má oddělit vliv vzdálenosti středu částice od pevné stěny a příspěvku stěny k hustotě. Při stejné náplni a původním odpuzování proměřit reakci pod dnem po malých změnách výšky v rámci jedné rozteče. Srovnat s jemnější roztečí a sledovat, zda se maxima síly posouvají s počtem vrstev částic v mezeře. Kandidáty ověřit při plnění od začátku a bez postrčení.
