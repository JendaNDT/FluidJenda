# E04 · Přítok vypočtený z pomocných buněk

**Ve 61,1 s klesl rozdíl hloubky mezi sítěmi na vstupu z 219,42 na 3,04 mm. U mostu se zmenšil z 8,40 na 5,25 mm.** Při měření po centimetru projede nízký vůz poprvé při odjezdu v 58,5 s. Pět dříve neúspěšných jízd tak vyšlo příznivě. Změnil se přitom i čistý přítok o −0,46 %. Shoda sítí sama o sobě nedokazuje fyzikální přesnost.

[Bilance](../../Tests/Reference/GhostBalance.csv) · [Měrky](../../Tests/Reference/GhostGauge.csv) · [Profily](../../Tests/Reference/GhostProfiles.csv) · [Průměrné rozdíly](../../Tests/Reference/GhostWindow.csv) · [Maxima pod koly](../../Tests/Reference/GhostPeaks.csv) · [Porovnání průjezdů](../../Tests/Reference/GhostSummary.csv)

## Co vyzkoušet na mobilu

1. Otevři **Porovnat sítě → Údolí → Profily → Přítok** nebo k odkazu přidej `#pritok`. Ponech **61,1 s** a klepni na **+**. O metr za vstupem už původní velký rozdíl zmizel i při pevném toku. Nová metoda zde rozdíl mírně zvětšuje.
2. Vyber **Zatáčka** a **Most**. Obě křivky ukazují, o kolik se výsledek na síti 12,5 cm liší od stejné měrky na síti 25 cm. Pod grafem lze rozbalit průměry za 111 měření a samostatnou bilanci za 72 s.
3. Rozbal **Průjezdy objížďkou**. Výchozí odjezd v 58,5 s má na jemné síti s pevným tokem maximum 20,261 cm a s pomocnými buňkami 19,941 cm. Zvol **Hraniční odjezd · 58,4 s** a přepínej mezi 2,5, 5 a 10 ms. Přepínač mění četnost odečtů pod koly ve stejném záznamu. Krok fyziky se nemění.

## Jak funguje nový vstup

V [minulém pokusu](E04-posun-vstupu.md) jsme ve vzdálenosti 4 m od hráze (x = 40 m) předepisovali tok vody i obě složky toku hybnosti. V jednom okamžiku záznam žádal odtok ze suché jemné buňky. Tehdy jsme museli část odběru přesunout.

Nový volitelný vstup [Flow::Step](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Flow.cpp) řeší rozhraní stejnou metodou jako mezi buňkami uvnitř údolí. Počítá s výškou dna, případným prahem, hloubkou a rychlostí na obou stranách. Podle stavu vody může vyjít přítok, odtok nebo uzavřená hrana. Pro každý dílčí krok používá aktuální vnitřní stav. Rychlost šíření vlny ve vnější buňce omezuje délku kroku. Při tomto pokusu jsme žádný zpětný odběr nepřesouvali.

- [Záznam před řezem](../../Tests/Reference/Ghost.h) zachycuje před každým z 26 589 kroků stav sloupce se středem v x = 39,875 m. Ukládá hloubku a součiny hloubky s oběma složkami rychlosti. Výšky dna sdílejí obě sítě. Suché řádky se obnoví jako prázdné.
- Jednu buňku šířky 25 cm převezmou na jemné síti dvě sousední buňky po 12,5 cm. Vnější stav platí do dalšího okamžiku záznamu. Zpětný tok mění objem uvnitř výřezu. Původní záznam před řezem se tím nemění, takže zatím jde o jednosměrnou vazbu.
- V [rozhraní C++](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/Flow.h) se nastavuje jedna buňka `westGhost` pro každý řádek. Její objem do výřezu nepatří. Souběžné předepsání `westFlux` se odmítne. `WestExchange()` vrací tok za poslední přijatý krok. Neúspěšný pokus jej nepřepíše. Ve výchozí scéně zůstává celé údolí včetně nádrže a hráze. Změny podmínek průjezdu ani uložených her nejsou potřeba.

## Odchylka vůči síti 25 cm

Měříme od dna na straně pravé stopy na stejných čtvercích 25 × 25 cm. Kladné znaménko označuje hlubší vodu na síti 12,5 cm. Průměrná absolutní odchylka zahrnuje časy 54,0 až 65,0 s po desetinách sekundy.

| Poloha od hráze | Pevný tok v 61,1 s | Pomocné buňky v 61,1 s | Průměr s pevným tokem | Průměr s buňkami |
|---|---:|---:|---:|---:|
| 4 m · vstup | +219,42 mm | +3,04 mm | 225,19 mm | 3,19 mm |
| 5 m | +3,99 mm | +4,26 mm | 4,45 mm | 4,64 mm |
| 54 m · zatáčka | +41,08 mm | +38,70 mm | 40,61 mm | 37,77 mm |
| 65 m · most | +8,40 mm | +5,25 mm | 7,60 mm | 4,61 mm |

## Kolik vody skutečně prošlo

[Kontrola přenosu](../../Tests/Reference/CompareGhost.py) integruje skutečné toky za každý přijatý krok odděleně od původního záznamu. V obou sloupcích je síť 12,5 cm. Pro pevný tok zde používáme kontrolní přehrání s jemnějším časovým dělením. Údaje jsou zaokrouhlené až po výpočtu.

