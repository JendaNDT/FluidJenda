# E05 · Co změní zastavení vody?

[Zpomalené video](https://github.com/JendaNDT/FluidJenda/releases/download/v37/Restart.mp4) · [Přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v37/Restart.html) · [Souhrn měření](restart/summary.csv) · [Opakování pokusu](../../Lab/Restart/README.md)

**Rozdíl mezi příjezdy shora a zdola přetrval i po vynulování všech rychlostí.** V první sekundě se průměrný rozdíl změnil o méně než 0,01 N při obou kontaktních odstupech. Samotné rychlosti, které ve vodě zůstaly po příjezdu bloku, tedy v těchto pokusech nevysvětlují rozdíl přes 4 N.

## Jak jsme oddělili rychlost od polohy

Zopakovali jsme čtyři příjezdy z [v36](Vydrz-v36.md). Po pěti sekundách držení v mezeře 17,5 mm jsme uložili všechny tři souřadnice a všechny tři složky rychlosti každé z 10 449 částic. Z každého stavu jsme spustili dvě kopie.

- **Původní rychlosti** zachovávají všechny polohy i rychlosti.
- **Vynulované rychlosti** mají přesně stejné polohy a pořadí částic. Pouze na začátku měření nastavíme rychlosti na nulu.

Blok zůstává další sekundu pevně na místě. Gravitace i ostatní síly působí dál, takže voda se znovu rozbíhá už v prvním kroku. Čas nula označuje okamžik zásahu. Zastavení je diagnostická změna hybnosti a energie. Výchozí fyzika pluginu se nemění.

## První krok trval 2,083 ms

Svislá síla vody na celý blok je kladná směrem vzhůru. Tíha bloku v ní není zahrnuta. Změnu počítáme jako vynulované minus původní rychlosti.

| Příjezd a kontaktní odstup | Původní | Vynulované | Změna |
|---|---:|---:|---:|
| [Shora, 4,8 mm](restart/down-48.csv) | 27,09395 N | 27,09520 N | +0,00125 N |
| [Zdola, 4,8 mm](restart/up-48.csv) | 22,59108 N | 22,59124 N | +0,00016 N |
| [Shora, 3,8 mm](restart/down-38.csv) | 25,97358 N | 25,97263 N | −0,00095 N |
| [Zdola, 3,8 mm](restart/up-38.csv) | 21,41336 N | 21,41217 N | −0,00119 N |

Při odstupu 3,8 mm a příjezdu zdola se v prvním kroku rychlost vody pod blokem změnila z 1,689 na 0,150 mm/s mezi oběma kopiemi. Jde o kvadratický průměr velikosti rychlostí v mezeře. Zásah měl měřitelný vliv na pohyb vody, zatímco síla se změnila jen o 0,00119 N.

## Co zůstalo po celou sekundu

V tabulce je síla po příjezdu shora minus síla po příjezdu zdola při totožném odstupu a stejném zacházení s rychlostmi. Počítáme z nezaokrouhlených hodnot.

| Odstup | Období | Původní | Vynulované |
|---|---|---:|---:|
| 4,8 mm | První krok | 4,50287 N | 4,50396 N |
| 4,8 mm | Posledních 0,2 s | 4,28089 N | 4,28665 N |
| **4,8 mm** | **Celá sekunda** | **4,38895 N** | **4,39713 N** |
| 3,8 mm | První krok | 4,56022 N | 4,56046 N |
| 3,8 mm | Posledních 0,2 s | 4,56143 N | 4,57770 N |
| **3,8 mm** | **Celá sekunda** | **4,56306 N** | **4,56942 N** |

Při nulových počátečních rychlostech připadá z celosekundového rozdílu na kontaktní korekce 3,277 a 2,905 N, na korekce hustoty 1,120 a 1,664 N. Jde o dvě části téhož výpočtu. Jejich velikost neříká, která operace chybu způsobuje.

## Kontroly a omezení

- Všech 2 248 původních vzorků do zásahu včetně se shodovalo se sloupci v36. V obou kopiích byla před prvním krokem shodná poloha každé částice. Při načtení stavu se znovu vytvořily pracovní struktury výpočtu.
- V prvním kroku kontrolní kopie souhlasily čtyři sledované impulsy s pokračováním původní simulace v toleranci odpovídající 0,0000001 N. V každém z 3 840 nových kroků jsme ověřili odstup od bloku a zachování 10 449 ml vody.
- Výpočet proběhl na CPU mimo Unreal Engine pro jedinou mezeru, rozteč 10 mm a dva kontaktní odstupy. Kontrolní stav i kopie měly pevný blok a stejnou geometrii. Mezi příjezdy se liší prostorové rozložení vody v celé nádrži.

**Další pokus** má na stejných uložených polohách s nulovými rychlostmi změnit jen dosah vzájemného odpuzování z 9 na 8 mm. Porovnat první krok, reakci spodní stěny a nejmenší rozestup částic. [V32](Odpuzovani-v32.md) při jiné rozteči ukázala citlivost na tento parametr i riziko shlukování. Proto má smysl sledovat současně sílu a rozestupy, než rozhodneme o změně výchozího nastavení.
