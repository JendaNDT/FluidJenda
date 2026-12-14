# E04 · Brod B na síti 12,5 cm

**Výřez 60 × 32 m zachoval časy průjezdnosti.** U nízkého vozu se při zjemnění z 25 na 12,5 cm zkrátí čekání na otevření o 0,5 s. U vysokého se naopak prodlouží o 0,2 s. Pro vývoj zatím ponecháváme 50 cm, pro srovnání celého údolí 25 cm. Místní síť 12,5 cm slouží ke kontrole citlivosti výsledku.

[Souhrn měření](../../Tests/Reference/FordSummary.csv) · [Rozdíly mezi dvojicemi sítí](../../Tests/Reference/FordComparison.csv) · [Přítok a hloubky po 0,1 s](../../Tests/Reference/FordTrace.csv) · [Předchozí pokus v celém údolí](E04-site.md)

## Co ukazuje mobilní verze

Pod mapou otevři **Porovnat sítě → Brod · 12,5 cm**. Zvol **Nízký · 20 cm** a **Otevření**. V čase 44,4 s dává každá síť jinou odpověď.

| Buňka | Hloubka v čase 44,4 s | Stav brodu pro nízký vůz |
|---|---:|---|
| 50 cm | 17,3 cm | Zavřeno. Hloubka ještě neklesla pod 17 cm. |
| 25 cm | 15,2 cm | Prodleva. Od poklesu pod mez uplynulo 1,5 s. |
| 12,5 cm | 15,3 cm | Volno. Uplynuly celé 2 s. |

Posuvník mění čas po 0,1 s. U volby **Zavření** ukazuje přerušovaná čára mez pro uzavření. U volby **Otevření** ukazuje spodní mez pro začátek prodlevy. Rozhodnutí vychází z nezaokrouhlených hodnot.

Graf zobrazuje uložený minutový pokus. **Přepočítat 12,5 cm** spustí samostatnou instanci stejného jádra C++ ve WebAssembly. Počítá oba profily, kontroluje bilanci a porovnává hloubku i průjezdnost v každém kroku. Běh lze zastavit tlačítkem, přepnutím na celé údolí nebo zavřením přehledu. Rozehraná scéna zůstává v pauze. Výřez má vlastní pevný přítok a základní terén. Úpravy cesty ani ovládání hráze z rozehrané scény se do něj nepřenášejí.

## Jak jsme oddělili vliv hranic

1. Na celé mapě 128 × 64 m s buňkou 25 cm se výpust otevřela na 20 s. Záznam obsahuje 200 průměrných průtoků po 0,1 s. Ve všech srovnávaných bězích jsme tento přítok předepsali jako vnější zdroj v prvním sloupci za uzavřenou hrází v pásu y = 29 až 35 m. Přibylo 286,427944 m³. Od 20 do 60 s zdroj nepřidával vodu.
2. [Výřez](../../Lab/Channel.cpp) začíná u hráze v x = 36 m a končí otevřeným odtokem v x = 96 m, tedy 31 m za brodem. Boční hranice leží v y = 16 a 48 m. Rozšířená kontrola má 92 × 40 m, původní odtok v x = 128 m a boční hranice v y = 12 a 52 m. Dno se vyhodnocuje ve světových souřadnicích stejnou funkcí jako na celé mapě.
3. Vynechaná klidná nádrž hluboká 2,4 m omezuje na celé mapě délku vnitřního kroku. Výřezy proto při výpočtu meze CFL používají v obou osách dolní mez rychlosti šíření signálu √(9,81 × 2,4) m/s. Rychlejší proudění může krok dále zkrátit.
4. V každém z 601 odečtů včetně počátečního stavu jsme vyžadovali shodu průjezdnosti a časovačů obou profilů, nejvýše 1 mm rozdílu hloubky u B a suché boční hranice výřezů. Hloubka B je maximum podél obou stop kol v x = 64,2 a 65,8 m.

| Buňka | Porovnané oblasti | Největší rozdíl hloubky B | Odlišné stavy nebo prodlevy |
|---|---|---:|---:|
| 25 cm | Výřez a celé údolí | 0,02620 mm | 0 |
| 25 cm | Rozšířený výřez a celé údolí | pod 0,000001 mm | 0 |
| 12,5 cm | Výřez a rozšířený výřez | 0,01050 mm | 0 |

U výřezů jsme v každém odečtu ověřili dvě bilance. Celkový přítok musí odpovídat zásobě vody a odtoku. Stejná rovnost musí platit pro část před x = 65 m s objemem přeneseným přes tento řez. Odchylky byly pod 10⁻¹¹ m³ při toleranci 10⁻⁷ m³. Posunutí odtoku mění zásobu vody ve výpočetní oblasti, proto mezi různě velkými oblastmi srovnáváme hloubku a časy v brodu. Výsledek platí pro tento přítok a prvních 60 s. Při průrvě nebo vzdutí je nutné hranice ověřit znovu.

