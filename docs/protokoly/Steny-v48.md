# E05 · Stěny bloku a hustota vody

[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v48/Steny.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v48/Steny.mp4) · [Graf sil](https://github.com/JendaNDT/FluidJenda/releases/download/v48/Steny.jpg) · [Data a výchozí stavy](https://github.com/JendaNDT/FluidJenda/releases/download/v48/Steny-data.zip) · [Opakování pokusu](../../Lab/Wall/README.md)

**Příspěvek stěn k výpočtu hustoty ponecháváme zapnutý.** Po vypnutí se při běžné gravitaci a zapnutém odpuzování dvojic průměrná absolutní odchylka od klidového vztlaku zvětšila z 1,975 na 11,561 N. Výpočet ztratil také část síly přímého kontaktu.

## Proč záleží na stěně

Částice u stěny má na jedné straně pevný blok. Při výpočtu hustoty jí proto chybějí sousední částice, které by měla uvnitř kapaliny. Jádro tuto chybějící část odhaduje podle vzdálenosti od stěny. Blok ve výchozím nastavení používá polovinu vypočteného příspěvku i jeho gradientu.

Zopakovali jsme čtyři stavy z [v46](Gravitace-v46.md) při obou nastaveních odpuzování z [v47](Dvojice-v47.md). V jedné kopii jsme vynulovali příspěvek všech stěn bloku k hustotě i jeho gradient. Výpočet hustoty mezi částicemi, pevné kolize s blokem a zrcadlení u stěn nádrže zůstaly aktivní. Zásah se týká pouze měřicího programu.

## Co se stalo se silou vody

Blok o rozměrech 150 × 150 × 90 mm zůstal pevný ve výšce 47,5 mm nade dnem. Vytlačí 2,025 l vody. Při hustotě 1 000 kg/m³ a zrychlení 9,81 m/s² odpovídá klidový vztlak 19,86525 N. Měříme svislou sílu vody bez tíhy bloku a reakce držáku. Všech 13 122 částic začínalo s nulovou rychlostí.

Tabulka ukazuje průměrnou sílu vody za jediný krok 1/480 s při běžné gravitaci a zapnutém odpuzování. Poslední dva sloupce rozkládají změnu po vypnutí na ztrátu přímé reakce stěn při korekci hustoty a změnu síly přímého kontaktu. Záporné hodnoty označují oslabení síly vzhůru.

| Odstup | Příjezd | Zapnuto (N) | Vypnuto (N) | Změna (N) | Vliv hustoty (N) | Změna kontaktu (N) |
|---|---|---:|---:|---:|---:|---:|
| 4,8 mm | Shora | 20,808 | 10,271 | −10,536 | −6,697 | −3,840 |
| 4,8 mm | Zdola | 16,879 | 7,548 | −9,332 | −6,802 | −2,530 |
| 3,8 mm | Shora | 20,320 | 8,653 | −11,667 | −7,834 | −3,834 |
| 3,8 mm | Zdola | 16,347 | 6,746 | −9,602 | −7,330 | −2,272 |

Například po příjezdu zdola při 3,8 mm klesla síla o 9,602 N. Vynechání samotné reakce stěn by ubralo 7,330 N. Po změně korekcí se částice opíraly o blok jinak a výsledný kontakt oslabil o dalších 2,272 N. Součty počítáme před zaokrouhlením.

## Jak spolu souvisejí obě korekce

Každý řádek zahrnuje čtyři výchozí stavy při běžné gravitaci. Průměrná absolutní odchylka přiřazuje každému stejnou váhu. Poslední dva sloupce uvádějí velikost rozdílu síly mezi příjezdy shora a zdola.

| Odpuzování dvojic | Příspěvek stěn | Průměrná síla (N) | Průměrná absolutní odchylka (N) | Rozdíl při 4,8 mm (N) | Rozdíl při 3,8 mm (N) |
|---|---|---:|---:|---:|---:|
| Zapnuto | Zapnuto | 18,589 | 1,975 | 3,928 | 3,973 |
| Zapnuto | Vypnuto | 8,304 | 11,561 | 2,724 | 1,907 |
| Vypnuto | Zapnuto | 17,562 | 2,304 | 3,664 | 3,691 |
| Vypnuto | Vypnuto | 7,014 | 12,851 | 2,051 | 1,495 |

Po vypnutí obou korekcí se výsledky příjezdů nejvíce přiblížily. Všechny čtyři síly ale klesly pod polovinu klidového vztlaku. Dostatečná velikost síly a malá citlivost na předchozí dráhu jsou dvě samostatná kritéria.

## Kontroly a omezení

- Přepočítali jsme i kontrolní větve v46 a v47 a porovnali je s uloženými impulsy a mapami. Před první korekcí jsou kontakty v každé dvojici stejné. Poté kontrolujeme nulový příspěvek stěn ve vypnuté větvi, objem 13,122 l, neproniknutí částic do bloku a součty map.
- Zkouška zahrnuje také stejné stavy s gravitací vody vypnutou pouze na poslední krok. I tam se síla po vynechání příspěvku stěn zmenšila ve všech osmi dvojicích. Rozložení vody vznikalo při běžné gravitaci, proto tento krátký pokus nesrovnáváme s ustálenou beztíží.
- Výpočet proběhl na CPU mimo Unreal Engine. Výchozí polohy částic vznikly při původním nastavení. Změna na jediný krok neověřuje dlouhodobý vztlak, stabilitu ani volný pohyb bloku. Měření také neurčuje, jak velký příspěvek stěn je optimální.

[Síly](steny/forces.csv) · [Rozklad změny v pěti fázích](steny/effects.csv) · [Měření s odpuzováním](steny/pairs) · [Měření bez odpuzování](steny/no-pairs)

## Další zkouška

Při zapnutém odpuzování porovnat 40, 50 a 60 % příspěvku stěn. U všech čtyř stavů sledovat prvních 100 ms s pevným blokem. Vedle prvního kroku porovnat průměrnou sílu, její kolísání a rozdíl mezi příjezdy. To ukáže, zda se výhoda některého nastavení udrží i po opětovném rozproudění vody.
