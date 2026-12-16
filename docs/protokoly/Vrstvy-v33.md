# E05 · Přenášejí vrstvy částic pod dnem nadměrnou sílu?

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v33/Vrstvy.mp4) · [Přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v33/Vrstvy.html) · [192 zastávek](vrstvy/summary.csv) · [Porovnání nastavení](vrstvy/profiles.csv) · [Zopakovat měření](../../Lab/Layers/README.md)

**Přímý kontakt s plochou dna vysvětluje většinu rozdílu mezi oběma směry pohybu při výšce 42,5 mm.** Pod nádobou se přitom v obou případech vytvořily tři podobně pravidelné vrstvy. Jejich samotná přítomnost nedokazuje, že se částice zaklínily. Zmenšení odstupu částic od nádoby zhoršilo průměrnou přesnost síly při polovičním příspěvku vnější stěny. Výchozí odstup zůstává na 0,48 rozteče.

## Pokus

Nádrž 330 × 270 mm obsahuje 9 342 ml vody. Prázdná otevřená nádoba má vnější půdorys 150 × 150 mm a výšku 90 mm. Stejně jako ve [v32](Odpuzovani-v32.md) jde o částicový výpočet na CPU mimo Unreal Engine, s krokem nejvýše 1/480 s a záznamem 60 Hz. Odpuzování dvojic zůstalo na původním koeficientu 0,42 s dosahem 0,9 rozteče.

1. Po 0,4 s společného začátku měníme výšku dna z 60 na 40 mm a zpět. Každý pohyb o 1,25 mm trvá 0,10 s s plynulým rozjezdem i zastavením. Pak držíme výšku 0,20 s.
2. V každé z 32 zastávek počítáme průměr za posledních 0,10 s. Stejnou výšku mají oba směry v 15 vnitřních polohách. Krajní polohy jsou jen v jednom směru.
3. Pro každou výšku z objemu nádrže a vody počítáme ponor se započtením vzestupu hladiny a z něj očekávaný klidový vztlak. Čerstvě zastavená voda může být stále v pohybu. Rozdíl proti klidové síle zahrnuje i tento vliv.
4. Odstup je minimální vzdálenost středu částice od povrchu nádoby. Měníme jej na celém plášti. U podlahy i stěn nádrže zůstává 0,48 rozteče. Příspěvek vnější stěny mění odhad hustoty vody a jejího gradientu podle v30.

## Šest průběhů

Chyba je průměr absolutních odchylek od Archimédova zákona ve 32 zastávkách. Rozdíl je průměr síly po spuštění minus síly po zvednutí v 15 dvojicích. Poslední sloupec ukazuje výšku největšího rozdílu mezi směry.

| Rozteč | Odstup | Příspěvek stěny | Chyba | Rozdíl | Největší rozdíl | Výška |
|---|---:|---:|---:|---:|---:|---:|
| 15 mm | 7,2 mm | 50 % | 2,024 N | 3,955 N | 5,150 N | 55 mm |
| 15 mm | 5,7 mm | 50 % | 2,075 N | 3,571 N | 4,838 N | 53,75 mm |
| 15 mm | 7,2 mm | 100 % | 2,493 N | 3,946 N | 4,589 N | 45 mm |
| 15 mm | 5,7 mm | 100 % | 2,447 N | 4,067 N | 5,174 N | 53,75 mm |
| 10 mm | 4,8 mm | 50 % | 1,663 N | 3,058 N | 4,734 N | 48,75 mm |
| 10 mm | 3,8 mm | 50 % | 1,705 N | 3,086 N | 4,770 N | 48,75 mm |

Při původním relativním odstupu a polovičním příspěvku stěny snížila jemnější rozteč průměrnou chybu o 18 %. Výška největšího rozdílu mezi směry se posunula z 55 na 48,75 mm. Největší přebytek síly při spouštění se posunul ze 42,5 na 40 mm, tedy až na okraj prozkoumaného intervalu. Ze dvou roztečí v tomto intervalu nelze potvrdit pravidelné opakování chyby po jedné vrstvě.

## Dlouhé zastavení ve výšce 42,5 mm

Při rozteči 15 mm, odstupu 7,2 mm a příspěvku stěny 50 % je očekávaný vztlak 18,411 N. Obě větve kopírují [základní měření](vrstvy/15-48-50.csv) až do zastávky. Poté [po spuštění](vrstvy/hold-14.csv) i [po zvednutí](vrstvy/hold-18.csv) držíme výšku dalších 2,40 s. Řešič pokračuje bez restartu.

