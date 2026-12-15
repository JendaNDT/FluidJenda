# E04 · Posun vstupu o čtyři metry po proudu

**Velká odchylka hloubky se přesunula spolu se vstupem.** V čase 61,1 s má síť 12,5 cm na novém vstupu o 219,42 mm vody víc než síť 25 cm. O metr dál je rozdíl 3,99 mm. U mostu se samotným posunem změnila hloubka na jemné síti o 0,59 mm. Z 61 odjezdů se změnil výsledek jediného. Všech 13 původních neshod mezi sítěmi zůstalo.

[Průběh měrek](../../Tests/Reference/ShiftGauge.csv) · [Profily](../../Tests/Reference/ShiftProfiles.csv) · [Jednotlivé jízdy](../../Tests/Reference/ShiftPeaks.csv) · [Srovnání jízd](../../Tests/Reference/ShiftSummary.csv) · [Bilance](../../Tests/Reference/ShiftBalance.csv) · [Zpětný tok](../../Tests/Reference/ShiftReturns.csv)

## Na telefonu

Otevři **Porovnat sítě → Údolí → Profily → Posun vstupu** nebo připoj k adrese `#posun`. Přehled používá uložená měření. Při prohlížení zůstává stav živé simulace zachovaný.

1. V čase **61,1 s** přepni mezi čtvrtým a pátým metrem tlačítky pod grafem. Tyrkysová čára patří výřezu od hráze, přerušovaná žlutá začíná o čtyři metry dál. Obě ukazují rozdíl hloubky na jemné síti vůči stejné síti 25 cm. Před novým vstupem nemáme hodnoty druhé řady.
2. Klepni na **Most**. Pod grafem je hloubka od dna v pevné poloze. V tomto místě leží mostovka 65 cm nad dnem.
3. Rozbal **Průjezdy objížďkou**. Zobrazí se odjezd v **58,9 s**. Posuň odjezd o desetinu sekundy dál a vůz projede ve všech třech případech. Čas v grafu a čas odjezdu lze měnit nezávisle.

## Kde se změnila hloubka

Hráz je v souřadnici x = 36 m. V obou výřezech měříme na stejných čtvercích 25 × 25 cm, vždy 3,5 m od osy koryta na straně pravé stopy. První dva sloupce hodnot vyjadřují rozdíl mezi sítěmi 12,5 a 25 cm. Poslední sloupec porovnává přímo oba výpočty na síti 12,5 cm. Všechny hodnoty platí pro čas **61,1 s** a zaokrouhlují se zvlášť.

| Vzdálenost od hráze | Vstup u hráze | Vstup ve 4 m | Změna po posunu |
|---|---:|---:|---:|
| 0 m · hráz | +371,27 mm | — | — |
| 4 m · nový vstup | −5,44 mm | +219,42 mm | +224,86 mm |
| 5 m | −7,28 mm | +3,99 mm | +11,28 mm |
| 54 m · zatáčka | +43,68 mm | +41,08 mm | −2,60 mm |
| 65 m · most | +7,80 mm | +8,40 mm | +0,59 mm |

Už v čase 20 s se na 4. metru změnil rozdíl mezi sítěmi z −2,69 na +368,57 mm. V každém ze 111 měření od 54,0 do 65,0 s byl největší absolutní rozdíl mezi sítěmi v úseku od nového vstupu po most přímo na novém vstupu. Odchylka v zatáčce přetrvala. Měření ukazuje citlivost na způsob zadání přítoku. Samo neurčuje, která síť je fyzikálně přesnější.

## Kdy projede nízký vůz

| Výpočet | Pokles pod limit v pevné stopě | První úspěšný odjezd | Maximum při odjezdu v 58,9 s | Neshody se sítí 25 cm |
|---|---:|---:|---:|---:|
| 25 cm · oba vstupy | 61,1 s | 57,6 s | 19,143 cm | 0 |
| 12,5 cm · od hráze | 62,4 s | 58,9 s | 19,949 cm | 13 |
| 12,5 cm · od hráze s jemnějšími kroky | 62,4 s | 58,9 s | 19,949 cm | 13 |
| 12,5 cm · od čtvrtého metru | 62,5 s | 59,0 s | 20,014 cm | 14 |

Pevná měrka sleduje pokles pod 85 cm od dna po odeznění vlny v intervalech 0,1 s. Při jízdě rozhoduje nejvyšší hladina **nad mostovkou** pod kterýmkoli ze čtyř kol na celé trase. Vůz zastaví při dosažení 20 cm. V kritické jízdě vzrostlo maximum o 0,65 mm pod pravým předním kolem po ujetí 14,05 m. Proto se změnil výsledek i při velmi malém rozdílu hloubek.

