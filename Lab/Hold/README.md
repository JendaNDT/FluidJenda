# E05 · Pět sekund nad dnem

[Výsledky a omezení](../../docs/protokoly/Vydrz-v36.md) · [Souhrn všech čtyř běhů](../../docs/protokoly/vydrz/summary.csv) · [Původní pokus v35](../Gap/README.md)

## Kontrola uložených dat

V kořeni repozitáře s Pythonem 3.10+, CMake 3.20+ a překladačem C++17 spusť

```sh
python3 Lab/Hold/series.py --audit
python3 Tools/verify.py
```

První příkaz potřebuje jen Python. Zkontroluje 2 728 vzorků, přepočítá souhrn a porovná původní sloupce se záznamy v35 včetně celé zastávky 0,45 s. Tolerance je 0,000001 v jednotkách daného sloupce. Pro porovnání jsou potřeba i soubory `docs/protokoly/mezera/gap-48.csv` a `gap-38.csv`.

Druhý příkaz spustí i testy C++. Test `Hold.Layer` kontroluje radiální a svislou rychlost, rozdělení částic mezi vrstvy a oba kontaktní prahy. `Hold.Fresh` spouští krátký začátek všech čtyř běhů a kontroluje odmítnutí příliš dlouhého záznamu. `Hold.Archive` přepočítá archiv včetně integrace rychlosti po uvolnění. Celou simulaci opakuje až následující postup.

## Nový výpočet a přehrávač

```sh
python3 Lab/Hold/series.py
python3 Lab/Hold/web.py
python3 Lab/Hold/check_web.py
python3 Lab/Hold/movie.py
```

První příkaz sestaví GapProbe a počítá vždy dva běhy souběžně. Výstupy najdeš v `build/hold/series`. Přepínač `--check` jen zkontroluje místní CSV a přepočítá souhrn. Pro HTML potřebuješ i binární řezy vytvořené během simulace. Kontrola přehrávače vyžaduje Playwright pro Python a Chromium jako `chromium`. Výroba videa navíc vyžaduje FFmpeg s libx264. Výsledné soubory najdeš v `build/hold`.

Příklady jednotlivých běhů po sestavení

```sh
build/core/GapProbe build/hold/series/down-48.csv 48 down
build/core/GapProbe build/hold/series/up-38.csv 38 up
```

Na Windows může být program v `build/core/Release` s příponou .exe. Číslo 48 nebo 38 určuje kontaktní poloměr ve setinách rozteče. Směr `down` znamená poslední přesun z 20 na 17,5 mm, `up` z 15 na 17,5 mm. Bez směru zůstává k dispozici původní program v35. Volitelný poslední parametr po směru je číslo koncového snímku.

## Časová osa

Vstupní CSV používají čas od začátku pokusu, vzorkování 60 Hz. Přehrávač a souhrn používají čas od příjezdu do mezery. Čísla snímků začínají nulou.

| Událost | Čas od příjezdu | down | up |
|---|---:|---:|---:|
| Příjezd | 0 s | 153 | 369 |
| Poslední shodný vzorek s v35 | 0,45 s | 180 | 396 |
| Konec držení, rychlost bloku 0 | 5 s | 453 | 669 |
| Konec volného pohybu | 7 s | 573 | 789 |

Při uvolnění zachováme stav všech částic. Od dalšího kroku se počítá svislý pohyb bloku. Pro každý směr ukládáme 421 řezů šířky 10 mm středem nádrže. Každý bod má souřadnice x a z po 0,1 mm, zapsané jako dvojice 16bitových čísel v pořadí od nejnižšího bajtu. Hodnota 65535 v poli x ukončuje řez. Počty a síly vždy zahrnují celou sledovanou oblast.

## Nové sloupce

- `layer_mm_s` a `vertical_mm_s` jsou kvadratické průměry velikosti rychlosti a její svislé složky pod celým půdorysem bloku. `outward_mm_s` je aritmetický průměr vodorovné rychlosti ve směru od středu. Záporná hodnota znamená pohyb dovnitř. Na středové ose je příspěvek nulový.
- `lower_ml` a `upper_ml` dělí vodu pod blokem v polovině aktuální mezery. Jejich součet musí odpovídat `below_ml`. Jedna částice představuje 1 ml.
- `on_block_ml` a `on_floor_ml` počítají středy částic na hranici kontaktního odstupu s tolerancí 0,000001 mm. Odstup od podlahy je 4,8 mm v obou nastaveních. Při vzdálenosti na hranici nemusí být přenášen žádný impuls.
- V souhrnu `time_s` označuje konec okna `window_s`. Mezera a rychlost bloku jsou koncové hodnoty. `change_mm` je změna mezery za okno. Ostatní měření jsou průměry za posledních 0,2 s během držení a za poslední 1 s po uvolnění. Přehrávač používá pro síly a rychlosti vody stále klouzavých 0,2 s. Ostatní sloupce popisuje [v35](../Gap/README.md).
