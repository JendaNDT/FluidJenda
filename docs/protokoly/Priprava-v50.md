# E05 · Vliv přípravy vody na vztlak

[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v50/Priprava.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v50/Priprava.mp4) · [Graf](https://github.com/JendaNDT/FluidJenda/releases/download/v50/Priprava.jpg) · [Data a výchozí stavy](https://github.com/JendaNDT/FluidJenda/releases/download/v50/Priprava-data.zip) · [Zopakování](../../Lab/Prepared/README.md)

**Při stálém nastavení zmizela většina kolísání, ale stejnému ponoření pořád odpovídají různé síly.** Po příjezdu shora vychází síla vody ve všech šesti pokusech vyšší než teoretický vztlak, po příjezdu zdola vždy nižší. Nastavení 60 % má nejmenší průměrnou absolutní odchylku, před 50 % má ale náskok jen 0,009 N. U menšího odstupu se pořadí obrací. Výchozí hodnotu 50 % proto ponecháváme.

## Jedna změna v přípravě

V [měření v49](Kalibrace-v49.md) vznikly všechny výchozí stavy při 50 % příspěvku stěn bloku k hustotě vody a jejímu gradientu. Teprve na začátku měření jsme příspěvek přepnuli na 40 nebo 60 %, případně ponechali 50 %. Nyní jsme jej nastavili před vytvořením počáteční mřížky částic a zachovali po celou dobu výpočtu. Voda se tak mohla při každém nastavení uspořádat jinak. Nádrž se na začátku naplní vložením částic do mřížky v jediném okamžiku.

Zopakovali jsme oba příjezdy pro každý odstup a příspěvek. V každém z 12 běhů bylo 13 122 částic po jednom mililitru s počáteční roztečí 10 mm. Gravitace, odpuzování dvojic do 9 mm, kolize a zrcadlení u stěn nádrže zůstaly zapnuté. Blok o rozměrech 150 × 150 × 90 mm byl v cíli zcela ponořený 47,5 mm nade dnem. V klidné vodě o hustotě 1 000 kg/m³ odpovídá jeho objem 2,025 l při tíhovém zrychlení 9,81 m/s² vztlaku **19,86525 N**.

Po dokončení příjezdu jsme blok pevně drželi 10,3 s. Poté jsme jednou vynulovali rychlosti vody a ponechali blok na místě dalších 100 ms. Měřili jsme průměrnou svislou sílu vody na blok za každý z 48 kroků po 1/480 s. Kladné znaménko označuje sílu vzhůru. Výpočty běžely na CPU mimo Unreal Engine.

## Co se změnilo za prvních 100 ms

Všechny hodnoty jsou v newtonech. Šipka vede od přepnutí v49 ke stálému nastavení v50. Každý ze čtyř průběhů pro dané procento má stejnou váhu.

| Příspěvek | Průměrná síla v50 | Prům. absolutní odchylka | Kolísání | Rozdíl příjezdů |
|---|---:|---:|---:|---:|
| 40 % | 18,466 | 2,889 → 2,055 | 2,681 → 0,002 | 3,855 → 4,109 |
| 50 % | 18,590 | 1,975 → 1,975 | 0,003 → 0,003 | 3,949 → 3,949 |
| 60 % | 18,781 | 3,658 → 1,966 | 3,880 → 0,003 | 3,759 → 3,931 |

Odchylku od teoretického vztlaku počítáme v absolutní hodnotě před průměrováním. Kolísání je průměr populačních směrodatných odchylek jednotlivých průběhů. Pro rozdíl příjezdů průměrujeme velikosti rozdílů ve stejném kroku a při stejném odstupu. V nových bězích leží hodnoty shora a zdola vždy na opačných stranách reference. Proto je zde rozdíl příjezdů přesně dvojnásobkem průměrné absolutní odchylky před zaokrouhlením. Tyto dvě statistiky tedy neposkytují dvě nezávislá potvrzení výsledku.

## Kde se mění pořadí

Odstup udává nejmenší povolenou vzdálenost středu částice od povrchu bloku. Síly pro obě dráhy jsou průměry za 100 ms. Poslední sloupec zahrnuje oba příjezdy při daném odstupu.

| Odstup | Příspěvek | Shora (N) | Zdola (N) | Rozdíl (N) | Prům. absolutní odchylka (N) |
|---|---:|---:|---:|---:|---:|
| 4,8 mm | 40 % | 20,505 | 16,655 | 3,850 | 1,925 |
| 4,8 mm | 50 % | 20,808 | 16,884 | 3,924 | 1,962 |
| 4,8 mm | 60 % | 20,780 | 17,139 | 3,641 | 1,820 |
| 3,8 mm | 40 % | 20,536 | 16,168 | 4,368 | 2,184 |
| 3,8 mm | 50 % | 20,322 | 16,348 | 3,974 | 1,987 |
| 3,8 mm | 60 % | 20,713 | 16,492 | 4,221 | 2,111 |

Přechod z 50 na 60 % snížil průměrnou absolutní odchylku při 4,8 mm o 0,142 N. Při 3,8 mm ji naopak zvýšil o 0,124 N. Hodnota 50 % má z těchto tří nastavení nejmenší nejhorší rozdíl příjezdů přes oba odstupy a všech 48 kroků (3,980 N).

## Kontroly a omezení

Při 50 % se všechny čtyři přípravné záznamy i soubory poloh a rychlostí shodovaly s původními do posledního bajtu. Všech 192 následných kontrolních kroků odpovídalo v49. V každém z 576 měřených kroků jsme ověřili objem 13,122 l, odstup od bloku, rozklad svislých sil na obou stěnách a jejich výslednici.

Porovnáváme dvě celé dráhy. Stejně jako ve [v44](Prijezd-v44.md) trvala příprava zdola o 3,6 s déle. Z rozdílu proto nelze samostatně určit vliv posledního směru pohybu. Výsledky také neprokazují správnost vztlaku pro jiné rozměry, rozlišení vody nebo volně plovoucí předmět.

## Další pokus

Z každého kontrolního stavu při 50 % vytvoříme shodné kopie. Jedna zůstane bez pohybu, v dalších blok vychýlíme o 0,5, 1 nebo 2,5 mm nahoru či dolů a vrátíme stejným časovým průběhem. Při stejné době držení porovnáme síly s nehybnou kontrolou. Zjistíme tak, jak malé vychýlení dokáže změnit výslednou sílu při stejném ponoření a stejné předchozí historii vody.

[Příprava](priprava/preparation.csv) · [Kroky](priprava/traces.csv) · [Rozdíly příjezdů](priprava/history.csv) · [Průběhy](priprava/cases.csv) · [Souhrn](priprava/summary.csv) · [Změny proti v49](priprava/changes.csv)
