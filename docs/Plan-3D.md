# FluidJenda · Od nádrže k plně prostorové vodě

**Návrh implementace v65–v76 · 19. 12. 2026**

[Audit a výsledky na cílovém PC](protokoly/Audit-jadra-v64.md) · [Původní etapy E01–E13](Implementacni-plan.md) · [Bilance B1–B5](Plan-v58-v64.md) · [Dnešní Údolí](Udoli-3D.md)

[Dva režimy společného jádra](#dva-rezimy) · [Devět návrhů pro hru a film podle etap](#voda-hra-film) · [České rozhraní](#cestina-pluginu)

**[Průhledná nádrž v69](Nadrz-v69.md)** je první interaktivní ukázka. Otevřeš stavidlo, zastavíš čas a řezem uvidíš rychlost v různých hloubkách, tlak, padající proud a vzduch pod ním. Stejná fyzika se pak použije v Údolí. U hráze bude možné sledovat, jak se proud skutečně odděluje od hrany, dopadá a mění průtok po proudu.

**[v68 · Dynamika výstřiku](protokoly/Vystrik-v68.md)** · Oprava přenosu řídké a tenké vody prošla samostatnou kontrolou trajektorie a místa dopadu. Společně s odporem stěn splnilo impuls P7 šest z deseti hlavních kombinací, devět z dvanácti mezilehlých a tři ze šesti krychlových. **D05 je otevřené.** Zbývá omezit příliš širokou stopu oddělené vody bez chyb v dráze těžiště a bilanci hybnosti. Změřit zvlášť první i druhou část nárazu a [rozložení P5 až P8](protokoly/v68-vystrik/let.md). Odlišit polohu sestupu od skutečného kontaktu, ověřit tvar výstřiku proti obrazovému záznamu, zpřesnit poslední buňku zásobníku a opakovat všechny sítě bez změn tolerancí.

**[v68 · Přesné průřezy a dopad kapek](protokoly/Prurezy-v68.md)** · Kvádr má na všech ověřených sítích stejný objem, polohu i rozměry. U řídkých kapek jsme ověřili přenos svislé hybnosti do vodorovné stěny. **D05 zůstává otevřené.** V okně nárazu P7 nevyhověl žádný z deseti hlavních běhů. Vodu nad horní plochou stále odděluje mezera i v době, kdy už měření ukazuje tlak. Další kontrola má porovnat rychlost a průtok před čelem, výšku výstřiku, spodní okraj proudu a místo jeho návratu na horní plochu napříč P5 až P8. Oddělit chybu pohybu proudu od rekonstrukce tlaku na částečně smáčené ploše. Zpřesnit také poslední buňku zásobníku, aby se neměnil počáteční objem. Zachovat zkoušku bez ořezu a bez dopadu kapek.

**[v68 · Kapky a vzduchová mezera](protokoly/Rozstrik-v68.md)** · Po [zjemnění hrany](protokoly/Hrana-v68.md) vyhověl jeden z pěti hrubších běhů. S pokusným přenosem izolovaných kapek a změnou odhadu zatížení vyhovělo všech pět v okně nárazu. **D05 je stále otevřené.** Přetrvává pozdní příchod vody, malý dílčí impuls do 1,20 s a závislost na síti. Na části jemnějších sítí se shoda zhoršila. Zachovat obě metody pro kontrolu. Dále držet přesnou polohu i šířku překážky a počáteční objem při změně dělení. Ověřit spodní okraj proudu, přenos hybnosti kapek při dopadu a zatížení souběžně na P5 až P8.

**[v68 po zkoušce tlaku a času nárazu](protokoly/Naraz-v68.md)**. Na [opravy v65](protokoly/Jadro-v65.md), [mřížku v66](protokoly/Objem-v66.md) a [projekci v67](protokoly/Projekce-v67.md) navazuje [samostatná laboratoř](../Lab/Volume3D/README.md). D04 včetně 60 period, syntetický kanál D05 a D06 prošly. V experimentu MARIN splnily oba impulsy a hladiny meze na sítích 2,78 a 2,5 cm při krocích do 1 a 0,5 ms. Výrazné zatížení P1 se přiblížilo měření o 10 ms. Špičky P7 se zmenšily, zbývá zpoždění na horní ploše, původní okno před dopadem a příliš velký impuls na sítích 5 a 3,33 cm. Před nasazením pokusu do běžných scén ověřit proud přes horní hranu a citlivost na polohu stěny vůči mřížce. Prioritou je čistá voda s volnou hladinou. Fotorealismus vyhodnocujeme zvlášť. Čísla verzí, časové odhady a nové meze jsou návrhy. Za splněnou etapu se počítá až protokol s výsledky.

## 1. Rozsah a volba metody

| Režim | Vlastník vody | Použití |
|---|---|---|
| `Flow2D` | Dnešní `Flow` | Celé povodí, vzdálené oblasti, srovnávací běh a bezpečný start na slabším stroji. |
| `Volume3D` | Nový objemový řešič ve všech aktivních buňkách | Samostatná nádrž, celý menší level nebo celé Údolí s nastavitelným rozlišením včetně pomalého referenčního běhu. Musí fungovat bez `Flow`. |
| `Hybrid` | Mimo vymezenou oblast `Flow`, uvnitř výhradně `Volume3D` | Interaktivní Údolí. Nejprve pevná oblast u výpusti, později brod, most a více oblastí. |
| `ParticleLiquid` | Dosavadní částicový řešič | Laboratorní nádoby, malé dávky a kontrolní experimenty. Přesun do jiného režimu vyžaduje potvrzený převod. |

Cílem `Volume3D` je nestlačitelná voda s rychlostí (u,v,w), tlakem v objemu, nepronikajícími stěnami a více oddělenými vodními intervaly nad stejným XY. První verze předepíše nad hladinou atmosférický tlak. Uzavřené kapsy stlačitelného vzduchu, kavitace, vodní ráz, molekulární detaily, tepelné změny a více skutečných kapalin vyžadují další fyzikální modely. Při nepodporované kombinaci vrátit stav `Unsupported` před změnou světa.

### Volba metody ve v68

[Měření v68](protokoly/Povrch-v68.md) podporuje další práci na MAC/VOF. O použití ve hře rozhodne až ověření tlaku, bilancí a výkonu.

- **První kandidát** je kartézská posunutá mřížka MAC s tlakovou projekcí. Vodu v buňce evidovat podílem objemu VOF. Geometrická rekonstrukce rozhraní po rovinách (PLIC) dovolí účtovat objem přes každou stěnu. Hlavní náklady jsou tlakový systém, geometrie a jemná síť. Návrh využívá [Bridsonovy poznámky k tlaku](https://www.cs.ubc.ca/~rbridson/fluidsimulation/fluids_notes.pdf) a [práci Arrufat a kol. o konzistentním přenosu hmoty a hybnosti](https://arxiv.org/abs/1811.12327). Jde o návrh pro jednu kapalinu s volným povrchem.
- **Srovnání** s existujícím PBF na menších úlohách má stejný objem, průběh otevření a měrky. Porovnat při stejné chybě a stejném rozpočtu. Pokud je příčinou neúspěchu rozmazávání rozhraní nebo ztráta rotace, ověřit na stejné tlakové mřížce omezený prototyp [APIC](https://disneyanimation.com/publications/the-affine-particle-in-cell-method/). APIC vyžaduje vlastní kontrolu doplňování a hmotnosti částic. Při problému v tlakovém řešiči nejdřív řešit jeho konvergenci.
- **Podmínka výběru** — vyloučit varianty porušující bilance, průsak, obnovu nebo rozhodnutí o průjezdu. Ze zbylých volit nejnižší p95 při odpovídající přesnosti. Když nevyhoví žádná, nezapínat nový režim ve hře. [Předchozí pokus s Blender FLIP](protokoly/Makro-v56.md) nemá použitelnou referenční bilanci.
- **Propojení** inspirované [Chentanezem a kol.](https://diglib.eg.org/items/e8fb33da-d8a6-4b58-bc8d-87a65e2a42f4) použije jediný účetní řez mezi prostorovou oblastí a mělkou vodou. Způsob rezervace, návratu a testování níže je návrh pro FluidJendu.

## 2. Rozhraní, souřadnice a data

Cesty v tabulce vycházejí z `Plugins/FluidJenda/Source`. Jména nových souborů jsou pracovní. Přenositelné jádro nadále sestavit přes CMake v C++17 a také přes UBT. Každý nový `.cpp` v jádře zapsat do `CMakeLists.txt`.

| Umístění | Odpovědnost a veřejné typy |
|---|---|
| `FluidJendaCore/Public/FluidJenda/Volume3D.h` | `VolumeConfig`, `VolumeState`, `VolumeBudget`, `StepResult`. Konfigurace obsahuje ID, počátek, rozměry, Δx, materiál, gravitaci, meze paměti i přesnosti a pevný pořádek pro referenci. |
| `FluidJendaCore/Private/Volume/` | `MacGrid.cpp`, `Geometry.cpp`, `Advection.cpp`, `Projection.cpp`, `Boundary.cpp`, `VolumeStep.cpp`. Vlastní rozložení polí, sousedy, operátory a pracovní paměť. |
| `FluidJendaCore/.../DomainWorld` a `Exchange3D` | Registr oblastí, maska vlastníků, koordinace času, rezervace, účtování a společné potvrzení. `Flow` rozšířit o obecné řezy X± a Y±. Nechat původní `StepCoupled` jako kontrolu. |
| `VolumeView.h`, `WorldCodec.cpp` | Neměnný snímek, dávkové dotazy XYZ, čtení všech intervalů podél svislice a bezpečná obnova. Žádné ukazatele na měněný pracovní stav. |
| `FluidJendaRuntime` | `UFluidJendaSubsystem` poskytne registr pro každý UWorld, `UFluidJendaVolumeComponent` nastavení objemu, `UFluidJendaProbeComponent` měrky, `UFluidJendaBodyComponent` tělesa. GameMode bude klientem. |
| `FluidJendaRender` a `Plugins/FluidJenda/Shaders/Private` | Volitelný modul s RenderCore, RHI a RDG. Implementace GPU, sběr čítačů, povrch a efekty. Zaregistrovat cestu shaderů včas, ověřit načtení na nainstalovaném UE 5.9 i při cooku. Bez grafiky použít CPU. |
| `FluidJendaEditor` | Samostatný editorový modul. Nastavení domény, řezy, validace překryvů, odhad paměti, zobrazení chyb a export CSV. Editorové závislosti vyloučit z běhových modulů. |
| `Source/FluidJendaLab`, `Lab/Volume3D`, `Tests/Core`, `Tests/Reference` | Hostitel, referenční scény, rychlé testy, generování dat a nezávislé porovnání. Jádro nesmí záviset na hostiteli. |

**Smlouva API.** `Prepare(config)` kontroluje rozměry, přetečení součinů, rozpočet, konečnost a překryv. `TryAdvance(endTime, inputs, trial)` vrací `Ready / RetrySmallerDt / Conflict / Invalid / Unsupported / OutOfBudget`, doporučené Δt, ID oblasti, index buňky, reziduum a důvod. `Commit(trial)` jednou vymění stav všech účastníků při platné revizi. `Discard` ruší i rozpracované impulsy a události. `AcquireSnapshot` má životnost přes celý dotaz. Dvojitý commit nebo pozdní výsledek GPU po resetu odmítnout.

**Pole a jednotky.** SI a lokální souřadnice. Světové počátky a účty double, převod centimetrů pouze na rozhraní UE. Uprostřed buňky tlak v Pa vůči atmosféře, podíl otevřeného objemu β a podíl kapaliny v něm α. Na stěnách samostatná pole rychlostí v m/s, průchozí plocha a normální rychlost pevného povrchu. Vektor X má (Nx+1)NyNz prvků, Y a Z obdobně. Vše v souvislých polích, halo mimo fyzickou zásobu. Pro každý materiál platí `V = Σ α β Δx³` a `m = ρV`. Geometrický objem výtlaku není přítok.

**Dotazy.** Zachovat `SampleWater` jako odečet sloupce. Doplnit druhý zdroj snímků nezávislý na povinném `FFluidJendaSource::Field()`, původní zdroje obalit adaptérem. Přidat `SampleVolumeBatch` pro médium v bodě, rychlost XYZ, tlak, α, ID, revizi, čas a stáří. `VerticalIntervals` vrátí seřazené mokré intervaly včetně případů s proudem nad hladinou. Příznaky dostupnosti rozliší vzduch, vodu, konstrukci, prostor mimo rozsah, zastaralý výsledek a chybu. U proudů s více intervaly staré rozhraní nesmí předstírat souvislou hloubku. Pokud sloupec nelze věrně popsat, označit jej jako nepodporovaný v novém API a `Invalid` v původním.

## 3. Jeden výpočetní interval

1. **Čas a vstupy.** Zachytit počáteční revizi, zdroje, pohyb hranic a příkazy seřazené podle času a ID. Hranice intervalu je nejbližší příkaz, čas výměny či konec herního kroku. První prototyp používá společný podkrok, později dovolí větší krok 2D a několik 3D podkroků s totožným koncem.
2. **Bezpečný podkrok.** Vyjít z `Δt ≤ 0,4 Δx / max(|u|+|v|+|w|)`, pro klid ošetřit nulový jmenovatel. Přidat omezení průtoku dostupným objemem, rychlostí stěn a gravitací. Explicitní difuze vyžaduje další mez podle viskozity. U malých zbytků buněk použít konzervativní spojení se sousedem nebo zkrácení kroku. Po 12 neúspěšných pokusech zastavit interval a vydat diagnostiku.
3. **Geometrie.** Začít osově zarovnaným boxem. Následně vzorkovat pole znaménkové vzdálenosti, otevřené plochy a změny β. U pohyblivého tělesa účtovat objem vytlačený za krok. Pohyb nesmí vytvořit ani zničit vodu.
4. **Transport.** Z α rekonstruovat normálu a polohu roviny tak, aby souhlasil objem. Použít poslední projekcí opravené rychlosti. Spočítat jeden podepsaný objem přes stěnu, tentýž přenos aplikovat na obě strany a odpovídající hybnost na posunuté kontrolní objemy. Zdroj má explicitní hmotnost, rychlost a práci. Žádné skryté ořezávání nebo dorovnávání zásoby.
5. **Síly a tlak.** Po advekci přidat gravitaci a viskozitu. Sestavit `D((1/ρ) Gp) = (D u* − s)/Δt` s konzistentními plochami a příspěvkem pohyblivých hranic v `s`. Zvolit přetlak nula na volné hladině, na stěně shodu normálové rychlosti s tělesem. U uzavřené souvislé složky zkontrolovat kompatibilitu a odstranit neurčitost konstanty tlaku. Na CPU řešit po změně znaménka metodou PCG s předpodmíněním. Opravit `u = u* − Δt Gp/ρ`. Měřit skutečnou divergenci i reziduum soustavy. Při selhání nepotvrdit.
6. **Kontrola a zveřejnění.** Sečíst vodu, hybnost, moment, práci, přítok, odtok, disipaci a rezervace. Přepočítat platnost buněk a nepřekročení rozpočtu. Teprve po společném přijetí poslat reakce tělesům, data měrkám, povrchu, pěně a zvuku. Mezi dvěma přijatými stavy smí interpolovat pouze prezentace.

## 4. Jak propojit Údolí bez ztráty nebo zdvojení vody

**První výřez.** Hráz leží na x = 36 m a otvor u y = 32 m má šířku 6 m. Začít s boxem x ∈ [32,44), y ∈ [24,40), z ∈ [−1,5) m. Zkontrolovat výšku dna, maximální hladinu a rezervu nad proudem před spuštěním. Při překročení stropu rozšířit box nebo odmítnout pokus. Horní hranice nesmí potichu pohltit vodu. Krok 0,25 m slouží pro zapojení, 0,125 m pro porovnání. Hrany výřezu leží na hranách dnešních buněk 0,5 m. Po stranách potřebujeme také otevřené řezy, kde protéká voda.

1. Při startu vyjmout nahrazené sloupce z `Flow` včetně zdrojů, účtování a dotazů. Vytvořit ve 3D stejný mokrý objem, integrovanou vodorovnou hybnost a počáteční hydrostatický tlak. U nekonzistentní geometrie vrátit původní stav. Uvnitř výřezu modelovat otvor geometrií stavidla, deaktivovat odpovídající `Outlet` a přímý přenos koruny. Odlišit skutečné protržení od otevření.
2. Na každé hraniční ploše mít společné ID a orientaci z 2D do 3D. Na straně 3D integrovat přes výšku objem i normální a tečnou hybnost. Připravit vnější stavy z hloubky, dna a průměrných rychlostí. V prvním prototypu počítat společný tok podle hydrostatické rekonstrukce a rozdělit ho mezi mokré podplochy. Při opačném směru použít jako dárce 3D.
3. Do `FaceTransfer` zapsat časový interval, podepsané ΔV v m³, vektor impulsu v N·s, příspěvek tlaku, reakci dna, práci a ID. Omezit součet odběrů zásobou dárce a místem u příjemce. Předepsaný tok je podmínkou tlakové projekce. Tlak zahrnout právě jednou. Při rozdílu mezi navrženým a skutečně integrovaným tokem opakovat výměnu s novým odhadem nebo zkrátit krok. Zmenšení kroku nesmí podruhé odepsat již rezervovanou vodu.
4. Při návratu do 2D zachovat objem a vodorovnou hybnost, vertikální impuls a ztrátu energie evidovat zvlášť. Pokud nelze doložit fyzikální reakci nebo řez protíná odtržený proud, posunout řez do klidnější oblasti. Při více vrstvách nebo velkém svislém toku odložit vypnutí 3D. Kamera smí řídit grafický detail nezávisle.
5. Ověřit obousměrnost, zpětné vzdutí, klidnou hladinu, vyschnutí, návrat vlny, otočení o 90° a šikmou překážku. Změřit falešný odraz proti delší homogenní referenci. Před dynamickým přesouváním absolvovat 100 cyklů převodu, obnovu uprostřed výměny z posledního potvrzeného bodu a test souběhu dvou výřezů. Překryvy nejdřív odmítnout, později výřezy sloučit před přenosem.

## 5. Realizace po verzích

Odhady v osobotýdnech jsou pro jednoho zkušeného vývojáře. Zahrnují testy a protokol etapy. Nejsou příslibem termínu ani náhradou měření. Po v68 a v71 přepočítat pracnost. Etapy v68–v76 jsou otevřené.

| Verze · závislost · odhad | Implementace | Podmínka převzetí |
|---|---|---|
| [v65 · hotovo](protokoly/Jadro-v65.md) · 1–2 | A1–A3 z auditu, sjednocení kontrol, důvody odmítnutí, opakovatelná měření, izolace vlivu zobrazení | Tři nové regresní skupiny selžou před opravou a projdou po ní. Celá dosavadní sada a smoke UE projdou. |
| [v66 · hotovo](protokoly/Objem-v66.md) · v65 · 2–3 | Konfigurace, pole MAC, masky, jednotky, rozpočet, časový plánovač, stav pokusu a snímky. `Lab/Volume3D`, měrky a jednoduchý řez. | D01 a příprava geometrie a analytických hodnot pro D02. Dvě nezávislé oblasti, odmítnutí bez změny, snímek přežije reset. |
| [v67 · hotovo](protokoly/Projekce-v67.md) · v66 · 3–5 | CPU double, projekce, pevné stěny, zdroje, gravitační sloupec, měření reziduí, uzavřené komponenty. | D02–D03 včetně klidné vody, buzení, nulové pravé strany a úmyslného vyčerpání iterací. |
| v68 · v67 · 4–7 | VOF, geometrický tok, pohyb volné hladiny, otevření stavidla, proud nad vzduchem, viskozita. Porovnání s PBF, volba algoritmu. | [První měření](protokoly/Povrch-v68.md), [přenos tvaru](protokoly/Opravy-v68.md), [kontakt](protokoly/Kontakt-v68.md), [stlačení vzduchu v mezeře](protokoly/Mezera-v68.md), [špičky a čas nárazu](protokoly/Naraz-v68.md), [rozlišení hrany](protokoly/Hrana-v68.md), [kapky a odtržení](protokoly/Rozstrik-v68.md), [průřezy a dopad](protokoly/Prurezy-v68.md). D04 a D06 prošly. U D05 zbývá načasování, původní test P7 a společná přesná metoda napříč sítěmi. |
| v69 · v68 · 2–4 | První interaktivní nádrž v UE, komponenty a XYZ dotazy, diagnostický průhledný povrch a řez. První verze společného uložení a obnovy. | D07, D10. Pauza, krok, přehrání stejného děje a viditelný vzduch pod proudem. Lze vypnout vykreslení. |
| Po v69 před rozšířením Údolí ve v70 | Na stejné nádrži ověřit [herní a filmový režim](#dva-rezimy) společného jádra. Na [první záznam](protokoly/Film-nadrze.md) navázat zkouškou střihu a měřením odezvy. | Porovnat fyzikální výsledky, změřit plynulost hry a přehrát jeden záznam ze dvou kamer bez nového výpočtu. D07 a D10 zůstávají otevřené. |
| v70 · v68–69 · 4–7 | Obecné hranice `Flow`, výměna, pevný výřez Údolí, fyzická brána, přechod do sucha a zpět. Uzavřít A4. | D08 a část D09 s pevným výřezem proti 2D a kratšímu 3D kanálu. Otevření na 20 s, uzavření, vzdutí a protržení v samostatných bězích. Zveřejnit odchylku doby příchodu k brodu. |
| v71 · v69–70 · 4–8 | Profilování CPU, opakované využití polí, paralelní bloky. GPU prototyp dle výsledků E06. Zvolit profil pro RTX 5080. | D11 a D12. Při nesplnění zveřejnit největší vyhovující oblast a ponechat CPU jako výchozí. |
| v72 · v70–71 · 3–6 | Pohyblivá geometrie, tenké stěny, výtlak, tlakové a smykové síly, moment a Chaos. Nejprve předepsaný pohyb, poté zpětná vazba. | D13 a T20. Plovoucí kvádr, padající koule, vlečení, nádoba a reakce bez dvojité síly. |
| v73 · v69–71 · 3–5 | Rekonstrukce uzavřeného povrchu, napojení na vzdálenou hladinu, podvodní kamera, mokrý břeh, pěna, vzduch, tříšť a zvukové události. | D14, T14. Pevné záběry se statistikou obrazu, bilance stejná se všemi efekty i bez nich. |
| v74 · v70–73 · 4–8 | Více výřezů, aktivní bloky, hysteréze, pohyb výřezu, režim celého Údolí, přenos přes hranice a opakování po načtení. | D09–D12, D15. Pro stejnou geometrii zveřejnit cenu a rozdíl hybridu vůči celému 3D objemu. |
| v75 · v74 · 2–4 | Ustálit formát a migraci, editor a Blueprint příklady, limity paměti, chování při chybě GPU. Volitelný obsah pluginu. | D07, D10 a příprava balíčku pro D16. Ověřené staré soubory v1/v2, poškozené soubory bez změny stavu. |
| v76 · v75 · 2–4 | Druhý čistý UE projekt, ukázka bez FluidJendaLab, balíčky Development a Shipping, CI, návod, profil a návrat na předchozí verzi. | D16, kontrola všech bran, E13. Vydat pouze ověřené profily a zveřejnit otevřené limity. |

**Součet při postupné práci** vychází na 34–63 osobotýdnů, první prostorová CPU nádrž na 10–17 a interaktivní nádrž v UE na 12–21. Jde o první odhad při úspěchu zvolené metody. Výzkum alternativního řešiče, nové platformy a vývoj fyziky dalších fází jsou mimo něj. Vztah k původnímu plánu je zejména E03–E06, E09, E12 a E13. Déšť, půda, koleje, zima a sedimenty si ponechají své vlastní přejímky.

<a id="dva-rezimy"></a>
### Po v69 · Jedno fyzikální jádro pro hru a film

[Interaktivní nádrž v69](Nadrz-v69.md) umožňuje pauzu, krok po 10 ms a obnovu jednoho uloženého stavu. [První porovnání hry a filmu](protokoly/Film-nadrze.md) používá síť 7,5 cm pro hru a 3,75 cm pro film s přehráváním bez přepočtu. [Kontrola na síti 2,5 cm](protokoly/Vlna-nadrze.md) ukázala o 31 mm vyšší vrchol než film a vysvětlila zpomalení po 0,80 s. Zbývá ověřit úpravu přenosu vody v jádře, přesnost vůči měření a odezvu a plynulost hry.

Před větším rozšířením Údolí ve v70 vyzkoušet na nádrži dva režimy téhož řešiče. Oba mají sdílet geometrii, fyzikální zákony, vstupní události a kontrolu bilancí.

- **Herní režim** má umožnit plynulou interakci v reálném čase. Nabídnout nastavitelnou kvalitu a rozpočet výpočtu na snímek. Podle rozpočtu volit rozlišení a rozsah aktivní oblasti. Při přetížení postupovat podle části 7 a zachovat všechny fyzikální kroky.
- **Filmový režim** může pro přesnost a detail počítat libovolně dlouho. Použít jemnější síť a časový krok řízený stabilitou a požadovanou přesností, nezávisle na vykreslování. Od začátku do konce ukládat časově označené potvrzené stavy vody, pohyblivé geometrie a události. Záznam musí umožnit návrat na libovolný uložený čas a opakovaný render z různých kamer bez přepočtu fyziky.

**Ověření na stejné nádrži.** Zachovat počáteční objem, překážku a čas otevření stavidla. Porovnat čas dopadu, průtok řezem, výšky hladiny a bilanci vody ve stejných fyzikálních časech. Ve hře při 30, 60 a 120 FPS měřit odezvu, p95 doby snímku a případné zaostávání simulace za reálným časem. Pro film ověřit konvergenci při zjemnění sítě a kroku. Potom s vypnutým řešičem přehrát záznam z boční a horní kamery při různých snímkových frekvencích. Ve společných časech musí souhlasit stavy vody i události s původním záznamem.

### Údolí a E11 · Souvislé koryto a vývoj dna

Pro Údolí navrhnout jedno souvislé, členité koryto použitelné pro různé pokusy. Každý úsek má jít testovat samostatně se známými okrajovými podmínkami i jako součást celé řeky. Zachovat rovnou kontrolní variantu. Ve členité trase střídat sklony, hloubky, zúžení, zatáčky, balvany, stupně a tůně. Zahrnout větvení, soutoky a rozliv do okolí.

Viditelný tvar dna a překážek musí odpovídat geometrii, podle které voda proudí. Balvan si zachová tvar. Měkké dno se mu přizpůsobí, na pevné skále mohou pod balvanem zůstat průtočné mezery. V řezu ověřit skutečné místo kontaktu i průtok mezerami.

Ve výhledu pro [E11](Implementacni-plan.md#e11) rozlišit materiály dna a sledovat erozi, přenos a ukládání sedimentu s vlastní bilancí zeminy. Zejména pro videa později zahrnout podemílání břehů, vznik převisů a sesuvy. Vývoj dna ani dokončení celé řeky nejsou podmínkou zahájení v70.

<a id="voda-hra-film"></a>
### Devět návrhů pro hru a film podle etap

**Plánované rozšíření.** Nejbližší fyzikální úkol zůstává D05 s čidlem P7. Před větším rozšířením Údolí ověříme na nádrži střih a výkon obou režimů. Další funkce přibudou postupně podle verzí níže. Původní odhad pracnosti zatím nezahrnuje nové úkoly. Uvedené zkoušky doplňují stávající testy D01–D16 a zachovávají jejich meze.

#### 1. Časová osa a opakovatelný film · po v69, v72–v75 · vysoká priorita

[Film nádrže](Nadrz-v69.md#film-bez-přepočtu-fyziky) už umí číst uložené stavy po 10 ms oběma směry. Nejdřív ověřit střih na tomto záznamu. Potom napojit čas záznamu v sekundách na Sequencer (časovou osu Unrealu) a Movie Render Queue (frontu pro vykreslování). Umožnit pauzu, zpomalení, přehrávání pozpátku a render po částech. Pro vzorky mezi uloženými časy stanovit pravidla interpolace obrazu. Zachovat přesné okamžiky dopadů a otevření stavidla.

S každou novou funkcí přidat do záznamu potřebnou historii. Ukládat polohu a natočení těles, pěnu, jednotlivé bubliny, kapky, tříšť, smáčení a zvukové události. S E11 doplnit sedimenty i změny dna. Použít časově označené bloky s verzí a indexem pro rychlý skok. Před zápisem odhadnout místo na disku, měřit MB na sekundu filmu a zachovat čtení filmů v1 a v2.

**Ověření D10 a D14.** Vykreslit tutéž sekundu vcelku a po dvou částech s překryvem v čase 0,50 s. Na stejný okamžik skočit i odzadu a přepnout kameru. S vypnutým řešičem musí souhlasit stav vody, poloha těles i stopa pěny v prostoru. Při posouvání časové osy nespouštět zvuk. Při souvislém průchodu vpřed přehrát každou událost právě jednou. Opakovat při 24 a 60 snímcích za sekundu.

#### 2. Rozpoznání břehů a překážek · v70, v73 a E11 · vysoká priorita

Z geometrie používané fyzikou připravit mapu břehů, materiálů dna, balvanů a průtočných mezer. Statické části předpočítat. Při pohybu překážky nebo změně dna obnovit dotčenou oblast. Aktuální kontakt s vodou určit podle simulace. Z průtoku, sklonu, pádu a dopadu vyznačit místa peřejí, vodopádů a tvorby pěny. Podle materiálu a doby kontaktu řídit smáčení a vysychání.

**Ověření D06, D08 a D14.** Pod stejným balvanem porovnat měkké dno a pevnou skálu při dvou výškách hladiny. V řezu zkontrolovat mezeru, průtok, mokrou stopu po opadnutí vody a suchý převis. Po přesunu balvanu porovnat místní aktualizaci s novým výpočtem celé mapy.

#### 3. Vestavěné měření výkonu · po v69, v71 a v76 · vysoká priorita

Začít opakovatelným průchodem nádrží a pevnou trasou v Údolí. Do ukázky přidat české tlačítko **Změřit výkon**. Podle části 7 porovnat prázdnou scénu, rovnou hladinu, samotnou fyziku, vykreslení uloženého filmu a plnou scénu. Zobrazit zvlášť čas procesoru a grafiky, paměť, zpoždění simulace a cenu jednotlivých efektů. Ve filmu uvést také čas výpočtu jedné sekundy děje a rychlost čtení záznamu.

**Ověření D12.** Uložit nastavení, trasu a výsledky tří měření do CSV. Na RTX 5080 porovnat výsledky panelu se záznamem v Unreal Insights (nástroji pro analýzu výkonu). Doporučit jen profil splňující rozpočet v části 7 bez narůstajícího zpoždění. Pokud žádný nevyhoví, ukázat příčinu.

#### 4. Tři úrovně plovoucích předmětů · v72 · vysoká priorita

| Použití | Jak se předmět pohybuje | Vliv na vodu |
|---|---|---|
| Vzdálené listí | Materiál posouvá obraz podle hladiny. | Pouze vzhled. |
| Větvičky a drobné trosky | Grafická karta hromadně sleduje výšku hladiny a místní proud. | Jednosměrný odběr dat, bez výtlaku. |
| Klády, lodě, vozidla a postavy | Fyzika těles v Unrealu (Chaos) přijímá síly a momenty. | Obousměrná vazba, výtlak, odpor a brázda. |

**Ověření D13 a T20.** Navázat na [zkoušky těles v59](protokoly/Telesa-v59.md). Porovnat klid, proud a obrácení tahu lodi. První dvě úrovně nesmějí změnit bilanci. U třetí měřit výtlak, opačný impuls ve vodě a brázdu i bez pěny. Změna kamery nesmí odebrat tělesu fyzikální účinek.

#### 5. Proměnlivý detail hladiny · v73 · vysoká priorita

Oddělit rozlišení fyziky, hustotu trojúhelníků povrchu a množství drobných efektů. Na rozsáhlé hladině vyzkoušet soustředné pásy postupně řidší sítě (Clipmap). Střed detailu může sledovat kameru, vybraný objekt nebo bod zaostření filmové kamery. V místech převisů a oddělených proudů zachovat prostorový povrch i vzduchové mezery.

**Ověření D12 a D14.** Při stejném přehrávání přeostřit z blízkého břehu na vzdálený vodopád. Měřit počet trojúhelníků a čas vykreslení. Zkontrolovat švy, skoky detailu a oddělení proudu od tůně. Při živém běhu porovnat kontrolní součty fyziky s pevnou kamerou ve stejných časech.

#### 6. Pěna nesená proudem · v73 · vysoká priorita

Přenést zkušenosti z [přepadu v61](protokoly/Prepad-v61.md) do prostorové vody. Pěnu vytvářet podle energie dopadu, smyku a provzdušnění. Přenášet ji povrchovou rychlostí, umožnit hromadění ve vírech a postupný rozpad. Zvlášť řídit vzhled pěny u břehu a na volné hladině.

**Ověření D14.** Porovnat stejný balvan v klidné tůni a v peřeji. V klidu samotná blízkost kamene nesmí tvořit pěnu. V proudu sledovat vznik, obtékání, zachycení ve víru a zánik po zastavení přítoku. Vypnutí efektu musí zachovat tlak, průtok a objem vody.

#### 7. Kamera na rozhraní vody a vzduchu · v73 · střední priorita

Umožnit záběr zčásti pod hladinou. Hranici v obraze odvodit z vykresleného povrchu a vodních intervalů podél paprsku. Plynule měnit lom, útlum světla, zákal a zvuk podle ponoření. Zohlednit vlny u břehu i vzduch pod padajícím proudem.

**Ověření D06 a D14.** Projet kamerou oběma směry přes klidnou hladinu, vlnu a proud nad tůní. Zkontrolovat soulad hranice s řezem, zachování vzduchové mezery a plynulost obrazu i zvuku při zastavení kamery na hladině.

#### 8. Sdílení výpočtů vodních ploch · v74 · střední priorita

Pro slučitelné plochy sdílet předpočítané vzory jemného vlnění, podklady materiálů a společné vykreslovací výpočty. Zachovat místní vzhled, pěnu a vlastní čas každé nezávislé plochy. Fyzickou vodu a hybnost předávat pouze přes skutečně propojené hranice podle části 4.

**Ověření D09, D12 a D15.** Porovnat dvě oddělená jezera a propojené říční úseky se sdílením i bez něj. Změřit úsporu paměti a času grafiky. Vzdutí v jednom jezeře nesmí změnit druhé. Na soutoku musí souhlasit průtok i bilance a každá událost mít jediného vlastníka.

#### 9. České předvolby prostředí · v75–v76 · střední priorita

V jednom panelu nabídnout volbu prostředí, hry nebo filmu a kvality. U každé předvolby oddělit fyzikální vstupy (například průtok v m³/s a počáteční hloubku v m) od vzhledu (zákal, barva, pěna). Přidat českou nápovědu, náhled, úpravu jednotlivých hodnot, uložení vlastní kopie a návrat k výchozím hodnotám.

| Skupina | Navržené předvolby |
|---|---|
| Stojatá voda | Klidné horské jezero, Přehradní nádrž |
| Toky | Lesní potok, Horská bystřina, Nížinná řeka |
| Rychlé proudění | Divoké peřeje, Vodopád |
| Rozliv | Rozvodněná řeka, Zaplavená krajina |
| Otevřená hladina | Moře a oceán |

**Ověření D16 a [češtiny pluginu](#cestina-pluginu).** V čistém projektu s anglickým editorem načíst, upravit, uložit a znovu otevřít každou podporovanou předvolbu. Ověřit shodu parametrů a zachování původní předvolby. Nabízet jen ověřené kombinace. U moře a oceánu oddělit ukázku vzhledu od budoucí fyziky oceánského vlnění.

**Srovnávací podklady.** [Dokumentace EasyWaterscape](https://easywaterscape.williamfaucher.com/) a [přehled změn](https://easywaterscape.williamfaucher.com/Knowledgebase/Change%20Log.html) slouží jako inspirace. Při v71 a v73 lze v [bezplatné ukázce pro Windows](https://easywaterscape.williamfaucher.com/demo.html) na stejném PC zaznamenat vzhled hladiny, ovládání a rozdíl proti rovné ploše. Uvést verzi, rozlišení a nastavení obou scén. Rozdílné scény dovolují jen orientační srovnání. Přesnost proudění a tlaků dál posuzovat podle fyzikálních testů v části 6.

### První pracovní blok v65

- [x] **65.1** Zapsat CTest `FluidJenda.Region.DropConflict` do `Tests/Core/RegionTests.cpp` a CMake. Pokrýt shodné místo ve stejném ticku, dvě ID, odstup kolem 0,96 rozteče, různé časy, přenos mezi oblastmi, starý soubor s konfliktem a akci po obnově. Opravit `CanReceive/QueueDrop`, `MoveDropTo` i kontrolu fronty v kodeku. Při odmítnutí nesmí přibýt voda ani se spotřebovat ID.
- [x] **65.2** Přidat `FluidJenda.Flow.DryMomentum` v `FlowTests.cpp`. Jedna funkce pro `Flow`, `Column`, import a složené kroky. Zkontrolovat také buňku vlevo od hranice, obnovu a vyhodnocení v opačném pořadí. Při neplatném vstupu vykázat index.
- [x] **65.3** Přidat `FluidJenda.Valley.AtomicTick` do `ValleyTests.cpp` a registraci v CMake. Umožnit volbu testu argumentem a zachovat původní běh bez argumentu. Prověřit všechny volající pozorovatele v Lab a Tests. Zachovat možnost ukončit sběr dat bez vedlejšího účinku. U neúspěšné fyziky porovnat `Encode`, čas, řez, polohu vozu, průtok, stav řízení, `pending` a události před a po odmítnutí. První řešení smí kopírovat stav. Změřit režii.
- [x] **65.4** Po každé změně spustit příslušnou skupinu, nakonec plnou sadu, opakování `Audit3D` a smoke. Staré CSV ponechat. Do `docs/protokoly/Jadro-v65.md` uložit rozdíl, kompilátor, revizi, seznam testů, nejhorší odchylku a čas. Nové soubory testů i runtime zahrnout do kontroly čistého pracovního adresáře.

## 6. Přejímací testy

Převzít [B1–B5](Plan-v58-v64.md) a [T01–T22](Implementacni-plan.md) v rozsahu dotčených funkcí. Otevřený svět účtuje `M(t) − M(0) − přítok + odtok` přes všechny vlastníky včetně rezervací právě jednou. Interní pohyb se v součtu vyruší. B1 po každém předání a po 60 s dovoluje větší z 10⁻⁹ kg a 10⁻⁶ započítané hmotnosti. U B2 odečíst vnější impulsy včetně podpěr, B3 kontroluje i práci pohonů. B4 sleduje opakování, B5 konečnost, průsak a bezezměnové odmítnutí. GPU variantu, která nesplní účetní meze, ponechat pouze pro prezentaci.

Následující hodnoty jsou **návrh testů**, s výjimkou převzatých mezí. Změnu zdůvodnit před dalším rozhodnutím a uvést výsledek podle obou kritérií. U dynamických testů protokolovat Δx, skutečná Δt, seed, materiál, okraje, čas největší chyby, rezidua, ztráty i počet odmítnutí.

| ID | Scéna a metoda | Minimální výsledek |
|---|---|---|
| D01 | Neplatné rozměry, NaN, záporné hodnoty, prázdná oblast, vyčerpaná paměť, stará revize | Odmítnutí před alokací nad limitem, žádná změna potvrzeného stavu ani událostí. |
| D02 | Uzavřený box 1 m³, voda 0,5 m, ρ = 1 000 kg/m³, 60 s | Tlak na dně 4 905 Pa po extrapolaci na stěnu s chybou ≤ 1 %, špička rychlosti pod 1 mm/s, bez úniku. |
| D03 | Předepsané divergentní pole, dvě uzavřené dutiny, opakovaná projekce, nucené selhání | Pro CPU relativní L2 reziduum ≤ 10⁻⁷ pro nenulovou pravou stranu, max `Δt × abs(D u − s)` ≤ 10⁻⁵ v aktivních buňkách. Pro nulovou pravou stranu použít absolutní normu. |
| D04 | Transport kvádru v periodickém boxu a návrat po jedné periodě. Pevná rotace, pak obrácení. | B1, 0 ≤ α ≤ 1 s tolerancí zaokrouhlení 10⁻¹² pro double, chyba těžiště ≤ 1 buňka, L1 chyba tvaru při zjemnění klesá. |
| D05 | Protržení v kanálu 4 × 0,5 × 1 m, sloupec 1 × 0,5 × 0,5 m. Měrky 1,5 a 2,5 m. | Čas prvního překročení 1 cm a průběh hloubek před odrazem. Rozdíl příchodu mezi dvěma nejjemnějšími sítěmi ≤ 5 %, chyba výšky RMS ≤ 2 cm. Druhý, nezávislý scénář podle MARIN níže. |
| D06 | Proud z hrany do tůně, výška pádu 0,5 m, svislá počáteční rychlost nula | Před kontaktem porovnat těžiště volné dávky s gravitačním pádem, čas pádu v toleranci 5 %. Ve svislém řezu prokázat dva mokré intervaly oddělené vzduchem. |
| D07 | Dva světy UE, negativní počátek, změna měřítka jednotek, vzduch pod proudem, starý snímek po resetu | Shoda jednotlivých a dávkových odečtů, správný tlak a směr Z, shodná revize v dávce, starý vzorek označený. |
| D08 | Rovný spojený kanál, vlna oběma směry, suchý břeh, zakrytý řez a opožděné odmítnutí | B1–B3, nulový tok zavřenou stěnou. Dodatečná odražená amplituda proti homogenní referenci ≤ 5 % dopadající vlny. Selhání druhé strany nepublikuje ani první. |
| D09 | Údolí v režimech 2D, hybrid a 3D. Klid, pulz, vzdutí, propustek, průrva, 100 změn oblasti. | Bilance po každém převodu. Vůči konvergentnímu běhu 3D cílit na ≤ 2 cm rozdílu maxim mokrých měrek a ≤ 5 % rozdílu objemu proteklého řezem. Ověřit brod i objížďku. Změny rozhodnutí vůči původnímu 2D vysvětlit, parametry neladit podle očekávaného verdiktu. |
| D10 | Uložit před otevřením, uprostřed proudu a před dopadem. Pokračovat 60 s při 30/60/120 FPS. | B4–B5, žádné zdvojení ID, stejná rozhodnutí a události, na stejném CPU výšky do 0,1 mm a čas do jednoho kroku. Poškozený soubor nezmění svět. |
| D11 | Stejná sekvence na CPU/GPU, zpožděný návrat hodnot a simulované odpojení | B1–B5, T15 do 2 cm na mokrých měrkách. Zvlášť čelo, průtok a rozhodnutí. Zastaralá odpověď nikdy neřídí těleso. |
| D12 | Výkonnostní matice z části 7 | Pro každou úroveň aktuální cena, paměť, dluh a největší vyhovující oblast. Neúspěšný profil vypnutý. |
| D13 | Kvádr o známé hmotnosti a výtlaku, dopad koule, tah a klid po uvolnění | Statický vztlak do 2 % výpočtu ρgV, B2–B3 v izolovaném páru. Zdokumentovat stabilní poměry hmotností, bez prostupu a samovolného růstu energie. |
| D14 | Pevné kamery nad a pod hladinou, stěna, pád, pěna, obnova, vypnutí efektů | T14 a T20. Bez kosmetických vln umístění povrchu do 1 buňky od fyzikálního rozhraní. Voda za stěnou se nespojí vyhlazením. Kontrola blikání v pohybu, poslech a zpoždění dopadu. |
| D15 | Dva výřezy, přesun v obou směrech, dotyk a sloučení, překročení kapacity | Jediný vlastník každé buňky i události. Přesun nebo odmítnutí splní B1–B5. Rozpočet překročený uprostřed kroku musí být vratný. |
| D16 | Čistý druhý projekt UE 5.9, příprava obsahu pro cílovou platformu (cook), 100 spuštění/ukončení světa, balíček s grafikou i bez ní | Plugin funguje bez `/Game/Valley` a editoru, všechny programy pro vykreslování (shadery) se načtou, po zrušení světa nezůstanou živé objekty pluginu. Windows ověřit, ostatní platformy vykázat samostatně. Povinná je také kontrola českého rozhraní níže. |

<a id="cestina-pluginu"></a>
### Podmínka přijetí · Český plugin i v anglickém editoru

**Otevřeno.** Každá nová funkce a výsledný plugin musí být použitelné bez znalosti angličtiny. Podle [kontrolního seznamu](Cestina-pluginu.md) ověřit v anglickém Unreal Editoru i v distribuované ukázce všechny vlastní panely, nastavení, tlačítka, nápovědy, uzly a piny Blueprint (vstupy a výstupy), jednotky, hlášení i chyby. Zkontrolovat také návody a příklady. Rozhraní samotného Unreal Enginu a Blenderu je mimo rozsah pluginu.

České popisky oddělit od stabilních interních identifikátorů a kódu. Zachovat ustálené odborné názvy, fyzikální symboly a jednotky. Nejasný pojem vždy stručně vysvětlit, například ν je kinematická viskozita v m²/s. U starších projektů ověřit zachované vazby uzlů a načtení dat. České ovládání nádrže samo o sobě tuto podmínku nesplňuje.

**D05 · Nezávislé ověření.** K syntetickému kanálu přidat přesnou geometrii [experimentu MARIN s překážkou](https://www.math.rug.nl/~veldman/comflow/dambreak.html) včetně poloh čidel. V nádrži 3,22 × 1 × 1 m leží brána na x = 2 m. Vpravo začíná voda hluboká 0,55 m. Zaznamenat zdroj, verzi, jednotky a vzorkování dat H2, H4, P1 a P7. Vyhodnotit první 2 s bez dodatečného posouvání časové osy. Navržené cíle jsou RMS výšek do 3 cm na obou měrkách a relativní chyba tlakového impulsu za první náraz do 15 % na obou snímačích. Okno vymezit před porovnáním podle experimentu. Uvést nejistotu otevření brány, rozlišení čidel a chybu špiček zvlášť. Bez nezávislých dat uvést pouze numerickou konvergenci.

**Konvergence.** U D02–D06 porovnat Δx = 5, 2,5 a 1,25 cm v malé scéně. Nejprve stejné dost malé Δt pro všechny sítě, potom půlit časový krok na stejné síti. U Údolí zjemňovat výřez a okolní mřížku odděleně. U turbulentního proudu archivovat i statistiky průtoku, výšek a energie během pevného intervalu. Reference generovaná stejným kódem prokazuje citlivost na síť, experiment musí dodat nezávislý průběh.

## 7. Výkon, paměť a rozdělení mezi vlákna

**Cílový stroj pro první měření** je tento Windows PC s RTX 5080, D3D12, 1 920 × 1 080, bez generování snímků, VSync vypnutý, zaznamenaná úroveň detailu. Opakovat také v používaném okně 1 600 × 1 000. Po zahřátí 30 s třikrát 120 s s pevnou kamerovou trasou a scénářem. Zvlášť prázdná scéna, původní Údolí, fyzika bez vody na obrazovce, 3D voda bez efektů a plná scéna. Zaznamenat Unreal Insights, RDG, p50/p95/p99, nejhorší snímek, čekání, počet kroků, iterace, přenosy a vrchol RAM/VRAM.

- Převzít [E06](Implementacni-plan.md#e06) jako cíle pro herní profil. p95 snímku do 16,67 ms, voda na GPU do 2 ms včetně vykreslení a přidružená obsluha CPU do 1 ms. Fyziku na pracovních vláknech vykázat zvlášť. Rychlost simulace alespoň 1 s/s bez rostoucího dluhu. Výchozí mez stáří pro řízení těles 33 ms. Při překročení stáří označit vzorek a řízení bezpečně pozastavit nebo použít synchronní lokální řešení.
- Při 0,25 m má první výřez 48 × 64 × 24 = 73 728 buněk, při 0,125 m 589 824. Pro plánování s **modelovými** 128 B/buňku je to 9 a 72 MiB. Celý box 128 × 64 × 6 m při 0,125 m má 25 165 824 buněk a 3 GiB při stejném předpokladu. Výška 6 m je příklad, před během ověřit lokální minimum dna i rezervu. Halo, tlakové úrovně, dvojí stav, síť a dočasná data nacenit podle skutečných alokací zvlášť. Před startem vrátit odhad i důvod případného odmítnutí.
- Nejprve odstranit plné kopie pracovních polí, recyklovat paměť, měřit dobu sousedů, přenosu, projekce a rekonstrukce. Zkusit menší pevnou oblast a předpodmínění. Pokud dominuje tlak, srovnat PCG a víceúrovňový řešič. Velikost fyzikální oblasti neměnit během neuzavřené výměny.
- GPU přes [Render Dependency Graph UE](https://dev.epicgames.com/documentation/en-us/unreal-engine/render-dependency-graph-in-unreal-engine). Samostatné výpočetní průchody pro geometrii, transport, divergenci, tlak, korekci, redukce a povrch. Číst jen měrky, potvrzené řezy a účty. Profily ověřit na místních hlavičkách UE 5.9. Uvažovat vyšší přesnost účtů a deterministické pořadí redukcí. Program nesmí přenášet celý objem do CPU pro každý snímek.
- Herní vlákno sbírá vstupy a čte poslední potvrzený snímek. Úloha CPU nebo GPU připravuje následující stav. U hybridu 2D strana čeká na odpovídající revizi toku před potvrzením. Když výměna přes GPU nestíhá, držet autoritativní oblast na jednom zařízení nebo zmenšit doménu. Pro návrat z GPU vyžadovat platný uložený stav a vstupní deník. Neaplikovat staré impulsy znovu.
- Při nedostatku výkonu nejprve snížit kosmetické efekty, potom zmenšit oblast v potvrzeném okamžiku. Nakonec nabídnout pomalejší simulovaný čas s ukazatelem nebo návrat na obnovitelný profil. Nesmí se zahazovat fyzikální kroky ani improvizovaně přepisovat objem.

## 8. Tělesa, obraz, obnova a vydání

**Tělesa.** Na každém fyzikálním podkroku vyčíslit tlak, smyk a moment kolem těžiště. Doručit Chaos součet impulsů za jeho interval právě jednou. Opačnou reakci sledovat ve vodě. Vyloučit souběh se starým `SampleHull` a jiným vztlakem. Při nestabilitě lehkého tělesa přidat vnitřní iterace s konvergencí nebo odmítnout daný režim. U auta nejdřív zachovat dosavadní pasivní odečet kol. Skutečné jízdní síly přidat podle E09.

**Obraz a zvuk.** Vodní síť generovat z rekonstruovaného rozhraní. Vizuální vyhlazení nesmí spojit oddělené proudy nebo překročit stěnu. Na přechodu vlastnictví odstranit překryv obou sítí a napojit okraje. Absorpci řídit délkou průchodu vodou, přidat lom, odrazy, stín a podvodní zákal. Pěnu napájet energií dopadu, smykem a provzdušněním. Fyzická kapka nese vlastní hmotnost, Niagara zobrazuje pouze kopii události. Zvuk vázat na průtok a dopad podle ID. Záběry nádrž, výpust, brod a celek porovnat ve stejném čase. Fotorealismus vyžaduje vedle fyziky také kontrolu materiálů, vegetace a osvětlení při pohybu kamery.

**Obnova.** Nová obálka se samostatnou signaturou, verzemi bloků, kontrolním součtem a limity počtů. Uložit pouze potvrzený společný čas, ID světa a mapy, vlastnictví, geometrii a její revizi, α, rychlosti, potřebnou historii integrátoru, tělesa, rezervace, zdroje, seed a poslední vydaná ID. Odvoditelné pracovní buffery přepočítat. Při deterministické obnově uložit i počáteční odhad tlaku, pokud ovlivňuje výsledek. Načítat do dočasného světa. Původní `Valley` v1 a `Region` v2 otevřít v původním režimu, převod do 3D nabídnout až po kontrole slučitelnosti. Původní soubor zachovat.

**Provoz.** Každý požadavek na sloučení má rychlé CTest na Windows/Linux a test změněné fyziky. Každou noc konvergence, 60s bilance a kontrola uložených stavů mezi platformami. Na PC s UE před vydáním spustit základní zkoušku funkčnosti, automatický průlet, měření GPU, balíček a nový projekt bez Lab. Verze podkladů, licenční údaje a závislosti přibalit k materiálům. Pokud plugin potřebuje sdílený obsah, zapnout `CanContainContent` a cesty přes `/FluidJenda/`. Alternativně dodat ukázku jako výslovně volitelný projekt.

**Předání verze.** Uložit manifest vstupů a hardwaru, CSV měrek a bilancí, výsledky testů, nejhorší odchylku, snímky stejných kamer a známá omezení pod `docs/protokoly`. Rozlišit prošlo, selhalo a neověřeno. Předvolený režim zůstává `Flow2D` do splnění odpovídajících testů. Při regresi vypnout nový režim a načíst poslední kompatibilní stav. Nikdy automaticky nezahodit prostorový stav, který nelze převést.

### Co naváže na první vydání

1. **Turbulence a jemné kapky.** Změřit útlum víru a energetické spektrum na třech sítích. Porovnat fyzikální viskozitu a model podmřížkových vírů. Přidat povrchové napětí s Laplaceovým testem a vlastním omezením kroku.
2. **Směsi a teplo.** Zavést samostatná pole hmotnosti složek a entalpie, konzervativní tok a převod, pak vazbu hustoty a viskozity na složení a teplotu. Zopakovat v62 a v63 v prostorové nádrži. Dokud neprojde bilance každé složky, převod odmítat.
3. **Vzduch, síťová hra a další platformy.** Pro stlačitelné kapsy samostatná přejímka tlaků a energie. Pro multiplayer navrhnout autoritu a režim obnovy až po testech determinismu. macOS a další GPU schválit jednotlivě podle T15.
