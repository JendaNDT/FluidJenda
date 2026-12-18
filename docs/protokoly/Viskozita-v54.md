# v54 · Viskozita v lokální 3D simulaci

[Offline přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v54/Viskozita.html) · [Tabulky měření](https://github.com/JendaNDT/FluidJenda/releases/download/v54/Viskozita-data.zip) · [Projekt pro UE5](https://github.com/JendaNDT/FluidJenda/releases/download/v54/FluidJenda-UE5-v54.zip) · [První sestavení](../Start-UE5-v54.md)

**Viskozita v54 je volitelná vlastnost částicové simulace.** Při přelévání ze stejné nádoby dopadlo za dvě sekundy do dolní nádrže všech 400 ml vody i oleje. U medu bylo dole 69 ml, na cestě 61 ml a v původní nádobě 270 ml. Jde o výsledky modelu při daném rozlišení. Ověření na fyzickém pokusu teprve přijde.

## Čtyři srovnání

V každém pokusu je 400 ml jedné kapaliny. V přehrávači lze zastavit čas a vypnout viskozitu. Kontrolní běh zachová hustotu a nastaví nulový viskózní přenos. Numerické vyhlazování XSPH je vypnuté v obou případech. Přehrávač ukazuje boční pohled na uložené polohy částic z výpočtu v C++.

| Veličina | Voda | Olej | Med |
|---|---:|---:|---:|
| Hustota v kg/m³ | 1 000 | 900 | 1 420 |
| Dynamická viskozita v Pa·s | 0,001 | 0,065 | 10 |
| Hmotnost náplně v g | 400 | 360 | 568 |
| Dole po 1,5 s přelévání v ml | 165 | 145 | 0 |
| Dole po 2 s přelévání v ml | 400 | 400 | 69 |
| Posun po svahu za 0,4 s v cm | 27,61 | 24,35 | 4,09 |
| Rychlost po zastavení dna po 0,8 s v cm/s | 39,84 | 32,53 | 5,96 |
| Výtok za 0,8 s v ml při rozestupu 10 mm | 273 | 294 | 152 |
| Výtok za 0,8 s v ml při rozestupu 5 mm | 336,625 | 342,125 | 174,5 |

- **Přelévání.** Džbán se čtvercovým dnem 10 × 10 cm a hloubkou 13 cm má předepsaný pohyb. Po 0,1 s se začne otáčet kolem hrany rychlostí 90°/s až na 110°. Přijaté částice jsou níže než 8 cm nad dnem sběrné nádrže.
- **Svah.** Po žlabu o sklonu 20° stéká původně klidná vrstva vysoká 4 cm. Sledujeme posun těžiště podél dna. Bez viskozity se všechny tři náplně posunuly o 27,66 cm.
- **Zastavení.** Kapalina má v okamžiku zastavení dna rychlost 40 cm/s. Sledujeme průměrnou podélnou rychlost. Vypnutá gravitace izoluje přenos hybnosti k podložce. Volný povrch s vlnami při brzdění vyžaduje samostatný test.
- **Výtok.** Dno tlusté 20 mm má kruhový otvor o průměru 50 mm. Měříme objem pod dolní hranou otvoru. Průměrný průtok za první 0,8 s v jemnějším modelu je 420,8 ml/s pro vodu, 427,7 ml/s pro olej a 218,1 ml/s pro med.

**Omezení výtoku.** Po zjemnění z 400 na 3 200 částic a zkrácení kroku z 1/1200 na 1/2400 s se změnil objem vyteklé vody o 63,625 ml. Rozdíl mezi olejem a vodou se zmenšil z 21 na 5,5 ml. Přesný průtok a pořadí těchto dvou kapalin nelze z výsledků spolehlivě určit. Další kontrola má měnit časový krok a rozlišení odděleně a přidat fyzické měření.

## Zapojení do hry

```cpp
#include "FluidJenda/Particles.h"

FluidJenda::ParticleSettings settings;
settings.material = FluidJenda::FluidMaterial::Honey();
settings.physicalViscosity = true;
settings.spacing = .01;
```

Předej konfiguraci do `ParticleLiquid::Reset` nebo `Prepare`. U vlastního materiálu používej `TryCustom` z [v53](Materialy-v53.md). Dostupnost simulace viskozity se teď určuje nastavením oblasti. Dřívější konstantu `FluidMaterial::SimulatesViscosity` nahrazuje volba `ParticleSettings::physicalViscosity` spolu s kladnou hodnotou μ. Kvůli starším scénám je přepínač při vytvoření vypnutý. Při zapnutí se přeskočí XSPH i pro nulovou viskozitu.

V Unreal Enginu zaškrtni v assetu `UFluidJendaMaterial` volbu **Physical Viscosity**. Při inicializaci částic hostitel zavolá `Asset->ConfigureParticles(Settings)` a zkontroluje návratovou hodnotu. Uzlu `GetFluidProperties` zůstaly dosavadní výstupy. Stav popisuje konfiguraci assetu. Údolí používá mřížku mělké vody, kde se tato volba neuplatní. Přiložený kód pro UE zatím čeká na sestavení ve Windows.

## Jak funguje řešič

Pro jednu látku s konstantní dynamickou viskozitou μ a hustotou ρ je kinematická viskozita ν = μ/ρ v m²/s. Po řešení tlaku a kontaktů znovu sestavíme sousedství v konečných polohách. Pro dva stejně těžké vzorky vzdálené r, rozestup d a jednotkový vektor n podél spojnice platí následující přírůstek rychlosti prvního vzorku v dílčím kroku δt.

```text
Δvᵢ = (ν δt / d²) w(r) ((vⱼ − vᵢ) · n) n
Δvⱼ = −Δvᵢ
w(r) = 2 max(0, 1 − (r / (1,8 d))²) / M
M = 2 (1 − 2/1,8²) + (8/3) (1 − 3/1,8²)
```

Normalizace M odpovídá příčnému smyku na pravidelné krychlové mřížce. Síly působí podél spojnice, takže dvojice zachovává hybnost i moment hybnosti. Tuhá rotace nezpůsobí vnitřní tření. U nepravidelně rozmístěných částic a na volném povrchu se přesnost mění.

Vlastní překážka může definovat `ParticleBoundary::ShearAt` s normálou, vzdáleností a rychlostí tuhého tělesa v poloze vzorku. Nejbližší stěna přenáší tečnou složku rozdílu rychlostí s váhou max(0, 3 − 2 vzdálenost/d). Reakce se započítá do impulsu a momentu na stěně. Nádoby OpenVessel, FloatingVessel, HingedVessel a FreeVessel tuto vazbu využívají. U ručně polohované nádoby po každém `Set` zadej pohyb přes `SetMotion`. Samotný obal výpočetní oblasti a překážky bez této metody dovolují tečný skluz.

Počet dílčích kroků roste s ν, délkou kroku, vahami sousedů a s 1/d². Součin ν δt/d² s největším součtem vah smí být nejvýše 0,9. Potřeba více než 256 dílčích kroků vyvolá odmítnutí celého kroku. Čas, poslední reakce a částice zůstanou beze změny. Volající může zkrátit krok. Nadále platí mez pohybu o polovinu rozestupu.

## Ověření a výkon

| Zkouška | Výsledek |
|---|---|
| Počáteční rychlost útlumu smykové vlny o délce 8 cm proti νk² | Relativní chyba 5,04 %, 1,28 % a 0,32 % při rozestupech 10, 5 a 2,5 mm |
| Útlum u pohyblivé desky proti exponenciálnímu řešení jedné vrstvy | Absolutní chyba normalizované amplitudy 0,0192, 0,0094 a 0,0046 pro 10, 20 a 40 kroků |
| Hmotnost ve všech čtyřech scénách | Odchylka nejvýše 10⁻¹² kg v každém kroku |
| Opakování | Tři běhy s totožnými polohami v záznamu i hodnotami v CSV |

Na zdejším CPU s Linuxem a GCC 14.2 v režimu Release trvalo 12 kontrolních běhů dohromady 5,92 s a stejných 12 pokusů s viskozitou 7,91 s. **Navýšení činilo přibližně 34 %.** Jde o součet mediánů tří měření času volání `Step` v každé kombinaci. Časy nezahrnují kreslení ani zápis souborů. Rychlost přímo v UE zbývá změřit.

Olej a med představují příklady newtonovských kapalin při stálé teplotě. Povrchové napětí, smáčivost, mísení, nenewtonovské chování a změny viskozity s teplotou zůstávají otevřené. Zkouška smyku ověřuje konkrétní rychlostní pole uvnitř pravidelného vzorku. Její chybu nelze vztáhnout na celou scénu.

## Reprodukce

Z kořene repozitáře v prostředí s CMake, C++17 a Pythonem 3 spusť následující příkazy.

```sh
cmake -S . -B build/core -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --parallel 2
ctest --test-dir build/core --output-on-failure
build/core/ViscosityRun build/viskozita
build/core/ViscosityRun build/jemne fine
python3 Lab/Viscosity/view.py build/viskozita build/Viskozita.html
```

Pro Visual Studio přidej `--config Release` k sestavení, `-C Release` k testům a spusť `build/core/Release/ViscosityRun.exe`. V konzoli jsou postupně název scény, ID kapaliny, přepínač viskozity, konečná hodnota a čas výpočtu v ms. Výstupní CSV obsahuje 30 snímků za sekundu. Soubor BIN základní sady obsahuje dvojice x a z po 0,1 mm s posunem 2 000 jednotek jako dvě 16bitová čísla v pořadí od nejnižšího bajtu. Jemnější výtok slouží pouze k porovnání v CSV.
