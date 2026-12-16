# E05 · Proč po zastavení záleží na směru pohybu?

[Video](https://github.com/JendaNDT/FluidJenda/releases/download/v31/Cyklus.mp4) · [Přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v31/Cyklus.html) · [Rozdíly sil](cyklus/pairs.csv) · [Pohyby](cyklus/summary.csv) · [Postrčení](cyklus/impacts.csv) · [Zopakovat měření](../../Lab/Cycle/README.md)

**Při stejné výšce a náplni se výsledná síla v simulaci liší podle toho, jak se nádoba do polohy dostala.** Rozdíl přetrval i po 2,4 s čekání a po vynulování počátečních rychlostí vody. Další zkouška prokázala rozdíl v ponoru i bez přelití jediné částice. Samotná úprava okraje proto k odstranění chyby nestačí.

Jde o diagnostiku částicového modelu z [v30](Tlak-v30.md) mimo Unreal Engine. Výchozí fyzika se v tomto vydání nemění. Měření nepokrývá nekonečně dlouhé ustálení, další tvary ani skutečnou nádrž.

## Stejná výška po opačném pohybu

V nádrži 330 × 270 mm je 9 342 ml vody. Vnější půdorys nádoby je 150 × 150 mm, výška 90 mm. Při výšce dna 50 mm je podle Archimédova zákona očekávaná klidová síla **16,196 N**. Výpočet zahrnuje vzestup hladiny v uzavřené nádrži. Dutina zůstala v těchto pokusech prázdná.

1. Obě dráhy začínají identickým pohybem z 60 do 50 mm během 0,40 s a čekáním 0,20 s.
2. V první větvi se nádoba zvedne do 60 mm, ve druhé klesne do 40 mm. Po 0,20 s čekání se obě vrátí do 50 mm. Nádoba se tedy nakonec do měřené polohy buď ponoří shora, nebo zvedne zdola.
3. Jeden pohyb o 10 mm trvá 0,20 nebo 0,60 s. Dráha má hladký rozjezd a zastavení, špičková rychlost je 75 nebo 25 mm/s. Po návratu držíme polohu dalších 2,40 s. Krok simulace je nejvýše 1/480 s. Síly měříme z impulzů.

| Rozteč | Příspěvek vnější stěny | Rychlost | Po ponoření | Po zvednutí | Rozdíl |
|---|---:|---|---:|---:|---:|
| 15 mm | 50 % | rychle | 15,902 N | 14,859 N | 1,042 N |
| 15 mm | 50 % | pomalu | 15,993 N | 14,689 N | 1,304 N |
| 15 mm | 100 % | rychle | 17,341 N | 16,719 N | 0,622 N |
| 15 mm | 100 % | pomalu | 18,125 N | 16,300 N | 1,826 N |
| 10 mm | 50 % | rychle | 16,172 N | 14,249 N | 1,923 N |
| 10 mm | 50 % | pomalu | 16,822 N | 14,168 N | 2,654 N |

Čísla jsou průměry za posledních 0,30 s. Rozdíly počítáme před zaokrouhlením. Všech šest dvojic má vyšší sílu po ponoření. Zpomalení zmenšilo rozdíly během pohybu, ale ve všech třech srovnáních se zvětšil rozdíl po zastavení. Při polovičním příspěvku vnější stěny a rozteči 10 mm se v pomalém cyklu rozdíl zmenšil z 4,151 N v prvních 0,30 s po zastavení na 2,654 N v závěru. V závěru vychází rozdíl od přímého kontaktu +2,803 N a od příspěvku hustoty −0,149 N. Oba členy se v řešiči ovlivňují. Rozklad sám o sobě neurčuje příčinu.

V kontrolních bězích jsme po společném začátku nádobu nechali další čtyři sekundy v 50 mm. Při rozteči 15 mm byla průměrná síla v závěru [15,389 N při 50 %](cyklus/half-15-36-50.csv) a [17,511 N při 100 %](cyklus/kernel-15-36-50.csv). Procenta označují váhu příspěvku vnější stěny k odhadu hustoty a gradientu. Samotná síla se tímto procentem nenásobí.

## Co se stane po vynulování rychlostí

Pro každou dráhu s roztečí 15 mm jsme při návratu uložili polohy částic a znovu nastavili řešič. První kontrola zachovala také rychlosti. Druhá všem částicím rychlost vynulovala, poté se voda mohla opět pohybovat. Toto je záměrný zásah pro rozlišení vlivu poloh a rychlostí.

| Příspěvek stěny a rychlost návratu | Rozdíl po kontrolním restartu | Rozdíl po vynulování |
|---|---:|---:|
| 50 %, rychle | 1,042 N | 0,761 N |
| 50 %, pomalu | 1,306 N | 1,138 N |
| 100 %, rychle | 0,622 N | 1,399 N |
| 100 %, pomalu | 1,826 N | 1,980 N |

Kontrolní restart změnil rozdíl oproti nepřerušenému běhu nejvýše o 0,003 N. Vynulování rozdíl někdy zmenšilo, jindy zvětšilo. Všechny čtyři dvojice s nulovými rychlostmi tak ukazují, že různé rozmístění částic stačí ke vzniku různé síly při stejném pokračování. Zůstává otevřené, zda rozhoduje hlavně uspořádání pod dnem, kontakt u boků, nebo rozložení vody v celé nádrži.

## Postrčení při stejné náplni

Pro každou dávku se počítá jeden společný začátek podle v30. Plášť váží 1 600 g, rozteč je 15 mm, příspěvek stěny 50 %. Jednu sekundu po ukončení dávkování rozdělíme stav na čtyři kopie. Plášti udělíme jednorázovou změnu rychlosti dolů v těžišti. Rychlosti vody, poloha a otáčení zůstanou v okamžiku zásahu stejné. Nádoba se může svisle pohybovat a naklánět kolem jedné osy. Čas záznamu začíná okamžikem zásahu.

| Počáteční náplň | Bez zásahu | 0,15 m/s | 0,40 m/s | 0,80 m/s |
|---|---:|---:|---:|---:|
| 405 ml | 44,71 mm | 44,57 mm | 42,95 mm | 34,68 mm |
| 540 ml | 40,61 mm | 40,69 mm | 36,92 mm | 33,49 mm |
| 756 ml | 32,87 mm | 32,68 mm | 31,29 mm | 27,22 mm |

Tabulka ukazuje výšku středu dna po 2,40 s. **Nejdůležitější kontrola je náplň 405 ml.** Vodorovná nádoba s touto náplní má v klidu vyjít na 38,24 mm. V krajních pokusech zůstalo uvnitř shodně 405 ml a žádná voda z nádrže. Přesto je rozdíl výšek [bez zásahu](cyklus/push-405-0.csv) a [po nejsilnějším impulzu](cyklus/push-405-800.csv) 10,03 mm. Během posledních 0,30 s se výška změnila o −0,118 a +0,032 mm. V průměru síly téměř vyrovnaly tíhu pláště, ale v různých polohách.

Při 540 ml v žádném běhu nevstoupila okolní částice dovnitř. Po impulzu 1,28 N·s se střed alespoň jedné částice v pásmu 30 mm vně okraje dostal až 1,84 mm nad rovinu otvoru. Tento údaj je extrém jednotlivých částic. Nevypovídá o souvislé výšce hladiny u stěny.

Při 756 ml bylo v nádobě po 2,40 s navíc 3,375 / 10,125 / 60,750 / 273,375 ml okolní vody v pořadí podle tabulky. [Nejsilnější impulz](cyklus/push-756-800.csv) způsobil první vstup po 0,140 s. Výsledný obsah 1 029,375 ml výrazně překračuje statickou rezervu 425 ml. Dno se v posledních 0,30 s posunulo pouze o −0,018 mm a zůstalo 27,22 mm nad podlahou. Pomocný doraz s odstupem 15 mm ve všech dvanácti bězích vykázal nulovou reakci.

## Závěr a další test

Výsledky ukazují hysterezi v částicovém výpočtu. U stejné polohy přetrvává rozdíl sil závislý na předchozím pohybu. U stejné hmotnosti zase přetrvává rozdíl poloh. Tyto výsledky podporují hypotézu, že částice v některých uspořádáních přenášejí dlouhodobé zatížení jako zablokovaná vrstva. Konkrétní mechanismus zatím není prokázaný.

Další zkouška má začít stejnými uloženými polohami a změnit pouze krátkodosahové odpuzování dvojic částic v `ParticleLiquid::Neighbours`. Měřit odděleně reakce na spodní ploše a na bocích, minimální vzdálenost částic, hustotu a tok zpod nádoby. Přínos hodnotit současně podle rozdílu sil po návratu, chyby vůči Archimédovu zákonu, rozdílu výšek při 405 ml a stability při 756 ml. Případná oprava musí zachovat objem a nepropustnost stěn.
