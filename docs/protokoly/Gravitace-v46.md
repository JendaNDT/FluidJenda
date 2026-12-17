# E05 · Síly na ponořený blok

[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v46/Gravitace.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v46/Gravitace.mp4) · [Přehled impulsů](https://github.com/JendaNDT/FluidJenda/releases/download/v46/Gravitace.jpg) · [Data včetně čtyř stavů](https://github.com/JendaNDT/FluidJenda/releases/download/v46/Gravitace-data.zip) · [Opakování pokusu](../../Lab/Gravity/README.md)

**Po příjezdu zdola tlačí voda na blok slaběji směrem vzhůru. Rozdíl přetrval i při vypnutí gravitace na jediný krok. Nejvíc se mezi příjezdy změnil přímý kontakt se spodní stěnou.**

## Co zůstalo po zastavení vody

Ve [v45](Rychlosti-v45.md) nestačilo zastavit pohyb částic, aby blok po uvolnění skončil ve stejné výšce. V této zkoušce zůstává blok celou dobu pevný. Sledujeme, jak už v prvním kroku po vynulování rychlostí reagují částice rozložené kolem bloku.

Zopakovali jsme dvě předchozí dráhy a dva odstupy středů částic od bloku. Ponořený blok o rozměrech 150 × 150 × 90 mm a hmotnosti 2,025 kg jsme drželi 10,3 s ve výšce 47,5 mm nade dnem. V každém ze čtyř stavů jsme vynulovali rychlosti všech 13 122 částic. Jejich polohy a pořadí zůstaly v obou kopiích stejné. V jedné kopii jsme ponechali gravitaci vody 9,81 m/s², ve druhé ji na následující krok vypnuli.

## Kolik síly vyvíjela voda

Každá větev trvá 1/480 s. Impuls je součet příspěvků vody za tento krok. Kladné znaménko znamená směr vzhůru. Dělením impulsu délkou kroku získáme průměrnou sílu vody bez tíhy bloku a reakce držáku.

| Odstup a podmínky | Shora (mN·s) | Zdola (mN·s) | Zdola − shora (mN·s) | Shora (N) | Zdola (N) |
|---|---:|---:|---:|---:|---:|
| 4,8 mm · s gravitací | 43,349 | 35,166 | −8,184 | 20,808 | 16,879 |
| 4,8 mm · bez gravitace | 62,384 | 55,648 | −6,736 | 29,944 | 26,711 |
| 3,8 mm · s gravitací | 42,333 | 34,057 | −8,276 | 20,320 | 16,347 |
| 3,8 mm · bez gravitace | 61,540 | 54,429 | −7,111 | 29,539 | 26,126 |

Pro srovnání, klidový vztlak při běžné gravitaci by byl 19,86525 N, tedy 41,386 mN·s za krok. U vypnuté gravitace není vhodné srovnávat výsledek s touto hodnotou. Počáteční rozložení částic vznikalo pod tíží vody. Vypnutí zrychlení toto rozložení zachová a jeho okamžitá reakce může být silná. Pokus neměří ustálenou vodu ve stavu beztíže.

## Která stěna přispěla k rozdílu

Všechna čísla v dalších tabulkách jsou v mN·s. Od měření po příjezdu zdola odečítáme měření po příjezdu shora. U každé stěny porovnáváme velikost jejího příspěvku. Kladný přírůstek na horní stěně tedy zesiluje tlak směrem dolů. Výsledek vypočítáme jako součet obou spodních příspěvků minus součet obou horních.

| Odstup a podmínky | Kontakt dole | Hustota dole | Kontakt nahoře | Hustota nahoře | Výsledek |
|---|---:|---:|---:|---:|---:|
| 4,8 mm · s gravitací | −6,345 | −0,082 | 2,059 | −0,301 | −8,184 |
| 4,8 mm · bez gravitace | −6,762 | −0,013 | 0,444 | −0,483 | −6,736 |
| 3,8 mm · s gravitací | −5,642 | −1,259 | 1,585 | −0,210 | −8,276 |
| 3,8 mm · bez gravitace | −5,933 | −1,186 | 0,357 | −0,365 | −7,111 |

Například při odstupu 4,8 mm s gravitací se po příjezdu zdola spodní příspěvek zmenšil o 6,426 mN·s a horní se zvětšil o 1,757 mN·s. Obě změny oslabily výsledný impuls vzhůru. Počítáme před zaokrouhlením.

## Kdy rozdíl vznikl

První sloupec měření zachycuje kontakt po předpovědi polohy částic. Potom následují čtyři iterace, které upravují hustotu a rozestupy částic a znovu je posunou mimo pevný blok, pokud do něj zasáhly. Každý sloupec obsahuje průběžný součet uvnitř stejného kroku.

| Odstup a podmínky | Před korekcí | 1. | 2. | 3. | 4. |
|---|---:|---:|---:|---:|---:|
| 4,8 mm · s gravitací | 0,100 | −2,852 | −4,348 | −6,767 | −8,184 |
| 4,8 mm · bez gravitace | 0,000 | −2,036 | −3,419 | −5,339 | −6,736 |
| 3,8 mm · s gravitací | −0,001 | −2,464 | −4,329 | −6,479 | −8,276 |
| 3,8 mm · bez gravitace | 0,000 | −1,848 | −3,600 | −5,346 | −7,111 |

Bez gravitace je před první korekcí rozdíl nulový v přesnosti tabulky. Rozdíl vzniká při následných korekcích. Přímý kontakt zahrnuje i reakci na částice, které tyto korekce zatlačily do bloku. Samotná velikost přímého kontaktu proto neurčuje, který výpočet pohyb částic vyvolal.

## Střed a okraj spodní stěny

Kolik z rozdílu v přímém kontaktu dole připadá na krajní pás široký jeden centimetr? Každé políčko má rozměr 10 × 10 mm. Do okraje zahrnujeme i kontakty na zaoblených hranách. Tabulka uvádí součty za celou oblast, takže větší oblast může mít větší součet i při menším zatížení jednoho políčka.

| Odstup a podmínky | Střed (169 políček) | Okraj (56 políček) | Celkem |
|---|---:|---:|---:|
| 4,8 mm · s gravitací | −4,957 | −1,387 | −6,345 |
| 4,8 mm · bez gravitace | −5,222 | −1,540 | −6,762 |
| 3,8 mm · s gravitací | −4,218 | −1,424 | −5,642 |
| 3,8 mm · bez gravitace | −4,320 | −1,613 | −5,933 |

Rozdíl se projevuje i uvnitř plochy. V přehrávači vyber **Rozdíl** a přejeď myší přes spodní stěnu. Na obou mapách se zvýrazní stejné políčko. Barvy představují přímý kontakt, tabulka navíc přičítá reakci na korekci hustoty.

## Kontroly a meze výkladu

- V přípravě jsme porovnali snímky se záznamy v41, v43 a v44. U všech čtyř stavů přehráváme kontrolní krok s původními rychlostmi. Po zastavení vody se spodní, horní a celkový impuls při běžné gravitaci musí shodovat s [prvním krokem v45](rychlosti/steps.csv) s tolerancí 10⁻¹¹ N·s. Tehdy měl blok na začátku nulovou rychlost, takže se při prvním kroku také neposunul.
- Součet kontaktní mapy ověřujeme pro každou stěnu a fázi proti rozdílu celkového impulsu a příspěvku hustoty. Ověřujeme i počet částic, objem 13,122 l a odstup od bloku. Výpočet běžel na CPU mimo Unreal Engine.
- Obě dráhy mají rozdílnou délku a průběh. Měření zachycuje vliv výsledného uspořádání částic. Z těchto čtyř stavů nelze určit vliv samotného směru nezávisle na další historii. Zkouška nevypovídá o přesnosti skutečného vztlaku ani o vývoji v dalších sekundách.

[Impulsy](gravitace/impulses.csv) · [Rozdíly](gravitace/difference.csv) · [Kontakty](gravitace/contacts.csv) · [Střed a okraj](gravitace/regions.csv)

## Další zkouška

Ze stejných čtyř uložených stavů zopakovat krok s běžným a vypnutým odpuzováním blízkých dvojic částic. Zachovat korekci hustoty i kontakt s blokem. Podle změny spodního kontaktu při první a čtvrté korekci ověříme, jak velký podíl rozdílu závisí na pravidle minimálních rozestupů. Zásah zůstane omezený na pokus.
