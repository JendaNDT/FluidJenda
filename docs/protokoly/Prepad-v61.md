# v61 · Proud přes hranu, vzduch a pěna

[Offline přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v61/Prepad.html) · [Video](https://github.com/JendaNDT/FluidJenda/releases/download/v61/Prepad.mp4) · [Blender](https://github.com/JendaNDT/FluidJenda/releases/download/v61/Prepad.blend) · [Data](https://github.com/JendaNDT/FluidJenda/releases/download/v61/Prepad-data.zip) · [Reprodukce](../../Lab/Spillway/README.md)

**Všechny tři pokusy převedly 90 ml z horní nádrže do tůně.** První dopad a rozsah pěny se při zjemnění prostoru změnily. Jde o výpočet vody doplněný empirickým modelem vzhledu. Množství vzduchu a pěny zatím nemá kalibraci podle skutečného přepadu.

## Scéna a bilance

Horní zásobník 12 × 12 cm má na počátku 720 ml vody. Po dobu 1,5 s předepisuje [laboratoř](../../Lab/Spillway/Fixture.h) průtok 60 ml/s při vodorovné rychlosti 0,61 m/s. Vodu odebírá u výtokové hrany po celých částicích. Tůň 90 × 30 cm má počáteční hloubku 30 cm, objem 81 l a vodorovný proud 0,11 m/s. Jde o malou nádrž se základním proudem a modálními vlnami. Rychlost na výtoku i přísun jsou vstupy pokusu. Proudění uvnitř zásobníku, zákon přepadu podle výšky hladiny a turbulentní recirkulaci v tůni zde nepočítáme.

[StepSpillway](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Region.cpp) nejprve odebere vodu pomocí SurfaceExchange.Take. Částice zdědí vodorovnou rychlost. Za letu působí gravitace, částicové vazby, povrchové napětí 0,072 N/m a dynamická viskozita 0,001 Pa·s. Při kontaktu se zvlněnou hladinou se přes [LandWaves z v58](Dopad-v58.md) jednou zaúčtuje objem, vodorovný impulz a buzení vln. Změny obou nádrží a číslování se potvrdí až po platném kroku. Při chybě zůstávají obě původní oblasti.

Na každém kroku se odečte od součtu zásobníku, fyzických částic ve vzduchu a tůně původních 81,72 l. Mez interní kontroly je 10⁻¹¹ m³. Po 60 s má zásobník 630 ml, tůň 81,09 l a letící částice 0 ml. V interaktivním záznamu je uvedena změna objemu tůně. V 1,00 s je při základním kroku z 90 ml ještě 30 ml připraveno k výtoku, 13 ml letí a 47 ml již dopadlo.

| Měření | Základ | Jemnější prostor | Poloviční krok |
|---|---:|---:|---:|
| Rozteč částic | 10 mm | 5 mm | 10 mm |
| Mřížka tůně | 30 × 10 | 60 × 20 | 30 × 10 |
| Počet módů v osách | 24 × 8 | 48 × 16 | 24 × 8 |
| Frekvence | 1 200 Hz | 1 200 Hz | 2 400 Hz |
| Dopady | 90 | 720 | 90 |
| První dopad | 0,23667 s | 0,24833 s | 0,23667 s |
| Poslední dopad | 1,71333 s | 1,71333 s | 1,71333 s |
| Největší odchylka zásoby | 1,55 × 10⁻⁹ ml | 4,10 × 10⁻⁹ ml | 1,55 × 10⁻⁹ ml |
| Největší plocha pěny | 55,43 cm² | 48,94 cm² | 55,42 cm² |
| Nejvíce vzorků vzduchu | 76 | 612 | 76 |
| Kumulativní přebytek při nasycení | 212,24 cm² | 230,09 cm² | 212,37 cm² |

Odchylky jsou zaokrouhlené nahoru. Při jemnějším rozlišení se mění i vstřikování z jedné částice 60× za sekundu na čtyři 120× za sekundu. Za sousedy považujeme středy vzdálené nejvýše 1,55 rozteče. V 1 s tvoří 13 hrubších částic 10 skupin, největší má 4 členy. Ze 112 jemnějších vznikne 13 skupin, největší má 64 členů. Jde o měřítko souvislosti závislé na rozteči. Jemnější běh posunul první dopad o 11,67 ms a snížil maximální plochu pěny o 11,7 %. Půlení kroku změnilo toto maximum o méně než 0,02 %. Před použitím modelu pro kvantitativní předpověď je potřeba oddělit vliv rozteče, tvaru vstřiku a nasycení pěny a provést fyzické měření.

## Jak vznikají efekty

- [Aeration](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Aeration.cpp) vyhodnocuje energii dopadu, rychlost vůči místnímu proudu, rozdíl rychlostí mezi sousedy a okamžitý průtok dopadající dávky. Zdroj má polohu, ID, začátek a trvání. Pro spuštění platí vyšší práh než pro udržení. Pro samostatný smyk a průběžný přepad může hostitel dodat FoamInput. Automatické buzení v této scéně probíhá při fyzických dopadech.
- Plocha pěny v m² se posouvá podle rychlosti dárce jen přes společné otevřené hrany mokrých buněk. Na suchu zaniká. Při překročení limitu přenosu přes jednu buňku se krok odmítne. Pokrytí je nejvýše jedna, přebytek se eviduje. Útlum používá násobek 2 umocněný na záporný poměr kroku k poločasu. Pro ukázku je poločas 1,6 s. Nastavení může autor volit podle kapaliny.
- Vzorek vzduchu nese objem zastoupeného vzduchu, poloměr, hloubku a rychlost výstupu vůči proudu. Při dosažení hladiny může vytvořit pěnu. Z místní koncentrace vychází zákal a zesvětlení. Vzduch nepřidává kapalinu, nemění hustotu ani vztlak. Až 65 536 vzorků v jedné oblasti, vypuštěný a vyřazený vzduch se eviduje zvlášť.
- [Whitewater](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Whitewater.cpp) čte pouze potvrzené události. Krátké balistické stopy tříště nemají hmotnost ani zpětný impulz. Při nedostatku míst se nejprve vynechá tříšť, potom se rovnoměrně vybere podmnožina vzorků vzduchu. Skutečné kapky zůstávají ve fyzice.
- Volitelný blok 7 v souboru FJRG verze 2 uchovává nastavení, přívod, pole pěny, zdroje, vzduch a bilanci. Starší oblasti bez bloku lze stále načíst. RestoreSpillway ověří oba soubory včetně mapy, hodin a vazby na dárce, než nahradí dvojici nádrží. Po načtení se krátké stopy tříště znovu vytvářejí z dalších událostí. Budoucí průtok dál předepisuje hostitel.

## Přejímka

| Zkouška | Výsledek |
|---|---|
| 60 s klidu | Nula pěny, vzduchu i zákalu |
| Posun za 5 s při 0,2 m/s | Těžiště se posunulo o 1 m při šířce buňky 2 cm |
| Dva poločasy v oleji | Z původní pěny zůstalo 25 % |
| Výstup z 0,3 m při 0,1 m/s | Hladiny dosaženo v kroku 300 při 100 Hz |
| Překážky, vyschnutí, nasycení a 100 změn rozlišení | Bez průchodu přes uzavřenou hranu, zachovaná bilance pěny a počet vzorků při změně sítě |
| T14 a B1 | Běh bez prezentace a odběr při 60 a 120 FPS mají shodné koncové soubory při stejném fyzikálním kroku. Běh bez prezentace používá kontrolní režim 30 FPS. Objem kontrolován i po 60 s |
| Obnova po 0,8 s | Shodné konečné soubory po dalších 3 000 krocích. Odmítnutí smíšených časů a porušeného souboru. Původních šest souborů z v60 načteno a přehráno |
| Blender 4.3.2 | Kontrola 8 snímků z uložené animace proti souřadnicím v CSV. Největší odchylka složky polohy pod 0,001 mm |

[11 testů v61](../../Tests/Core/AerationTests.cpp) rozšiřuje 197 testů v60 na 208. [Kontrola Windows a Linuxu](https://github.com/JendaNDT/FluidJenda/actions/runs/50380918108). Automatizace také porovnává časové řady a předává šest souborů přepadu z Windows Linuxu. Testy paměti samostatného jádra používají AddressSanitizer a UndefinedBehaviorSanitizer.

Běhy na sdíleném Linuxu x86-64 s GCC 14.2 v režimu Release trvaly přibližně 1,13 s, 8,04 s a 2,70 s včetně exportu. Scéna a měření jsou určeny ke kontrole fyziky. Oba pohledy v Blenderu zobrazují základní rozteč, skutečné souřadnice částic, střední hladinu a pěnu jako plochy buněk. Záběry neověřují fotorealismus ani výkon hry. [Adaptér UE5 a postup](../Start-UE5-v61.md) čekají na sestavení, materiál, Niagara System, měření GPU a zkoušku zabalené hry.