Zkoušíme odjezdy od 54,0 do 60,0 s po desetině sekundy. Každá jízda trvá 12 s při rychlosti 4 m/s. Pro srovnání měříme všech 48 m i za bodem zastavení. Základní odečet po 1 cm dává 4 801 poloh. Při vyhodnocení po 1, 2 i 4 cm (2,5, 5 a 10 ms) vychází stejná změna jediného odjezdu.

## Jak jsme oddělili vliv posunu a času

- [WaveRuns](../../Tests/Reference/WaveRuns.cpp) zopakuje [výpočet od hráze](E04-profily.md) na síti 25 cm. V řezu x = 40 m zaznamená po jednotlivých hranách průtok a obě složky toku hybnosti v každém z 26 589 přijatých kroků. Při oříznutí tedy vynecháme i vodu, která zůstala v prvních čtyřech metrech. Za 72 s prošlo přes hráz čistých 1 870,285 m³ a přes nový vstup 1 846,351 m³.
- Kontrolní přehrání od x = 40 m na síti 25 cm zachovalo všech 1 171 444 odečtů pod koly přesně. Ve společných 88 profilech jsme ověřili 721 časů na profil. Největší chyba objemové bilance jednoho metru ve všech variantách byla pod 7,4 × 10⁻¹⁰ m³.
- Jemná síť používá výšky dna z původních buněk 25 cm. Z důvodu stability rozdělila intervaly na 34 985 kroků. Časová kontrola od hráze prošla stejnými koncovými časy ve 36 882 krocích. Dodatečná dělení dobíhala k cílovému času úseky kratšími než 1,8 × 10⁻¹⁰ s. V 61,1 s se tím u mostu změnila hloubka o méně než 0,001 mm. Výsledek všech 61 jízd zůstal stejný.
- V datech znamená `control` původních 25 cm, `cropped` posunutých 25 cm, `original` původních 12,5 cm, `clock` kontrolu časových kroků na 12,5 cm a `shifted` posunutých 12,5 cm. Sloupce `tick` a `start_tick` jsou desetiny sekundy od průrvy. Souřadnice `x_m` se měří od začátku mapy.

### Omezení při zpětném toku

Při prvním přehrání v čase 3,981 s žádal záznam ze sítě 25 cm odtok přes dosud suchou jemnou buňku. Pouze pro tuto zkoušku na posunuté jemné síti jsme [omezili zpětný odběr](../../Tests/Reference/ReturnFlow.h) za interval na čtvrtinu objemu dostupného na jeho začátku. Zbytek přebírá nejbližší aktivní hrana, přednostně druhá polovina původní hrany. Když objem nelze rozdělit, výpočet skončí chybou.

Za 72 s se tak změnilo místo odběru **9,85 ml** při 245 přesunech. Z toho 0,925 ml připadlo na jinou původní hranu. Nejdelší přesun měřil 25 cm. Součet čistého přítoku za každý interval i obě předepsané složky toku hybnosti zůstaly zachované. Zpětný odtok na vstupu účtujeme odděleně od odtoku na konci mapy. Toto přerozdělení je předpokladem pokusu a jeho samostatný vliv na jízdu nemáme změřený. Živý řešič ani pravidla průjezdu se nezměnily.

## Zopakování

V kořeni rozbaleného plného balíčku stačí k ověření všech šesti tabulek ze záznamů Python 3.

```sh
python3 Tests/Reference/CompareShift.py Mereni/vlna --out build/report --check
```

Ze zdrojů lze spustit dvě krátké zkoušky a poté kompletní přepočet včetně původních průjezdů. Cíl `CheckShift` potřebuje C++17 a Python 3.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target ShiftTests
ctest --test-dir build/core -C Release -R FluidJenda.Shift --output-on-failure
cmake --build build/core --config Release --target CheckShift
```

## Další krok

Vyzkoušet pomocné buňky před vstupem s uloženou hladinou a rychlostí. Tok včetně zpětného proudění by se počítal stejně jako uvnitř koryta podle okamžitého stavu na obou stranách hrany. Ověřit shodu na 25 cm, skutečný přenesený objem a hybnost, změnu odchylky 219 mm na jemné síti i všech 61 odjezdů. Menší odchylka při změně množství přivedené vody by sama o sobě zlepšení neprokázala.
