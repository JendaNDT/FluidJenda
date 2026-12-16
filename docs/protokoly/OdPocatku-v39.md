# E05 · Dosah odpuzování od počátku

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v39/OdPocatku.mp4) · [Přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v39/OdPocatku.html) · [Přehled posunů](https://github.com/JendaNDT/FluidJenda/releases/download/v39/OdPocatku.jpg) · [Porovnání](od-pocatku/comparison.csv) · [Opakování pokusu](../../Lab/Initial/README.md)

**Při dosahu 8 mm od naplnění nádrže se těžší blok stále nepotápí spolehlivě.** Po příjezdu shora se při obou kontaktních odstupech zvedl, po příjezdu zdola mírně klesl. Rozdíl mezi konečnými polohami se při kratším dosahu v obou případech zvětšil. Výchozí dosah zůstává na 0,9 rozteče, tedy 9 mm v tomto pokusu.

## Proč jsme zkoušku zopakovali

Ve [v38](Dosah-v38.md) jsme zkrátili dosah až po pěti sekundách držení, jednorázově zastavili vodu a měřili další sekundu s pevným blokem. Průměrná absolutní odchylka od klidového vztlaku klesla o 17,4 %. Tehdy už ale byly částice rozmístěné vlivem původního dosahu a změna rozkmitala vodu.

Tentokrát každý běh začal na stejné mřížce 10 449 částic po 1 ml. Vždy před naplněním jsme nastavili dosah 9 nebo 8 mm. Odpuzování mělo stejnou sílu korekce 0,42. Po celou dobu jsme zachovali zvolené nastavení a při držení ani uvolnění jsme vodu nezastavovali.

Dráha odpovídá [v36](Vydrz-v36.md). Poslední přesun vedl z mezery 20 mm shora nebo z 15 mm zdola do 17,5 mm. Obě dráhy mají před posledním přesunem jinou historii. V čase 0 s skončil příjezd, v čase 5 s jsme blok uvolnili z klidu a do 7 s sledovali volný svislý pohyb. Změnili jsme také kontaktní odstup středu částic od bloku mezi 4,8 a 3,8 mm. U podlahy zůstal 4,8 mm.

## Síla vody před uvolněním

Ponořený uzavřený blok o rozměrech 150 × 150 × 90 mm vytlačí 2,025 litru vody. Při hustotě 1 000 kg/m³ odpovídá klidový vztlak 19,86525 N. Tíha bloku o hmotnosti 2,356 kg je 23,11236 N. V klidné vodě by tak převažovala tíha o 3,24711 N.

Tabulka uvádí průměry za posledních 0,2 s držení. Šipka vede od dosahu 9 mm k 8 mm. Rychlost v mezeře měříme kvadratickým průměrem rychlostí částic pod celým půdorysem bloku. Odkazy vedou k průběhům z obou běhů.

| Příjezd | Odstup | Síla vody (N) | Nad klidovým vztlakem (N) | Rychlost v mezeře (mm/s) | Záznam |
|---|---:|---:|---:|---:|---|
| Shora | 4,8 mm | 27,12 → 26,34 | +7,25 → +6,48 | 0,48 → 3,24 | [9 mm](od-pocatku/down-48-9.csv) · [8 mm](od-pocatku/down-48-8.csv) |
| Zdola | 4,8 mm | 22,57 → 22,23 | +2,70 → +2,37 | 0,59 → 0,51 | [9 mm](od-pocatku/up-48-9.csv) · [8 mm](od-pocatku/up-48-8.csv) |
| Shora | 3,8 mm | 25,96 → 27,74 | +6,10 → +7,88 | 0,25 → 1,87 | [9 mm](od-pocatku/down-38-9.csv) · [8 mm](od-pocatku/down-38-8.csv) |
| Zdola | 3,8 mm | 21,38 → 21,72 | +1,51 → +1,85 | 3,51 → 0,27 | [9 mm](od-pocatku/up-38-9.csv) · [8 mm](od-pocatku/up-38-8.csv) |

Každý ze čtyř případů má stejnou váhu. Nejprve jsme zprůměrovali sílu v daném okně, pak spočítali její absolutní odchylku od klidového vztlaku a nakonec průměr čtyř odchylek.

| Konec držení | Dosah 9 mm | Dosah 8 mm | Změna odchylky |
|---|---:|---:|---:|
| Posledních 0,2 s | 4,392 N | 4,644 N | +5,7 % |
| Poslední 1 s | 4,344 N | 4,668 N | +7,5 % |

Při odstupu 4,8 mm se rozdíl sil mezi příjezdy za posledních 0,2 s zmenšil z 4,55 na 4,11 N. Při 3,8 mm vzrostl ze 4,59 na 6,02 N. Výsledek závisí na kombinaci dosahu a kontaktu. Voda se navíc stále pohybovala, takže odchylka od klidové hodnoty může zahrnovat i dynamické účinky.

## Kam se blok skutečně posunul

Hodnoty udávají změnu mezery za dvě sekundy po uvolnění. Kladné znaménko znamená zvednutí, záporné pokles. Poslední sloupec porovnává konečné polohy po různých příjezdech při stejném nastavení.

| Odstup | Dosah | Příjezd shora | Příjezd zdola | Rozdíl poloh |
|---|---:|---:|---:|---:|
| 4,8 mm | 9 mm | +0,969 mm | −0,056 mm | 1,025 mm |
| 4,8 mm | 8 mm | +1,114 mm | −0,073 mm | 1,187 mm |
| 3,8 mm | 9 mm | +0,343 mm | −0,172 mm | 0,515 mm |
| 3,8 mm | 8 mm | +0,931 mm | −0,293 mm | 1,224 mm |

Při odstupu 4,8 mm po příjezdu shora zpočátku odpovídá menší síle i menší posun. V prvním snímku po uvolnění se blok zvedl o 0,077 mm při 9 mm a o 0,068 mm při 8 mm. Po 0,2 s už bylo pořadí opačné, 0,692 a 0,744 mm. Síla těsně před uvolněním tedy sama nestačí k předpovědi posunu.

V poslední sekundě volného pohybu byla průměrná síla vody ve všech osmi bězích po zaokrouhlení 23,11 N. To odpovídá tíze bloku a převyšuje klidový vztlak přibližně o 3,25 N. Dvě sekundy pozorování nestačí k prokázání trvalé rovnováhy.

## Kontroly a omezení

Výpočet proběhl v samostatném částicovém jádře na CPU mimo Unreal Engine. [Souhrn po časových oknech](od-pocatku/summary.csv) odděluje příjezd, držení a volný pohyb.

- Osm běhů obsahuje celkem 43 584 kroků po 1/480 s bez opakování. Všech 5 456 vzorků včetně výchozích stavů zachovalo objem 10 449 ml. Součet příspěvků sil souhlasí a po uvolnění odpovídá rychlost nezávislé integraci výsledné síly.
- Při dosahu 9 mm se všech 2 728 kontrolních vzorků shoduje v původních sloupcích s v36 v toleranci 0,000001 v jednotkách daného sloupce.
- Nejmenší rozestup středů v celé nádrži byl 8,207 mm při dosahu 9 mm a 7,400 mm při dosahu 8 mm. V obou případech nastal pod blokem během příjezdu. Žádná dvojice se nepřiblížila pod 6 mm ani pod varovnou mez 1 mm. Při kratším dosahu bylo v jednom kroku až 6 835 dvojic blíž než 8 mm. Dosah určuje začátek korekce, skutečné rozestupy mohou být menší. Měření nevylučuje dlouhodobé shlukování.
- Z objemu v okrajové části nádrže vychází odhad hladiny vždy alespoň 21 mm nad horní stěnou. Místní hladina může kolísat. Závěry se vztahují k této nádrži, rozteči a drahám bloku.

**Další pokus** má ověřit vliv blízké podlahy. Pod blokem při držení zbývá jen 1,75 rozteče částic. Navrhujeme snížit podlahu o 30 mm a doplnit tři vrstvy vody po 10 mm, ponechat stejnou hloubku ponoření i dráhu vůči hladině a s původním dosahem 9 mm porovnat mezery 17,5 a 47,5 mm. Klidový vztlak má zůstat stejný. Změna rozdílu mezi oběma příjezdy ukáže, jak citlivý je výpočet na tloušťku vrstvy vody pod blokem.
