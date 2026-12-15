# E04 · Šíření vlny od průrvy k objížďce

**I při stejném přítoku, hybnosti, dně a časových krocích se obě sítě liší u 13 z 61 odjezdů.** Od 57,6 do 58,8 s projede nízký vůz na síti 25 cm a na síti 12,5 cm zastaví. Rozdíl tedy vzniká i při výpočtu proudění za hrází. Z výsledku nelze určit, která síť je blíže skutečnosti.

[Odjezdy](../../Tests/Reference/WaveSummary.csv) · [Hloubky pod koly](../../Tests/Reference/WavePeaks.csv) · [Měrka](../../Tests/Reference/WaveGauge.csv) · [Bilance](../../Tests/Reference/WaveBalance.csv) · [Předchozí pokus se stejným dnem](E04-dno-udoli.md)

## Co vyzkoušet na mobilu

V **Porovnat sítě → Údolí → Objížďka → Šíření vlny** nech zapnutý **Stejný krok**. Odkaz s koncovkou `#vlna` otevře pokus přímo. Telefon zobrazuje předem vypočítané jízdy. Pravidla živé hry zůstávají stejná.

1. Klepni na **57,6 s**. Maximum za celou jízdu je 19,978 cm na síti 25 cm a 20,758 cm na síti 12,5 cm. Limit nízkého vozu je 20 cm včetně. Rozhoduje nezaokrouhlená hloubka.
2. Přepni na **Vlastní krok**. Maximum na síti 25 cm se změní na 19,967 cm. Výsledek jízdy zůstane stejný. Na jemné síti se mezi režimy nic nemění.
3. Rozbal **Průběh vlny na objížďce**. V řádku **Zpět pod 20 cm** klepni postupně na oba časy. Posuvník měrky je nezávislý na odjezdu vozu.

## Srovnání jízd

Ve všech řádcích má dno za hrází rozlišení 25 cm. Pod každým kolem se měří voda nad mostovkou na ploše 25 × 25 cm. Sloupec neshod porovnává řádek s prvním během.

| Výpočet vody | Průrva | Časové kroky | První úspěšný odjezd | Neshody |
|---|---|---|---:|---:|
| 25 cm, celé Údolí | vlastní | vlastní | 57,6 s | 0 |
| 12,5 cm, celé Údolí | vlastní | vlastní | 59,8 s | 22 |
| 25 cm, výřez (`coarse`) | záznam 25 cm | vlastní v mezích záznamu | 57,6 s | 0 |
| 25 cm, výřez (`matched`) | záznam 25 cm | podle jemné sítě | 57,6 s | 0 |
| 12,5 cm, výřez (`fine`) | záznam 25 cm | vlastní v mezích záznamu | 58,9 s | 13 |

Předchozí běh na jemné síti s převzatým dnem se v tabulkách jmenuje `parent`. Při přechodu na společný záznam zmizelo devět neshod od 58,9 do 59,7 s. Žádné nové nepřibyly. Přehrání záznamu odstranilo i zpětnou vazbu z údolí na průrvu a na jemné síti změnilo dělení času. Těchto devět změn proto nelze připsat výhradně protržení hráze.

Každý ze tří nových běhů zahrnuje 61 odjezdů po 0,1 s od 54,0 do 60,0 s. Měřicí vůz jede 48 m rychlostí 4 m/s i po dosažení limitu. [Odečet](../../Tests/Reference/Bypass.h) používá pro každé kolo stejnou polohu a čas, 4 801 vzorků včetně obou konců jízdy. Vyhodnocení po 1, 2 i 4 cm ujeté dráhy dává stejných 13 neshod.

**Ve všech 13 případech rozhoduje pravé přední kolo.** Ve všech třech přehráních dosáhne maxima po 14,05 m jízdy. Zkrácení kroku na síti 25 cm zde zvýší maxima o 0,030 až 0,106 mm. Zjemnění sítě při stejných krocích je zvýší o 7,806 až 8,057 mm. Režim **Stejný okamžik** používá pro návaznost na předchozí pokus původní čas maxima v jedné jemné buňce. Tento odečet se může lišit od maxima celé jízdy.

## Co se děje u mostu

Měrka pokrývá čtverec od x = 101,00 do 101,25 m a od y = 23,25 do 23,50 m v pravé stopě. Od průměrné hloubky odečítáme 0,65 m k mostovce a záporný výsledek nahrazujeme nulou. Tabulka uvádí první vzorky po 0,1 s od začátku průrvy.