| Veličina za 72 s | Pevný tok | Pomocné buňky |
|---|---:|---:|
| Dovnitř přes vstup | 1 846,532 m³ | 1 840,113 m³ |
| Zpět přes vstup | 0,180 m³ | 2,342 m³ |
| Čistý přítok | 1 846,351 m³ | 1 837,772 m³ |
| Voda ve výřezu | 489,025 m³ | 486,378 m³ |
| Voda odteklá na konci mapy | 1 357,326 m³ | 1 351,394 m³ |
| Přenos hybnosti x na jednotku hustoty | 8 592,495 m⁴/s | 8 601,066 m⁴/s |
| Přenos hybnosti y na jednotku hustoty | 1 525,171 m⁴/s | 1 545,210 m⁴/s |

Na začátku byl výřez suchý. V každém odečtu se čistý přítok rovná zásobě a odtoku na konci mapy dohromady v toleranci 10⁻⁷ m³. Největší odchylka bilance jednotlivého metru byla pod 1,7 × 10⁻⁹ m³. Rozdíl 8,580 m³ mezi variantami vznikl na vstupu. Přenos hybnosti v ose x vzrostl o 0,10 % a v ose y o 1,31 %. Do složky x zahrnujeme tlak a korekci výšky dna na přijímající straně. Reakce uzavřených stěn se do přenosu nezapočítávají.

## Záleží i na okamžiku odečtu

Při rychlosti 4 m/s zkoušíme všech 61 odjezdů od 54,0 do 60,0 s po desetině sekundy. Každý záznam zahrnuje 4 801 poloh všech čtyř kol za 12 s i za místem případného zastavení. Vůz zastavuje od 20 cm včetně nad mostovkou. Rozhodují nezaokrouhlené hodnoty.

| Měření pod koly | První průjezd na 25 cm | Na 12,5 cm s pevným tokem | Na 12,5 cm s buňkami | Počet neshod s 25 cm před změnou a po ní |
|---|---:|---:|---:|---:|
| 2,5 ms · 1 cm | 57,6 s | 59,0 s | 58,5 s | 14 → 9 |
| 5 ms · 2 cm | 57,6 s | 59,0 s | 58,5 s | 14 → 9 |
| 10 ms · 4 cm | 57,6 s | 59,0 s | 58,4 s | 14 → 8 |

Při odjezdu v **58,4 s** naměřila jemná síť s pomocnými buňkami pod pravým předním kolem 20,0017 cm po ujetí 14,05 m. Při odečtech po 2 cm je maximum 20,0002 cm ve 14,06 m, po 4 cm už jen 19,9972 cm ve 14,08 m. Řidší odběr přeskočil krátké překročení limitu. Tato citlivost souvisí i s přechodem mezi měřicími plochami. Přesnost zobrazených čísel nevyjadřuje jistotu skutečné průjezdnosti.

Na pevné měrce u mostu klesla hloubka pod 85 cm od dna v 61,1 s na síti 25 cm, v 62,5 s na jemné síti s pevným tokem a v 62,0 s s pomocnými buňkami. Jde o čas na konkrétním místě. Vůz tam po odjezdu ještě musí dojet.

## Kontroly a zopakování

- Na síti 25 cm se s původním výřezem shodovaly soubory časů, vlny, profilů i všech 1 171 444 měření pod koly po jednotlivých bajtech. Při každém kroku se porovnával tok v každém řádku.
- `control` označuje tento výpočet. `fixed` je původní jemný výřez s 34 985 kroky. Varianta `ghost` s pomocnými buňkami obsahuje všechny původní dělicí body a má 37 095 kroků. `clock` přehrává pevný tok přes všechny nové dělicí body. Kvůli stabilitě potřebovala 38 927 kroků, při dodatečném dělení zbývalo k cíli méně než 5 × 10⁻¹¹ s. Samotné časové dělení nezměnilo žádnou jízdu.
- Ve složce `Mereni/vlna/ghost` plného balíčku jsou původní vnější stavy, kontrolní běh, jemný běh a časová kontrola. `exchange.csv` uvádí podepsaný čistý průtok, velikost zpětného toku a obě složky toku hybnosti. Sloupce `err_*` ve `wave.csv` sčítají absolutní odchylky přenosu po řádcích a intervalech oproti původnímu zadání. Při volném výpočtu mohou růst i při správné bilanci.
- V kořeni plného balíčku ověří všech šest tabulek ze záznamů Python 3.

```sh
python3 Tests/Reference/CompareGhost.py Mereni/vlna --out build/report --check
```

Krátké testy a úplný přepočet ze zdrojů vyžadují C++17 a Python 3. Poslední příkaz přepočítá i předchozí pokusy s vlnou a může trvat desítky minut.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target GhostTests
ctest --test-dir build/core -C Release -R FluidJenda.Ghost --output-on-failure
cmake --build build/core --config Release --target CheckGhost
```

## Další krok

Propojit síť 25 cm před řezem a 12,5 cm za řezem obousměrně. Na každé společné hraně počítat jediný přenos vody a hybnosti, objem přičíst na jedné straně a odečíst na druhé. Tlakovou korekci dna vyhodnotit pro každou stranu zvlášť. Zopakovat kontrolu na stejné síti, změřit bilanci celého údolí a porovnat všech 61 jízd. Tím půjde ověřit, zda se menší odchylka udrží také při zpětné vazbě do horního úseku.
