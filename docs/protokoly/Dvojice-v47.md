# E05 · Vliv odpuzování dvojic částic

[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v47/Dvojice.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v47/Dvojice.mp4) · [Graf sil](https://github.com/JendaNDT/FluidJenda/releases/download/v47/Dvojice.jpg) · [Data včetně výchozích stavů](https://github.com/JendaNDT/FluidJenda/releases/download/v47/Dvojice-data.zip) · [Opakování pokusu](../../Lab/Pairing/README.md)

**Odpuzování ponecháváme zapnuté.** Po vypnutí se při běžné gravitaci zmenšil rozdíl mezi příjezdy o 6,7 až 7,1 %. Zároveň se průměrná absolutní odchylka síly od klidového vztlaku zvětšila z 1,975 na 2,304 N. Ve třech ze čtyř výchozích stavů se hodnota vzdálila od očekávaného vztlaku.

## Co jsme změnili

Ve [v46](Gravitace-v46.md) se nejvíce lišil přímý kontakt částic se spodní stěnou. Do kontaktu může částici zatlačit i soused, který se k ní příliš přiblížil. Proto jsme ze stejných čtyř uložených stavů zopakovali první krok s běžným odpuzováním dvojic bližších než 9 mm a s jeho silou nastavenou na nulu.

Blok o rozměrech 150 × 150 × 90 mm zůstal pevný ve výšce 47,5 mm nade dnem. V každé kopii jsme vynulovali rychlosti všech 13 122 částic. Ponechali jsme jejich polohy, pořadí, výpočet hustoty, kontakty se stěnami a čtyři iterace. Každý stav jsme porovnali s běžnou gravitací vody i s jejím vypnutím na jediný krok o délce 1/480 s.

## Průměrná síla vody při běžné gravitaci

Plně ponořený blok vytlačí 2,025 l vody. Při hustotě 1 000 kg/m³ a tíhovém zrychlení 9,81 m/s² odpovídá klidový vztlak 19,86525 N. Porovnáváme svislou sílu vody na blok bez jeho tíhy a bez reakce držáku. Odchylka je měřená síla minus klidový vztlak. Kladná hodnota znamená větší sílu vzhůru.

| Odstup | Příjezd | Zapnuto (N) | Vypnuto (N) | Odchylka zapnuto (N) | Odchylka vypnuto (N) |
|---|---|---:|---:|---:|---:|
| 4,8 mm | Shora | 20,808 | 19,646 | +0,942 | −0,219 |
| 4,8 mm | Zdola | 16,879 | 15,982 | −2,986 | −3,883 |
| 3,8 mm | Shora | 20,320 | 19,155 | +0,455 | −0,710 |
| 3,8 mm | Zdola | 16,347 | 15,464 | −3,518 | −4,402 |

Po vypnutí klesla síla ve všech čtyřech případech. Při příjezdu shora klesla více než při příjezdu zdola. Tím se obě hodnoty sblížily. Po příjezdu zdola přitom byla síla už původně příliš nízká. Pro průměrnou absolutní odchylku mají všechny čtyři stavy stejnou váhu. Počítáme před zaokrouhlením.

## Jak se změnil kontakt se spodní stěnou

V tabulce uvádíme velikost rozdílu mezi příjezdy v mN·s. Jde jen o přímý svislý kontakt na spodní stěně. První a čtvrtá korekce jsou průběžné součty v rámci téhož kroku. Po příjezdu zdola byl tento kontakt ve všech uvedených případech slabší.

| Odstup a gravitace | Po 1. zapnuto | Po 1. vypnuto | Po 4. zapnuto | Po 4. vypnuto |
|---|---:|---:|---:|---:|
| 4,8 mm · s gravitací | 1,743 | 1,635 | 6,345 | 5,790 |
| 4,8 mm · bez gravitace | 1,912 | 1,805 | 6,762 | 6,164 |
| 3,8 mm · s gravitací | 1,424 | 1,382 | 5,642 | 5,254 |
| 3,8 mm · bez gravitace | 1,555 | 1,505 | 5,933 | 5,538 |

## Celkový impuls vody

Do výsledku vstupují kontakty i reakce na korekci hustoty na obou stěnách. Odečítáme impuls po příjezdu shora od impulsu po příjezdu zdola. Záporné číslo znamená, že po příjezdu zdola voda působila slaběji směrem vzhůru. Poslední sloupec porovnává velikosti těchto rozdílů.

| Odstup a gravitace | Zapnuto (mN·s) | Vypnuto (mN·s) | Pokles rozdílu |
|---|---:|---:|---:|
| 4,8 mm · s gravitací | −8,184 | −7,634 | 6,7 % |
| 4,8 mm · bez gravitace | −6,736 | −6,183 | 8,2 % |
| 3,8 mm · s gravitací | −8,276 | −7,690 | 7,1 % |
| 3,8 mm · bez gravitace | −7,111 | −6,517 | 8,3 % |

## Co z výsledků plyne

Odpuzování dvojic během posledního kroku vysvětluje jen část citlivosti na příjezd. Všechny výchozí stavy vznikly se zapnutým odpuzováním. Jeho dřívější vliv na rozložení částic tedy zůstává zachovaný. Dráhy mají různé délky i průběhy. Čtyři případy neoddělují vliv samotného směru od celé historie.

Hodnota klidového vztlaku slouží jako fyzikální reference. Jednorázové zastavení rychlostí nezaručuje rovnovážné rozložení částic. Jeden krok neověřuje dlouhodobou stabilitu ani volný pohyb bloku. U větve bez gravitace sledujeme jen okamžitou odezvu dříve připravené vody. Výpočet proběhl na CPU mimo Unreal Engine.

## Kontroly a další zkouška

Při opakování se zapnutým odpuzováním jsme porovnali všechny impulsy a kontaktní mapy s v46. Před první korekcí se obě varianty shodují. Příspěvek stěn k hustotě v první iteraci také souhlasí. Po změně poloh se mohou lišit i následné korekce hustoty. Kontrolujeme objem 13,122 l, neproniknutí částic do bloku a součty obou map proti nezávislým údajům z jádra.

Další zkouška oddělí vliv stěny bloku na výpočet hustoty. Zopakujeme stejné stavy s tímto příspěvkem i bez něj, při obou nastaveních odpuzování. Pevná kolize s blokem zůstane aktivní. Porovnáme přímý kontakt dole a odchylku od klidového vztlaku.

[Síly](dvojice/forces.csv) · [Rozdíly po fázích](dvojice/difference.csv) · [Impulsy bez odpuzování](dvojice/impulses.csv) · [Mapy bez odpuzování](dvojice/contacts.csv) · [Výchozí měření](gravitace)