| Síť se společným krokováním | Dosažení 20 cm | Maximum | Čas maxima | Pokles pod 20 cm |
|---|---:|---:|---:|---:|
| 25 cm | 19,6 s | 66,344 cm | 27,9 s | 61,1 s |
| 12,5 cm | 19,7 s | 65,634 cm | 28,3 s | 62,4 s |

Při příchodu vlny se měrky liší o jednu desetinu sekundy. Při ústupu vlny klesne voda na jemné síti pod limit o 1,3 s později. Stejný rozdíl vychází u prvního úspěšného odjezdu. Měrka sleduje jediné místo, o jízdě rozhodují všechna čtyři kola po celé trase.

## Jak ohlídat stejný vstup

- [WaveRuns](../../Tests/Reference/WaveRuns.cpp) nejprve spustí průrvu v celém Údolí na síti 25 cm. V řezu x = 36 m uloží za 72 s celkem 9 572 intervalů a 450 062 záznamů aktivních částí průrvy. Výpust je zavřená. [Řešič](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Flow.cpp) vydá hodnoty až po přijetí kroku. Kolmý tok hybnosti zahrnuje tlak a korekci výšky dna na přijímající straně.
- [Přehrávání](../../Tests/Reference/WaveReplay.h) začíná se suchým výřezem o velikosti 92 × 64 m. Každý čtverec původního dna na jemné síti pokryjí čtyři buňky stejné výšky. Každou část průrvy širokou 25 cm nahradí dvě poloviční hrany se stejnými toky na metr šířky. Na ostatních hranách západní hranice se voda odráží od stěny. Východní hranice zůstává otevřená.
- Při přehrávání lze časový interval rozdělit podle podmínky stability CFL. Žádný krok nesmí překročit změnu přítoku. Hrubší síť s vlastním krokem provedla 9 651 kroků. Společný rozvrh má 26 589 kroků a koncové časy se na obou sítích přesně shodují.
- Do každého výřezu přiteklo 1 870,284676 m³. Integrály obou složek toku hybnosti při jednotkové hustotě jsou 8 944,351894 a 167,011749 m⁴/s. Součet absolutních chyb po jednotlivých hranách a intervalech je pod 5 × 10⁻¹⁰ m³ a 2 × 10⁻⁹ m⁴/s pro každou složku. Rozdíl mezi přítokem a součtem zásoby a odtoku při kontrolách po 0,1 s nepřekročil 2 × 10⁻¹⁰ m³.
- Kontrola výřezu na 25 cm proti původnímu celému Údolí porovnala všech 1 171 444 hloubek pod koly. Největší rozdíl byl 3,51 × 10⁻¹⁴ m. Kontrola odtoku a všech maxim probíhá i při samostatném přepočtu bez starších podrobných záznamů.

## Jak výsledek zopakovat

Po rozbalení balíčku spusť z kořene projektu [kontrolu měření](../../Tests/Reference/CompareWave.py) v Pythonu 3. Volitelný parametr `--control` přidává porovnání všech odečtů proti celému Údolí.

```sh
python3 Tests/Reference/CompareWave.py Mereni/vlna --out build/report --check --control Mereni/objizdka/wheels-250.csv
```

Soubory `steps.csv` a `faces.csv` obsahují časové intervaly a toky na metr šířky. V každé ze tří složek je rozvrh kroků v `clock.csv`, bilance a hloubka od dna v `wave.csv` a hloubky nad mostovkou v `wheels.csv`. V souhrnu `WaveSummary.csv` označuje první část názvu dvojice sloupec A a druhá sloupec B.

Úplný přepočet v C++17 vyžaduje CMake a Python 3. Trvá několik minut. Nová měření vzniknou v `build/core/wave`.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target WaveTests
ctest --test-dir build/core -C Release -R FluidJenda.Wave --output-on-failure
cmake --build build/core --config Release --target CheckWave
```

## Další krok

Změřit při společném krokování průtok, zásobu vody mezi řezy a čas poklesu hladiny na několika místech mezi hrází a objížďkou. Cílem je určit první úsek, kde se začne lišit ústup vlny, a zjistit, zda se rozdíl projevuje v celém řezu nebo jen u pravé stopy.