## Kdy lze projet

Brod se zavírá při dosažení 20 nebo 30 cm. Otevře se po 2 s souvisle pod 17 nebo 27 cm. Dosažení spodní meze během čekání časovač vynuluje.

| Buňka | První 2 cm | Maximum | Zavření 20 cm | Pod 17 cm | Otevření 20 cm | Zavření 30 cm | Pod 27 cm | Otevření 30 cm |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 50 cm | 8,2 s | 66,67 cm | 8,8 s | 44,7 s | 46,7 s | 9,2 s | 38,1 s | 40,1 s |
| 25 cm | 7,7 s | 67,14 cm | 8,3 s | 42,9 s | 44,9 s | 8,7 s | 38,1 s | 40,1 s |
| 12,5 cm | 7,4 s | 67,60 cm | 8,0 s | 42,4 s | 44,4 s | 8,4 s | 38,3 s | 40,3 s |

Při samostatném výpočtu výpusti na 50 cm vyšlo v [první sérii](E04-site.md) otevření v 46,8 s. Tady stejná síť dostává zaznamenaný průtok z 25 cm, proto porovnáváme hodnotu 46,7 s.

V čase 7,7 s přichází čelo vlny. Hloubka B je 2,09 cm na síti 25 cm a 14,58 cm na síti 12,5 cm. Jde o největší okamžitý rozdíl, 124,95 mm. Průměrný absolutní rozdíl za 600 odečtů po začátku činí 7,50 mm.

| Profil | 25 cm povolí průjezd, 12,5 cm jej zakáže | 25 cm zakáže průjezd, 12,5 cm jej povolí |
|---|---:|---:|
| Nízký | 0,3 s | 0,5 s |
| Vysoký | 0,5 s | 0,0 s |

Rozdíly sčítáme přes 600 intervalů podle stavu na jejich začátku. U vysokého vozu tvoří 0,5 s dvě části. Hrubší síť uzavírá o 0,3 s později a otevírá o 0,2 s dříve. Shodné časy otevření na 50 a 25 cm tedy nestačily k potvrzení přesnosti. I nejjemnější testovaná síť zůstává pouze srovnávací.

## Cena zjemnění

| Buňka | Buňky ve výřezu | Vnitřní kroky | Čas na 60 s simulace |
|---|---:|---:|---:|
| 50 cm | 7 680 | 3 333 | 0,63 s |
| 25 cm | 30 720 | 6 344 | 5,18 s |
| 12,5 cm | 122 880 | 12 663 | 42,53 s |

Medián tří běhů na jednom vlákně AMD EPYC 9V74, Debian 13, GCC 14.2, Release. Před měřením jsme na kopii stavu provedli deset kroků po 0,1 s. Čas zahrnuje nastavení přítoku, simulaci i vyhodnocení průjezdnosti. Zápis CSV a dodatečné kontroly bilance probíhají mimo měření. Opakování se ve všech zaznamenaných veličinách kromě času běhu shodovala.

Na 12,5 cm má výřez čtyřikrát více buněk než na 25 cm a výpočet trval 8,2krát déle. Celé údolí by při 12,5 cm mělo 524 288 buněk. Výřez jich potřebuje 23,4 %. Čas celé mapy na 12,5 cm, výkon fyzického telefonu a čas snímku v Unreal Enginu jsme zde neměřili.

## Další pokus

Na síti 12,5 cm přiřadit každé čtveřici buněk výšku dna její původní buňky 25 cm. Porovnat průběh se současným jemným dnem při stejném přítoku, rozlišení a pravidlech časového kroku. Změna ukáže vliv vzorkování terénu na příchod vlny a zbývající půlsekundový rozdíl při otevření brodu. Zbytek rozdílu může souviset i s časovým krokem a numerickým tlumením.

## Jak měření zopakovat bez UE

Z kořene projektu v prostředí Bash s CMake, C++17 a Pythonem 3 spustit následující příkazy.

```sh
set -e
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --target FordRuns
mkdir -p build/ford
build/core/FordRuns build/ford/raw.csv
python3 Tests/Reference/CompareFord.py build/ford/raw.csv --out build/report
```

[Program FordRuns](../../Tests/Reference/FordRuns.cpp) provede 12 běhů. [Kontrolní skript](../../Tests/Reference/CompareFord.py) ověří vzorky, přítok, bilance, opakování i vliv hranic a nezávisle dopočítá časy podle hloubky. V distribučním ZIPu lze poslední příkaz použít i nad souborem `Mereni/brod.csv`.

Web čte `FordTrace.csv` a `FordSummary.csv` z `Tests/Reference`. Po případné aktualizaci tabulek použij [postup sestavení](E02-E04.md#sestavení-ze-zdrojů) a `python3 Lab/check.py --full-ford`. Přepínač přidá k testům ovládání také přepočet celé minuty v Chromiu.