| Veličina | Spuštění, krátce | Zvednutí, krátce | Spuštění, závěr | Zvednutí, závěr |
|---|---:|---:|---:|---:|
| Svislá síla | 22,316 N | 18,374 N | 20,015 N | 18,827 N |
| Přímý kontakt s plochou dna | 15,974 N | 11,900 N | 13,780 N | 12,519 N |
| Přímý kontakt se zaoblením | 0,072 N | 0,007 N | 0,060 N | 0,000 N |
| Příspěvek hustoty | 6,270 N | 6,467 N | 6,175 N | 6,307 N |
| Voda pod půdorysem | 994,5 ml | 995,6 ml | 989,1 ml | 997,1 ml |
| Pravidelnost vrstev | 84,0 % | 84,0 % | 84,6 % | 83,2 % |

Krátká okna zahrnují posledních 0,10 s původní zastávky, závěrečná posledních 0,30 s prodloužení. Rozdíl sil klesl z 3,941 na 1,188 N. Rozdíl samotného přímého kontaktu s plochou dna klesl ze 4,074 na 1,261 N. Příspěvek hustoty jej částečně vyrovnal. Svislá složka přímého kontaktu na svislých bocích vodorovné nádoby byla zanedbatelná. Boční omezení mohou nepřímo měnit uspořádání částic. Přehrávač v režimu Čekání ukazuje hodnoty za jednotlivé intervaly 1/60 s, proto se poslední snímek mírně liší od průměru v tabulce.

Ve středových 90 × 90 mm pod dnem sledujeme počty středů v pásmech po 1 mm. Pro výšky středů z a rozteč d vyjadřuje pravidelnost velikost průměru jednotkových vektorů s úhly 2πz/d. Při shodné fázi dosáhne 100 %. Tato hodnota neříká, kolik vrstev je obsazeno, ani jak dobře mohou částice odtékat. Podobná pravidelnost může doprovázet různou sílu.

## Plnění bez postrčení

Plášť o hmotnosti 1 600 g se může pohybovat svisle a naklánět kolem jedné osy. Po 0,5 s začíná dávkování 180 ml/s, které trvá 4,2 s. Následuje 3,4 s bez dávkování. Celková dávka 756 ml překračuje statickou rezervu 425 ml. Všechny varianty používají poloviční příspěvek vnější stěny už od začátku plnění.

| Rozteč a odstup | Výška středu dna v 8,1 s | Uvnitř z nádrže | Celkem uvnitř |
|---|---:|---:|---:|
| [15 a 7,2 mm](vrstvy/fill-15-48.csv) | 32,87 mm | 3,375 ml | 759,375 ml |
| [15 a 5,7 mm](vrstvy/fill-15-38.csv) | 30,48 mm | 10,125 ml | 766,125 ml |
| [10 a 4,8 mm](vrstvy/fill-10-48.csv) | 32,42 mm | 12 ml | 768 ml |
| [10 a 3,8 mm](vrstvy/fill-10-38.csv) | 28,92 mm | 173 ml | 929 ml |

Při rozteči 10 mm a odstupu 3,8 mm přibylo za poslední sekundu uvnitř 69 ml okolní vody a dno kleslo o 0,86 mm. **Záznam končí během zaplavování.** Ani v jednom pokusu nezasáhl doraz ve výšce jedné rozteče nad podlahou. Při různém přítoku se liší i hmotnost obsahu. Rozdíl konečných výšek proto nevyjadřuje jen změnu vztlaku při stejné hmotnosti.

## Omezení a další krok

Ve 12 bězích a 6 468 vzorcích souhlasil celkový objem podle počtu částic a dodané dávky. Kontrola přípustné polohy po přijatých krocích nezjistila průchod stěnou. Kontrola poloh je diskrétní, nevylučuje chybu mezi kroky. Zkouška nezahrnuje skutečné dosednutí na podlahu, volný pohyb ve všech osách ani měření na skutečné nádrži.

Další experiment má prodloužit obě plnění s roztečí 10 mm, zaznamenávat průtok přes okraj a pokles dna až do ustálení nebo zásahu dorazu. Přidat kontrolu se stejnou předepsanou hmotností bez přítoku, aby bylo možné rozlišit účinek kontaktu od dodatečného zatížení.
