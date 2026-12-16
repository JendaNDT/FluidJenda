# E05 · Pět sekund nad dnem

[Zpomalené video](https://github.com/JendaNDT/FluidJenda/releases/download/v36/Vydrz.mp4) · [Přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v36/Vydrz.html) · [Souhrn měření](vydrz/summary.csv) · [Opakování pokusu](../../Lab/Hold/README.md)

**Pět sekund čekání zmenšilo rozdíl sil o 27 až 32 %. V obou nastaveních zůstalo přes 4,5 N.** Bloky držené ve stejné výšce se po uvolnění vydaly opačnými směry. Když jsme blok do mezery spustili, zvedl se. Když jsme ho do ní zvedli, klesl.

## Co jsme změnili

Z [v35](Mezera-v35.md) jsme zopakovali oba příjezdy do mezery 17,5 mm. V jednom případě blok přijel z 20 mm, ve druhém z 15 mm. Každý běh začal od původního naplnění nádrže. Čas nula označuje dokončení posledního přesunu. Místo 0,45 s jsme blok drželi celých 5 s a pak mu na 2 s umožnili volný svislý pohyb. Při uvolnění jsme zachovali polohy i rychlosti všech částic.

Uzavřený blok o hmotnosti 2,356 kg má rozměry 150 × 150 × 90 mm. Při úplném ponoření čekáme v klidné vodě vztlak 19,865 N. Tíha je 23,112 N. Kontaktní odstup středu částice od bloku je 4,8 nebo 3,8 mm, od podlahy vždy 4,8 mm. Rozteč je 10 mm. V každém běhu je 10 449 částic vody po 1 ml.

## Rozdíl sil při stejné výšce

Od síly vody po spuštění odečítáme sílu po zvednutí. Hodnoty jsou průměry za posledních 0,2 s před uvedeným časem. Sílu měříme na celém bloku. Tíhu do ní nezapočítáváme.

| Doba držení | Odstup 4,8 mm | Odstup 3,8 mm |
|---|---:|---:|
| 0,45 s (v35) | 6,20 N | 6,77 N |
| 1 s | 5,35 N | 5,89 N |
| 2 s | 4,92 N | 5,33 N |
| 3 s | 4,88 N | 5,18 N |
| 4 s | 4,67 N | 4,87 N |
| **5 s** | **4,55 N** | **4,59 N** |

Rozdíl se zmenšil o 26,7 % a 32,3 %. Při použití celé poslední sekundy místo 0,2 s vychází 4,59 a 4,80 N. Závěr o přetrvávání rozdílu tedy platí i při delším průměrování.

## Jak rychle se ještě pohybovala voda

Sledujeme kvadratický průměr rychlostí částic pod celým půdorysem bloku. Pohyb různými směry se tak při vyhodnocení nevyruší. Každý odkaz vede na úplný záznam běhu.

| Příjezd a odstup | Rychlost v 0,45 s | Rychlost v 5 s | Síla vody v 5 s | Po odečtení tíhy |
|---|---:|---:|---:|---:|
| [Shora, 4,8 mm](vydrz/down-48.csv) | 13,21 mm/s | 0,48 mm/s | 27,12 N | +4,00 N |
| [Zdola, 4,8 mm](vydrz/up-48.csv) | 13,62 mm/s | 0,59 mm/s | 22,57 N | −0,54 N |
| [Shora, 3,8 mm](vydrz/down-38.csv) | 9,21 mm/s | 0,25 mm/s | 25,96 N | +2,85 N |
| [Zdola, 3,8 mm](vydrz/up-38.csv) | 12,74 mm/s | 3,51 mm/s | 21,38 N | −1,73 N |

Při odstupu 4,8 mm klesla rychlost v obou směrech o více než 95 %, zatímco z původního rozdílu sil zbývalo 73 %. Při 3,8 mm po příjezdu zdola se voda dosud pohybovala. Tato měření neprokazují úplné ustálení.

Z rozdílu sil po pěti sekundách připadá na korekce kontaktu 3,42 a 2,91 N, na korekce hustoty 1,12 a 1,68 N. Při rozdělení podle polohy připadá na spodní stranu 3,64 a 4,04 N. Horní strana přispívá k rozdílu slabším tlakem shora. Oba rozklady popisují tentýž impuls a nesčítají se mezi sebou.

## Rozložení částic a uvolnění

V posledních 0,2 s držení po spuštění bylo při odstupu 4,8 mm pod blokem 420 částic. Z toho bylo 227 na hranici kontaktního odstupu od bloku a 192 u podlahy. Po zvednutí zůstalo pod blokem průměrně 406 částic a z nich přibližně 399 na kontaktních hranicích. Při odstupu 3,8 mm byly odpovídající počty pod blokem 432 a 428,25. Jde o časové průměry počtů středů. Samotná poloha na hranici ještě neznamená, že daná částice přenáší sílu.

Konečné mezery po dvou sekundách volného pohybu

| Odstup | Mezera po příjezdu shora | Mezera po příjezdu zdola | Rozdíl poloh |
|---|---:|---:|---:|
| 4,8 mm | 18,469 mm | 17,444 mm | 1,025 mm |
| 3,8 mm | 17,843 mm | 17,328 mm | 0,515 mm |

Za poslední sekundu volného pohybu byla průměrná síla vody ve všech čtyřech bězích přibližně 23,11 N, tedy blízko tíhy. To je asi o 3,25 N více než klidový vztlak. Konečné polohy se liší a dvousekundové pozorování po uvolnění neprokazuje trvalou rovnováhu.

## Kontroly a další krok

Všechny čtyři běhy proběhly v samostatném jádře mimo Unreal Engine. Výchozí nastavení fyziky se nezměnilo. Výpočet použil krok 1/480 s bez opakování. U každého kroku se kontroluje odstup středů od uzavřeného bloku. Archiv zahrnuje 2 728 vzorků při 60 Hz. V každém z nich souhlasí celkový objem vody i rozklad sil. V překrývajících se 1 156 vzorcích souhlasí všechny původní sloupce se záznamy v35 v toleranci 0,000001 v jednotkách daného sloupce. Po uvolnění souhlasí rychlost s integrací výsledné síly.

**Další pokus** má pro každý směr převzít stav těsně před uvolněním a vytvořit jeho kopii se stejnými polohami částic a nulovými rychlostmi vody. V obou větvích dál držet blok na místě a porovnat první impulsy, následný vývoj sil a počty částic v mezeře. Jde o cílený zásah do hybnosti pro diagnostiku. Pokud rozdíl mezi směry přetrvá i v kopiích, samotné zbytkové rychlosti ho nevysvětlují.
