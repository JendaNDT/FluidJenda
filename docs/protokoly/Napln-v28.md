# Náplň a zaplavení nádoby · v28

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v28/Napln.mp4) · [Interaktivní záznamy](https://github.com/JendaNDT/FluidJenda/releases/download/v28/Napln.html) · [Souhrn 21 pokusů](napln/summary.csv) · [Sestavení a kontrola](../../Lab/Load/README.md)

**Voda uvnitř se může přelévat a měnit pohyb nádoby.** Při puštění z náklonu 45° skončilo za okrajem 60,75 ml původní náplně. Z nádrže se současně dostalo dovnitř 6,75 ml. Samotné porovnání počátečního a konečného objemu by ukázalo jen úbytek 54 ml.

Výpočet zvládne i úplné ponoření okraje. **Přesná hranice zaplavení zatím závisí na rozlišení.** U těžší nádoby s náplní 432 ml skončilo uvnitř při rozteči 15 mm celkem 27 ml okolní vody, při 10 mm pak 615 ml. Zkoušky proběhly v samostatném jádře C++ bez fyzického měření a bez Unreal Enginu.

## Co měříme

Nádoba má stejnou geometrii jako při [zkoušce plování v27](Plovani-v27.md). Zvenku měří 150 × 150 × 90 mm. Otvor má 120 × 120 mm, dutina je hluboká 75 mm a pojme 1 080 ml. Nádrž 360 × 270 mm obsahuje 11,664 l vody s počáteční hloubkou 120 mm. Náplň přidáváme zvlášť. Při rozteči 15 mm představuje částice 3,375 ml, při 10 mm přesně 1 ml.

- Před puštěním necháme náplň 288 kroků po 1/480 s usadit ve svislé nádobě. Pak částice spolu s nádobou nakloníme a pustíme z klidu. Počáteční hladina náplně je tedy rovnoběžná se dnem nádoby. Tím potlačíme rozstřik způsobený samotným rozmístěním částic do pravidelné mřížky.
- Pohyb je omezen na svislý posun a rotaci kolem osy Y vedené těžištěm suchého pláště. Veškerá voda se počítá v jediném prostoru. Pohyb pláště mění tlak a kontakt s vodou. Reakce vody mění svislou i úhlovou rychlost pláště.
- Žlutý kosočtverec ukazuje společné těžiště pláště a částic právě uvnitř dutiny. Bílý kroužek označuje těžiště samotného pláště. Společné těžiště slouží k měření. Přidání hmotnosti vody přímo k plášti by zdvojilo její vliv.
- Zelená částice začínala uvnitř, modrá v nádrži. Barva se při průchodu otvorem nemění. U původní náplně rozlišujeme vodu v dutině, nad otvorem včetně stěn a mimo tento prostor. Voda se může vrátit. Čísla vyjadřují stav v daném okamžiku.
- CSV zachycuje 60 vzorků za sekundu, náhled zobrazuje řez široký 30 mm při 30 snímcích za sekundu. Každý pokus trvá 2 s. Objemy, síly a těžiště vycházejí ze všech částic.

## Jak náplň ovlivní ponor

Plášť 750 g, náklon 12°, těžiště pláště při startu 180 mm nad dnem nádrže, rozteč 15 mm, 480 Hz. Tabulka uvádí průměrnou výšku středu dna nádoby za poslední půlsekundu. Ve všech pěti pokusech zůstala náplň uvnitř.

| Počáteční náplň | Plášť s náplní | Výška dna podle Archimédova zákona | Simulace |
| ---: | ---: | ---: | ---: |
| 0 ml | 750 g | 94,38 mm | 94,56 mm |
| 216 ml | 966 g | 87,00 mm | 87,84 mm |
| 432 ml | 1 182 g | 79,63 mm | 80,28 mm |
| 648 ml | 1 398 g | 72,25 mm | 72,19 mm |
| 864 ml | 1 614 g | 64,87 mm | 66,96 mm |

Pro svislou nádobu v klidu používáme hmotnost pláště s náplní v kilogramech a vytlačený objem `V = m / 1000` v m³. Výška dna je `0,12 + V / (0,36 × 0,27) − V / (0,15 × 0,15)` v metrech. Vztah počítá i se zvednutím hladiny v nádrži. Je použitelný jen dokud se dovnitř nedostává okolní voda a nádobu nepodpírá dno.

Prázdný plášť o hmotnosti 1 182 g dosáhl průměrné výšky dna 80,80 mm. U stejně těžké soustavy s náplní 432 ml se společné těžiště při pohybu posunulo vodorovně až o 1,14 mm. Tato dvě tělesa mají odlišné rozložení hmotnosti i moment setrvačnosti.

## Přelití a návrat vody

Všechny tři pokusy začínají s náplní 864 ml a výškou těžiště suchého pláště 210 mm. Hodnoty jsou v ml a popisují stav po 2 s.

| Počáteční úhel | Původní uvnitř | Nad otvorem | Za okrajem | Z nádrže uvnitř | Uvnitř celkem |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 12° | 864 | 0 | 0 | 0 | 864 |
| 45° | 803,25 | 0 | 60,75 | 6,75 | 810 |
| 55° | 789,75 | 13,5 | 60,75 | 40,5 | 830,25 |

Při puštění z 55° se těžiště soustavy vychýlilo do strany až o 8,33 mm. I když z původní náplně zůstalo v dutině méně než při 45°, přiteklo více okolní vody. Proto byl konečný objem uvnitř větší.

## Kdy se zaplaví těžší nádoba

Plášť o hmotnosti 1 600 g může v klidu před dosažením okraje vytlačit nejvýše 2 025 ml. Při hustotě vody 1 g/ml zbývá na náplň 425 g. Zkouška s 432 ml překračuje tuto ideální mez o 7 g. Při náklonu, rozkmitání a proudění může voda překročit okraj i dříve.

| Náplň | Rozteč | Frekvence | Z nádrže uvnitř po 2 s | Celý okraj pod hladinou nepřetržitě na konci |
| ---: | ---: | ---: | ---: | ---: |
| 0 ml | 15 mm | 480 Hz | 0 ml | 0 s |
| 0 ml | 10 mm | 480 Hz | 27 ml | 0 s |
| 216 ml | 15 mm | 480 Hz | 0 ml | 0 s |
| 432 ml | 15 mm | 480 Hz | 27 ml | 0 s |
| 432 ml | 15 mm | 960 Hz | 33,75 ml | 0 s |
| 432 ml | 10 mm | 480 Hz | 615 ml | 1,78 s |
| 864 ml | 15 mm | 480 Hz | 162 ml | 1,77 s |
| 864 ml | 10 mm | 480 Hz | 217 ml | 1,78 s |

Na obou stranách nádrže se odhaduje výška hladiny z mediánu výšek horních částic v krajních sloupcích plus polovina rozteče. Okraj považujeme za ponořený, když jeho nejvyšší bod leží níže než oba odhady. Nula v posledním sloupci připouští předchozí krátké ponoření. Lokální vlny a mezery mezi částicemi mohou výsledek ovlivnit.

Při hrubé rozteči má stěna tloušťku jediné rozteče. Ani poloviční časový krok neodstranil výrazný rozdíl proti jemnější variantě. Uvedené výsledky neprokazují, která varianta přesně vystihuje skutečné zaplavení.

### Omezení těsně u dna

V nejhlubším ponoru se bez dodatečného omezení výpočet zastavil přibližně po 0,524 s. Mezera pod rohem nádoby byla příliš úzká pro částici. Proto je v těchto pokusech aktivní volitelná opora, která zachovává mezeru jedné rozteče. Vliv opory měříme samostatně. Využila se pouze při 1 600 g, náplni 864 ml a rozteči 10 mm. V poslední půlsekundě působila průměrně 0,72 N, voda celkem 14,99 N a tíha pláště byla 15,70 N. Síla přenesená vodou zahrnuje i působení náplně směrem dolů.

Výpočet ukazuje zaplavení a celý okraj pod hladinou. Přímý kontakt s pevným dnem a trvalé potopení po delším čase zde ověřené nejsou.

## Kontroly a další krok

Ve všech vzorcích všech běhů sedí objem i původ vody. U každého kroku kontrolujeme změny počtu částic přes otvor. Jde o kontrolu diskrétních poloh. Testy dále ověřují těžiště, zachování svislé hybnosti ve volném pádu a oddělení reakce opory od reakce vody.

Nejdřív zopakovat hraniční zkoušku s náplněmi kolem 425 ml a porovnat více roztečí při stejném časovém kroku. Oddělit přítok při dopadu od pomalého zaplavování při postupném přidávání vody. Pro porovnání s realitou změřit ponor, okamžik prvního souvislého přítoku a hmotnost vody v nádobě po dvou sekundách.
