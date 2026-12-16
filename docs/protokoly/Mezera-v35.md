# E05 · Co drží blok nad dnem?

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v35/Mezera.mp4) · [Přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v35/Mezera.html) · [Souhrn měření](mezera/summary.csv) · [Opakování pokusu](../../Lab/Gap/README.md)

**Přebytečná síla se objevila i u uzavřeného bloku s pevnou hmotností.** Po uvolnění klesl z 25 mm zhruba na 20 mm nad podlahou. V poslední sekundě už klesal jen o setiny milimetru. Voda ho podpírala přibližně o 3,25 N více, než odpovídá hydrostatice. Větší část rozdílu vznikla pod blokem. O příčině může rozhodnout délka čekání a způsob, jakým výpočet řeší kontakt částic se stěnou.

## Kontrola bez přítoku

Ve [v34](Zaplaveni-v34.md) se měnila hmotnost obsahu nádoby i její náklon. Pro kontrolu jsme místo otevřené nádoby použili uzavřený blok stejné vnější velikosti 150 × 150 × 90 mm. Jeho hmotnost 2,356 kg odpovídá plášti 1,6 kg a dávce 756 ml vody. Hmotnost i vytlačený objem 2 025 ml zůstávají pevné. Blok se pohybuje jen svisle.

V nádrži 330 × 270 mm je 10 449 ml vody, takže klidová hladina s ponořeným blokem leží 140 mm nad podlahou. Na rozdíl od otevřené nádoby voda zatěžuje i horní plochu. Nejmenší překrytí horní stěny podle objemu vody v okrajovém pásu nádrže bylo v obou pokusech přes 21 mm. Jde o prostorový odhad, místní hladina kolísá.

- Tíha bloku je 23,11236 N. Klidový vztlak při hustotě vody 1 000 kg/m³ je 19,86525 N. Při nulové rychlosti v klidné vodě by převažovala tíha o 3,24711 N.
- Rozteč je 10 mm. Kontaktní odstup středu částice od bloku činí 4,8 nebo 3,8 mm. Od podlahy je v obou případech 4,8 mm. Obě vodorovné stěny bloku používají stejný poloviční příspěvek k hustotě jako vnější dno ve v34.
- Nejprve držíme mezeru 20 mm, zvedneme blok na 25 mm, spustíme jej v krocích po 2,5 mm na 10 mm a opět zvedneme na 25 mm. Každý přesun trvá 0,15 s a následné držení 0,45 s. Z každé zastávky uvádíme průměr za posledních 0,2 s.
- V čase 8,4 s blok uvolníme z klidu. Další dvě sekundy jeho svislou rychlost mění tíha a impulsy od vody. Pomocný doraz chybí. Příliš úzká mezera by ukončila měření chybou.

## Záleží na tom, odkud blok přijel

V tabulce je svislá síla vody v N, kladně vzhůru, bez tíhy bloku. Uvedeny jsou mezery, na kterých jsme zastavili z obou směrů.

| Mezera | 4,8 mm po spuštění | 4,8 mm po zvednutí | 3,8 mm po spuštění | 3,8 mm po zvednutí |
|---|---:|---:|---:|---:|
| 12,5 mm | 15,87 | 11,39 | 17,21 | 11,26 |
| 15,0 mm | 21,23 | 14,64 | 24,50 | 18,34 |
| **17,5 mm** | **27,79** | **21,59** | **27,39** | **20,62** |
| 20,0 mm | 25,50 | 20,01 | 23,26 | 17,81 |
| 22,5 mm | 20,88 | 16,19 | 18,63 | 13,82 |

Při mezeře 17,5 mm by síla vody po spuštění překonala tíhu, po zvednutí by převážila tíha. Rozdíl mezi směry je **6,20 a 6,77 N**. Z toho na změnu kontaktních korekcí připadá 5,18 a 4,61 N a na korekce hustoty 1,02 a 2,16 N. Oba mechanismy se vzájemně ovlivňují. Rozklad ukazuje, kudy se přenáší síla, sám o sobě neurčuje zdroj chyby.

Při nejmenší mezeře 10 mm vyšla síla 27,99 a 17,77 N. Zmenšení odstupu tak v jednom místě změnilo znaménko odchylky od klidového vztlaku. Jednotná oprava přičtením nebo odečtením konstanty by v jiných polohách výsledek zhoršila.

## Po uvolnění

| Měření | [4,8 mm](mezera/gap-48.csv) | [3,8 mm](mezera/gap-38.csv) |
|---|---:|---:|
| Mezera na konci | 20,559 mm | 19,379 mm |
| Změna za poslední sekundu | −0,045 mm | −0,054 mm |
| Průměrná síla vody za poslední sekundu | 23,112 N | 23,113 N |
| Odchylka od klidového vztlaku | +3,247 N | +3,248 N |
| Odchylka velikosti síly zdola | +2,709 N | +2,384 N |
| Odchylka velikosti síly shora | −0,538 N | −0,864 N |
| Průměrný tlak zdola / shora | 1 292 / 265 Pa | 1 289 / 262 Pa |

Každou stěnu porovnáváme s tlakem v její aktuální hloubce pod klidovou hladinou. Pro mezeru h v mm je klidový tlak zdola `9,81 × (140 − h)` Pa a shora `9,81 × (50 − h)` Pa. Sílu získáme násobením plochou 0,0225 m². Síla shora působí dolů, takže její podhodnocení zvyšuje výslednou sílu vzhůru. Tlak v simulaci je průměr odvozený ze svislého impulsu včetně kontaktu na hranách.

## Co jsme ověřili a co zbývá

V obou bězích se zachoval počet 10 449 částic po 1 ml. U všech přijatých kroků kontrolujeme vzdálenost částic od uzavřeného bloku. Ani jeden krok délky 1/480 s nevyžadoval opakování. V 1 250 uložených vzorcích při 60 Hz souhlasí rozklad síly zdola a shora i podle mechanismu. Po uvolnění souhlasí rychlost s integrací výsledné síly. Výpočet proběhl v samostatném jádře mimo Unreal Engine.

Podobný jev se tedy obejde bez zaplavování. Ve v34 měla nádoba jinou náplň, horní geometrii i volnost pohybu, takže nelze ztotožnit obě odchylky ani považovat rozdíl 3,25 N za chybějící část původních 6 N. Krátké zastávky navíc zahrnují doznívání proudu. Dvě sekundy volného pohybu neprokazují trvalé uváznutí.

**Další pokus** má podržet blok v mezeře 17,5 mm po příjezdu z obou směrů po dobu pěti sekund. Porovnat sílu, rychlost vody a rozložení částic v čase, poté z téhož místa blok uvolnit. Tak zjistíme, zda rozdíl mizí s prouděním, nebo přetrvává i při nízkých rychlostech.
