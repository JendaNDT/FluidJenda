# E05 · Dosah odpuzování částic

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v38/Dosah.mp4) · [Přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v38/Dosah.html) · [Souhrn měření](dosah/summary.csv) · [Opakování pokusu](../../Lab/Range/README.md)

**Zkrácení dosahu z 9 na 8 mm přiblížilo sílu vody ke klidovému vztlaku ve třech ze čtyř případů.** Průměrná absolutní odchylka klesla o 17,4 %. Po změně se ale voda rozkmitala a v jednom případě odchylka vzrostla. Výchozí nastavení jádra proto ponecháváme beze změny.

## Co jsme změnili

Ze [v37](Restart-v37.md) jsme převzali čtyři stavy vody po pěti sekundách držení ponořeného bloku 17,5 mm nad dnem. Blok předtím přijel shora z mezery 20 mm nebo zdola z 15 mm. Kontaktní odstup středu částice od bloku činil 4,8 nebo 3,8 mm. U podlahy zůstal 4,8 mm.

Z každého stavu jsme vytvořili dvě kopie se stejnými polohami všech 10 449 částic a jednorázově vynulovali rychlosti obou kopií. V jedné jsme ponechali původní dosah vzájemného odpuzování 9 mm, ve druhé ho zkrátili na 8 mm. Při rozteči 10 mm to odpovídá koeficientům 0,9 a 0,8. Síla korekce zůstala 0,42. Blok jsme drželi na místě ještě sekundu při 480 krocích za sekundu. Jde o výpočet částicového jádra na CPU mimo Unreal Engine.

Uzavřený blok o rozměrech 150 × 150 × 90 mm vytlačí při plném ponoření 2,025 litru vody. Klidový vztlak je 19,86525 N. Tíha bloku o hmotnosti 2,356 kg je 23,11236 N. V tabulkách uvádíme svislou sílu vody před odečtením tíhy. Referenční vztlak platí pro klidnou vodu, během rozkmitání se okamžitá síla může lišit.

## Jak reagovala spodní stěna

Údaje pro první krok jsou svislé impulsy dělené délkou kroku 1/480 s. Šipka vždy vede od dosahu 9 mm k 8 mm. Spodní stěnu tlačí voda vzhůru, na horní působí opačně.

| Příjezd | Odstup od bloku | Spodní stěna v prvním kroku (N) | Celý blok v prvním kroku (N) | Spodní stěna v posledních 0,2 s (N) |
|---|---:|---:|---:|---:|
| Shora | 4,8 mm | 33,44 → 30,98 | 27,10 → 24,71 | 33,37 → 30,81 |
| Zdola | 4,8 mm | 29,84 → 27,53 | 22,59 → 20,34 | 29,93 → 29,01 |
| Shora | 3,8 mm | 32,44 → 31,79 | 25,97 → 25,38 | 32,45 → 31,80 |
| Zdola | 3,8 mm | 28,43 → 27,75 | 21,41 → 20,80 | 28,40 → 28,83 |

Při příjezdu zdola a odstupu 3,8 mm počáteční pokles nevydržel. V závěru tlačila voda na spodní stěnu s kratším dosahem o 0,43 N víc.

## Posledních 96 kroků z 480

| Příjezd | Odstup od bloku | Síla vody na blok (N) | Odchylka od vztlaku (N) | Rychlost v mezeře (mm/s) |
|---|---:|---:|---:|---:|
| [Shora](dosah/down-48.csv) | 4,8 mm | 26,99 → 24,43 | +7,12 → +4,56 | 0,75 → 4,74 |
| [Zdola](dosah/up-48.csv) | 4,8 mm | 22,70 → 22,10 | +2,83 → +2,24 | 0,74 → 5,08 |
| [Shora](dosah/down-38.csv) | 3,8 mm | 25,96 → 25,39 | +6,10 → +5,53 | 0,43 → 6,64 |
| [Zdola](dosah/up-38.csv) | 3,8 mm | 21,38 → 22,05 | +1,52 → +2,19 | 0,25 → 2,04 |

Pro každý případ jsme zprůměrovali sílu v posledních 0,2 s, odečetli klidový vztlak a pak zprůměrovali absolutní hodnoty čtyř odchylek se stejnou váhou. Vyšlo 4,392 N při 9 mm a 3,629 N při 8 mm. Rychlost v tabulce je časový průměr kvadratických průměrů rychlostí částic pod blokem.

Rozdíl sil po příjezdu shora a zdola se zmenšil z 4,29 na 2,32 N při odstupu 4,8 mm a z 4,58 na 3,34 N při 3,8 mm. V obou nastaveních stále záleží na směru příjezdu i to, zda průměrná síla vody překročí tíhu bloku. Blok jsme v tomto pokusu neuvolnili.

## Rozestupy a omezení

Nejmenší vzdálenost středů v celé nádrži klesla z 8,791 na 7,815 mm. Přímo pod blokem klesla z 8,840 na 7,879 mm. Při kratším dosahu jsme v jednom kroku napočítali až 6 448 dvojic vzdálených méně než 8 mm. Dosah určuje, kdy začne působit korekce. Nezaručuje minimální vzdálenost po kroku.

Za celou sekundu jsme nezaznamenali žádnou dvojici pod 6 mm ani pod varovnou mezí 1 mm podle [v32](Odpuzovani-v32.md). Tato kontrola zachytí velmi těsné dvojice. Dlouhodobé shlukování ani nerovnoměrnou hustotu nevylučuje.

**Další pokus** má používat 8 mm už od vzniku vody. Zopakujeme příjezd, pět sekund držení a uvolnění podle [v36](Vydrz-v36.md). Tím ověříme, zda menší odchylka vydrží i bez skokové změny dosahu a co udělá volný blok. Současně budeme sledovat rozestupy a rychlost vody.
