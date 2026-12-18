# FluidJenda · Implementační plán v58 až v64

**[Dopad v58](protokoly/Dopad-v58.md), [tělesa v59](protokoly/Telesa-v59.md), [obnova a výkon v60](protokoly/Provoz-v60.md), [přepad v61](protokoly/Prepad-v61.md), [směsi v62](protokoly/Smesi-v62.md), [teplo v63](protokoly/Teplo-v63.md) a [zvuk v64](protokoly/Zvuk-v64.md) mají výsledky ze samostatného jádra.** Přednost má [první sestavení UE5](Start-UE5-v64.md). Bez enginu lze ověřovat kalibraci směsí a poslechnout [sedm pokusů](#v64). Cílem zůstává jeden přenositelný plugin pro různé hry.

Tento dokument rozpracovává [hlavní plán](Implementacni-plan.md). Čísla v58 až v64 označují navržené verze. E01 až E13 zůstávají etapami celého projektu. Otevřená políčka jsou plánovaná práce. Návrhy názvů nových typů, rozměrů pokusů a mezí níže slouží jako výchozí zadání. Změnu meze zdůvodnit v protokolu a uvést výsledek podle obou mezí.

## Pořadí práce

| Verze | Co bude možné předvést | Na co navazuje | Priorita |
|---|---|---|---|
| [v58](#v58) | Dopad částic, odraz vln a pohyb plováku ve společné nádrži | Přenos z v23, vlny z v57 | Nejvyšší |
| [v59](#v59) | Kámen vytlačí vodu, předmět vrátí vlnu, loď zanechá brázdu | v58, částicová tělesa, E05 a E09 | Nejvyšší |
| [v60](#v60) | Stejný dotaz ve hře a v jádře, obnova stavu, měření výkonu, Windows CI | Základ už od v57, přejímka také s v58 a v59. E04–E06 | Nejvyšší |
| [v61](#v61) | Přepad, vodní tříšť, pěna a vystupující bubliny | Události v58–59, rozpočty a ukládání v60. E05 | Vysoká |
| [v62](#v62) | Voda s olejem a voda s medem v oddělených pokusech | Bilance v58, síly v59, materiály a uložení v60 | Vysoká |
| [v63](#v63) | Přenos tepla, led, tání, odpařování, pára a kondenzace | Hmotnosti složek v62, přenosy a ukládání v60. E07 a E10 | Střední |
| [v64](#v64) | Zvuk podle dopadu, průtoku, povrchu a ponoření posluchače | Události od v58, dotazy v60, volitelné zdroje v61–63. E05 | Střední |

**Co dělat hned.** Sestavit projekt ve Windows, ověřit Údolí, zopakovat měření v58 a v59 v UE5 a připravit adaptér 59.5. Změřit zvukovou cestu v64. Zkontrolovat nejistotu času oddělení v62 na další síti.

**Jakmile je k dispozici PC s UE5, má přednost [první sestavení](#ue).** Každou část evidovat samostatně jako ověřenou v jádře, v editoru a v zabalené hře. Dokud některé ověření chybí, uvést to u vydání.

<a id="ue"></a>

## První sestavení na Windows

- [ ] **UE.1** Zapsat verze Windows, UE, Visual Studia, MSVC, SDK, CPU, GPU, ovladače a RAM. V čistém pracovním adresáři začít známou verzí v57 podle [návodu](Start-UE5-v57.md). V PowerShellu v kořeni spustit níže uvedený příkaz. Při více instalacích použít parametr `-UnrealRoot`.

```powershell
.\Tools\Start-FluidJenda.ps1 -Play
```

- [ ] **UE.2** Ověřit Unreal Header Tool, sestavení editoru, návratový kód 0 a `FluidJendaSmoke PASS` v novém `Saved/Logs/Smoke-*.log`. V Údolí postupně provést P, K, F, L, G. Porovnat průběh po načtení, měrky a rozhodnutí tras. Zopakovat na aktuálním vývojovém commitu. Při selhání uložit první chybu, celý log a nejmenší reprodukci.
- [ ] **UE.3** Po úspěchu přidat do hostitelského projektu samostatnou mapu nádrže s měřicími body, přepínačem vln a zobrazením času vzorku. Porovnat dotaz C++, Blueprint a vykreslený povrch ve stejném fyzikálním kroku. První pokus bez interpolace, potom s doloženým časovým posunem.
- [ ] **UE.4** Po změnách integrace zopakovat automatizaci `FluidJenda`, spustit `.\Tools\Start-FluidJenda.ps1 -Package` a otevřít výslednou hru z `build/Win64` bez editoru. Ověřit načtení map, assetů, uložení i zvuk. Přenést plugin do druhého čistého projektu bez závislosti na Údolí a vozidlech.

<a id="smlouva"></a>

## Společný návrh a důkazy

Výpočty a jednotkové testy patří do [FluidJendaCore](../Plugins/FluidJenda/Source/FluidJendaCore), převody a Blueprinty do [FluidJendaRuntime](../Plugins/FluidJenda/Source/FluidJendaRuntime). Obsah pokusů patří do laboratoře. Nové zdroje jádra přidat také do [CMake](../CMakeLists.txt). Render, Niagara a MetaSounds odebírají potvrzený stav. Jejich vypnutí nesmí změnit rozhodnutí hry. Výchozí profil staré mapy ponechá rozšíření vypnutá.

| Údaj | Kdo ho mění | Co předává dál |
|---|---|---|
| Objem a hmotnost | Každá dávka má jednoho vlastníka. Je buď v mřížce, částicích, nádobě, na cestě, v ledu nebo v páře. | Záznam změny vlastníka se stejnou odepsanou a připsanou hmotností. Pohled na částice uvnitř nádoby se nezapočte podruhé. |
| Základní hladina a proud | `Flow` nebo lokální 3D řešič podle oblasti | Dno, hloubka, tok a čas. Vytlačený prostor tělesa není nová voda. |
| Vlnění | `SurfaceWaves` v podporované oblasti | Výchylka s nulovým průměrem, sklon, svislá rychlost a energie. Vlnu nezapisovat jako přítok. |
| Pohyb těles | Buď výpočet jádra, nebo Chaos pro dané těleso | Poloha, rychlosti, impulz, moment a práce. Každou sílu aplikovat právě jednou. |
| Materiál a teplo | Od v62 hmotnosti složek, od v63 též entalpie a skupenství | Vlastnosti platné pro danou vrstvu a čas. Hmotnost je rozhodující při změně hustoty. |
| Prezentace | Render, částicové efekty, zvuk | Pouze čtení snímků a událostí. Ozdobná kapka nemůže znovu dopadnout jako fyzikální částice. |

**Pořadí jednoho kroku.** Dodržet [postup E01–E04](Implementacni-plan.md#krok). Ze stejné revize načíst vstupy a meze kroku. V dočasném stavu spočítat kontakty, přenosy, síly, základní proud, vlny a případně výměnu složek a tepla. Sjednotit čas dílčích kroků. Zkontrolovat bilanci, konečnost hodnot, platnost materiálů a stav těles. Teprve poté potvrdit celek, publikovat snímek a události. Odmítnutí vrátí také pořadí vstupů a stav generátoru náhodných čísel. Opakování kroku nesmí vytvořit druhý zvuk ani druhou dávku vody.

**Záznam události.** Ukládat ID světa, oblasti, vrstvy a zdroje, číslo kroku a pořadí v něm, fyzikální čas, druh, polohu, normálu, materiál, přenesenou hmotnost, relativní rychlost, impulz a dostupnou energii. U průběžných dějů také dobu a průtok. V jádře používat SI a `double`. Převody cm, sil a momentů otestovat na hranici UE. Do jádra neukládat odkazy na objekty enginu.

### Výchozí meze přejímky

| ID | Ověření | Navržená podmínka |
|---|---|---|
| B1 | Uzavřená malá scéna | Po každém přenosu a po 60 s rozdíl hmotnosti každé zachovávané složky nejvýše větší z 10⁻⁹ kg a 10⁻⁶ její počáteční hmotnosti včetně přítoků. U vody se stálou hustotou přepočítat i objem. |
| B2 | Impulz a moment | U izolovaného páru součet změn po odečtení vnějších impulzů do 10⁻⁶ součtu velikostí s absolutní mezí 10⁻⁹ N·s, u momentu 10⁻⁹ N·m·s. Zahrnout podpory, stěny, pohon i gravitaci. |
| B3 | Energie | U jednoho převodu nesmí čistý přírůstek překročit dostupnou práci o více než větší z 10⁻¹² J a 10⁻⁶ vstupní energie. U uzavřeného pasivního pokusu bez buzení žádný soustavný růst, po 60 s nejvýše +0,1 % nad počáteční energii měřenou vůči rovnováze. Vykázat fyzikální a numerický útlum zvlášť. |
| B4 | Opakování a obnova | Stejné vstupy, stejný sestavený program a pevný krok při 30, 60 a 120 FPS. Shodná posloupnost událostí a rozhodnutí, časy do jednoho kroku, po obnově znovu B1–B3. |
| B5 | Odolnost | Žádná záporná hmotnost či hloubka, NaN, nekonečno nebo průsak uzavřenou stěnou. Chybný přenos nezmění stav ani výstupní události. Neplatný soubor nepřepíše rozehranou hru. |

Pro větší mapy platí také původní [T01–T22](Implementacni-plan.md#testy). U otevřené oblasti započíst zdroje, odtoky a toky přes hranice. U směsi hodnotit odděleně složky, při změně skupenství součet téže látky ve všech fázích. K důkazu přesnosti doplnit analytické řešení nebo fyzické měření. Shoda s Blenderem ověřuje přenos geometrie.

<a id="v58"></a>

## v58 · Dopad částic na hladinu

**Výsledek.** V jedné scéně uvidíme pád vody, kruhy, odraz od stěn a svislou odezvu plováku. [Přenos v23](protokoly/Prenos-v23.md) už převádí objem a vodorovnou hybnost. [Vlny v57](protokoly/Vlny-v57.md) přijímají zadaný impulz. Nyní vznikne impulz z konkrétního dopadu.

- [x] **58.1** V `Tests/Core/SurfaceExchangeTests.cpp` zachytit dnešní chování. Připravit nádrž 0,90 × 0,60 m, voda 0,12 m, síť 90 × 60, bez větru a odtoku. Začít s 1 ml vody, poté dávka 10 ml rozložená v prostoru a čase. Vypustit z klidu 5 a 20 cm nad hladinou. Přidat běh bez dopadu, s nulovou svislou rychlostí a se šikmým dopadem.
- [x] **58.2** Rozšířit [SurfaceExchange](../Plugins/FluidJenda/Source/FluidJendaCore/Private/SurfaceExchange.cpp). Při přípravě `Land` vytvořit lokální záznamy dopadů před odstraněním částic. Dosavadní souhrnný `ExchangeReceipt` zachovat. V jedné buňce lze dávky seskupit, dva vzdálené zásahy musí založit dvě centra vln. Kontakt detekovat proti hladině platné pro stejný krok, použít relativní normálovou rychlost a vyloučit části stále uvnitř nádoby.
- [x] **58.3** Nejprve přenést hmotnost a vodorovnou hybnost. Zbývající dostupnou energii určit z rozdílu kinetické a polohové energie před a po převodu včetně práce vnějších sil. Nezapočítat znovu vlnění, které už vytvořila změna objemu v `Flow`. Pro první běh oddělit rovnoměrné zvýšení hladiny od výchylek v uzavřené nádrži. Potom porovnat s lokálním přenosem a vymezit společné vlnové délky obou metod.
- [x] **58.4** Převést dopad směrem dolů na kladný tlakový impulz pro [SurfaceWaves](../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/SurfaceWaves.h). Poloměr odvodit ze stopy dopadu a rozlišení. Omezovat změnu `EnergyJ()` celé dávky vůči stavu těsně před nárazem, včetně interference s již existující vlnou. Při překročení rozpočtu zmenšit společný koeficient buzení. Střední svislou reakci evidovat vůči podložce. Módy s nulovým průměrem nenesou celkovou svislou hybnost dopadající vody.
- [x] **58.5** Zpřístupnit společný odečet hladiny a zapojit stávající jednosměrný plovák z `Lab/Waves/Run.cpp`. Začít na rovném dně bez vnitřních stěn. U sucha, nepropojených oblastí, složitého dna, příliš velké výchylky nebo nepodporované hloubky použít původní režim a zaznamenat důvod. Vlny nesmějí vytvořit vodu na suché straně zdi.
- [x] **58.6** Připravit `Lab/Impact`, záznam C++ pro Blender, video a přehrávač s přepínači základní hladina, vlny, součet a bilance. Očíslovat dopady, vykreslit měrky v místě zásahu, u stěny a u plováku.
- [ ] **58.6 UE** V UE zopakovat shodné vstupy na malé mapě podle UE.3.

[Výsledky v58](protokoly/Dopad-v58.md) · [Laboratoř](../Lab/Impact/README.md) · [Testy obou platforem](https://github.com/JendaNDT/FluidJenda/actions/runs/50367006214)

**Převzetí v58.** Po 1 ml je přírůstek střední hladiny 0,000001 m³ / 0,54 m², tedy přibližně 1,85 µm. Pro 10 ml je desetkrát větší. Zkontrolovat z přesných dat před kvantováním. Ověřit B1–B5, jediné odstranění částice, nulové dodatečné buzení při nulovém nárazu, oddělené zásahy a správný odraz. V režimu bez vln zopakovat v23, při přímém buzení v57. Porovnat poloviční časový krok a dvojnásobný počet módů, uvést rozdíl maxima a času první vlny. Výstupem bude `docs/protokoly/Dopad-v58.md`.

<a id="v59"></a>

## v59 · Obousměrná vazba vody a těles

**Výsledek.** Uvolněný plovák sám vyvolá vlnění. Potopený kámen, obtékaná překážka a pohybující se trup předají vodě měřitelný impulz. Využít existující `Immersion`, `OpenVessel`, `FreeVessel` a [zkoušky volného pohybu](protokoly/Volnost-v29.md).

- [x] **59.1** Začít vedeným svislým plovákem. Ze stejné stopy odvodit ponoření, vztlak, odpor z relativní rychlosti a protisílu na kapalinu. Statický vztlak vyvážit tlakem, pouze změna působení budí vlnu. Integrovat práci obou stran přes stejný interval. Při nestabilitě zmenšit krok nebo iterovat vazbu před potvrzením.
- [x] **59.2** Přidat náklon a volný pohyb v šesti stupních volnosti. Rozdělit povrch na vzorky se známou plochou a ramenem k těžišti. Síly a momenty počítat ze stejného kontaktu. V částicové oblasti nepřidávat druhý analytický vztlak k již vyřešené tlakové reakci.
- [x] **59.3** Zavést vytlačený objem jako změnu dostupného prostoru. Při vstupu přemístit vodu do dosažitelných buněk, při výstupu vrátit kapacitu. Ponořená překážka zmenší průtočný průřez. Ošetřit přeplnění, uvíznutí u stěny a rychlý průchod hladinou mezi kroky.
- [x] **59.4** Ověřit pevný kámen v proudu, volný pád koule a tažený trup. U lodě nejprve předepsat rychlost a měřit práci pohonu, poté odpojit tah. Porovnat klid, dvě rychlosti, opačný směr a různé hloubky. Měřit příďovou vlnu, průběh brázdy za zádí, odpor a pohyb druhé plovoucí bedny. Rozlišit vlny od pouhé stopy pěny.
- [ ] **59.5** Po ověření v jádře přidat adaptér pro Chaos. Synchronizovat fyzikální podkroky, předat polohu a rychlost z jednoho okamžiku a použít impulz pouze na odpovědném tělese. Otestovat uspání, probuzení, změnu vlastníka a odstranění aktéra.

[Měření v59](protokoly/Telesa-v59.md) · [Laboratoř](../Lab/Bodies/README.md). Vedená tělesa používají modální pole. Volná rotace je ověřena samostatně v částicích. Pevnou překážku lze vložit a vyjmout v klidné vodě. Volný trup se šesti stupni volnosti v modálním poli a přemisťování překážky v proudící vodě zůstávají otevřené.

**Převzetí v59.** U hranolu s poloviční hustotou vody má být v klidu ponořena polovina objemu s navrženou chybou do 2 procentních bodů. U plně ponořené koule v uzavřené nádrži odpovídá vzestup hladiny objemu koule dělenému plochou nádrže do 2 %. Zopakovat na dvou rozlišeních. B1–B5 a 60 s bez samovolného rozkmitání. Bez pohybu nevzniká brázda, po obrácení tahu v souměrné scéně se prohodí měrky. Porovnat v58 se zapnutou a vypnutou zpětnou vazbou. Uložit síly, momenty, práci a záznam v `docs/protokoly/Telesa-v59.md`.

<a id="v60"></a>

## v60 · Windows, dotazy, ukládání a výkon

**Výsledek.** Ze stejného místa a času přečte hra i diagnostika stejnou hladinu. Uloženou vlnu lze obnovit uprostřed pohybu. Výchozí profil výkonu vychází z měření na pojmenovaném počítači.

- [x] **60.1** Přidat `.github/workflows/core.yml` pro push, pull request a ruční spuštění. Matice Windows x64 s MSVC a Linux s GCC. Instalovat Python, ověřit CMake a spustit [Tools/verify.py](../Tools/verify.py) z čistého stažení. Sledovat i seznam registrovaných testů, aby vynechaný nástroj tiše nesnížil pokrytí. Při chybě připojit výpis CTest, verze a reprodukci. Sanitizéry, dlouhé běhy a web spouštět zvlášť. UE ověřovat jen na stroji s odpovídající instalací.
- [x] **60.2** Nad `SampleFlow` a `SurfaceWaves::Sample` zavést složený odečet. Vrátit oblast, vrstvu, stav, revizi, čas, stáří, dno, základní výšku, výchylku, výslednou výšku, hloubku, normálu, vodorovný proud, svislou rychlost hladiny, ID materiálu, hustotu, viskozitu a tlak u dna. Odlišit rychlost hladiny od pohybu částic pod ní. Zachovat význam hydrostatického přetlaku. Zpřístupnit jednotlivé i dávkové dotazy.
- [x] **60.3** Zachovat původní [SampleWater](../Plugins/FluidJenda/Source/FluidJendaRuntime/Public/FluidJendaSubsystem.h) a přidat rozšířený výsledek pro C++ a Blueprinty. Rozlišit `Invalid`, `Outside`, `Stale`, `Dry`, `Wet` a příznaky dostupných složek. Podporovat výslovný výběr základní nebo zvlněné hladiny. Rozhodnutí o průjezdu musí zachovat dosavadní profil. Nevzorkovat skrz stěnu ani mezi mostem a korytem.
- [x] **60.4** Přidat verzované bloky stavu po vzoru [Checkpoint.cpp](../Source/FluidJendaLab/Private/Checkpoint.cpp). Uložit konfiguraci, čas, výšky a rychlosti módů, aktivní částice, tělesa, přenosy na cestě, pořadí a poslední potvrzené události, stav zdrojů, generátoru a úrovně detailu. Zachovat načtení Údolí formátu 1 bez doplňkových vln. Kontrolovat délky, meze, kontrolní součet a kompatibilitu mapy. Obnovit nejprve do dočasného stavu a po kontrole vyměnit celek.
- [x] **60.5** Rozšířit `CpuBaseline` o počet módů, částic, těles a dotazů. Měřit odděleně výpočet, vzorkování, kopírování, čekání, počet alokací, špičku paměti a velikost uložené hry. Připravit značky pro Unreal Insights. Dodržet [metodiku E06](Implementacni-plan.md#e06) včetně tří běhů po 120 s po zahřátí, mediánu, P95, P99 a nejhoršího snímku. Přidat 30 minut opakovaného založení, uložení a zrušení oblasti.
- [x] **60.6** Nejprve přepínat pouze hustotu vykreslení a četnost vzdálených efektů. Potom zkusit fyzikální detail s hysterezí vzdálenosti. Při omezení módů zachovat dlouhé vlny a zaznamenat energii odstraněných módů. Při změně mřížky konzervativně převést zásoby a tok. Na hranici oblasti nedovolit dvojí vlastnictví částic. Při neúspěchu zůstat na starém stavu. Ověřeno v omezeném rozsahu ploché uzavřené nádrže.
- [ ] **60.7 · UE5** Sestavit moduly a ověřit uzly Blueprintů, propojení s herním světem, zdi, měrky a geometrii. Dokončit T14 a T20 s grafikou.
- [ ] **60.8 · Cílový PC** V Unreal Insights změřit CPU, vykreslení a časy GPU podle E06. Zopakovat test životnosti objektů enginu. T15 pro GPU a macOS zůstává otevřený. GPU prototyp zařadit podle měření.

**Převzetí v60.** Zelené obě větve CI, seznam testů proti v57 (177 v referenčním běhu) s vysvětlením rozdílů. T09, T13–T15, T19, T20 a B1–B5. Uložit před dopadem, při šíření i těsně před odrazem. Po dalších 60 s srovnat fázi, výšku, rychlost, polohu těles a ID událostí se souvislým během. Na stejné platformě navržená odchylka výšky na měrkách do 0,1 mm, při porovnání geometrie UE na vrcholech do 1 mm bez kosmetických vln. Sto přepnutí detailu bez skoku bilance. Žádné přibývající živé objekty po zrušení scény. Na cílovém PC posoudit 60 FPS a orientační cíle E06 do 2 ms GPU a 1 ms CPU pro obsluhu vody. Samostatnou fyziku CPU vykázat zvlášť. Zapsat dosažitelný rozsah a odkazy na logy do `docs/protokoly/Provoz-v60.md`.

<a id="v61"></a>

## v61 · Pěna, bubliny a provzdušnění

**Výsledek.** Hráč sleduje souvislý proud přes hranu, jeho rozpad na kapky, dopad do tůně, vystupující bubliny a pěnu odnášenou proudem.

- [x] **61.1** Odvodit intenzitu vzniku pěny z energie dopadu, relativní rychlosti, místního smyku a přepadu. Zachytit zdroj, polohu, čas a dobu trvání. Oddělit práh vzniku a zániku. Při klidu a pouhém pohybu kamery nový zdroj nevznikne.
- [x] **61.2** Vést množství pěny na ploše, přenášet je proudem v propojené mokré vrstvě. Omezit pokrytí na 0–1 a evidovat nasycení. Po vypnutí zdroje tlumit exponenciálně s nastavitelným poločasem podle kapaliny. Vyřešit zánik u vyschlé buňky a zachování při změně rozlišení.
- [x] **61.3** Pod přepadem vytvářet vzorky unášeného vzduchu s velikostí, hloubkou a rychlostí výstupu vůči proudu. Při dosažení hladiny převést část do povrchové pěny. Z místní koncentrace odvodit zesvětlení a zákal. První verze sleduje vizuální provzdušnění. Změnu hustoty směsi voda–vzduch zapnout až s ověřeným objemovým modelem.
- [x] **61.4** Pro skutečný výtok převést odepsaný objem do lokálních částic. Rozpad proudu měřit podle souvislosti částic a rozlišení, využít povrchové napětí a viskozitu. Vrátit vodu přes v58. Drobné optické kapičky pod rozlišením generovat bez hmotnosti a bez dalšího impulzu.
- [x] **61.5** V Blenderu porovnat boční řez a pohled shora. Připravit adaptér UE pro materiál a Niagaru a souhrnný limit efektů pro potvrzené události. Při přetížení nejprve omezit kosmetické částice. Uložit fyzikální dávky na cestě i pole pěny, krátké vizuální stopy lze po načtení znovu vytvořit.

- [ ] **61.6 · UE5** Sestavit [komponentu](Start-UE5-v61.md), vytvořit materiál a Niagara System, nasadit je na mapu nádrže a ověřit vzhled, limity, úklid a výkon při hraní i v zabalené hře.

[Výsledky v61](protokoly/Prepad-v61.md) · [Laboratoř](../Lab/Spillway/README.md). Průtok této zkoušky je předepsaný. Optický model vzduchu zatím nemění hustotu kapaliny.

**Převzetí v61.** V klidné nádrži 60 s bez nových efektů. V proudu 0,2 m/s posun těžiště pěny za 5 s o 1 m s tolerancí jedné buňky bez odrazu. Po dvou poločasech bez zdroje zbývá 25 % původní pěny s tolerancí 1 procentního bodu. V klidné vodě při předepsaném výstupu 0,1 m/s z hloubky 0,3 m dorazí bublina za 3 s s odchylkou jednoho kroku. Porovnat dvě rozlišení přepadu, návrat vody a výsledek s vypnutou grafikou podle T14 a B1. Uložit do `docs/protokoly/Prepad-v61.md`.

<a id="v62"></a>

## v62 · Více kapalin a rozpuštěné složky

**Výsledek.** První pokus ukáže olej nad vodou po promíchání. Druhý ukáže postupné rozpouštění medu ve vodě. Každý musí projít samostatně, než se povolí další kombinace.

- [x] **62.1** Navázat na [FluidMaterial a FluidInteraction](../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/FluidMaterial.h) a [materiálový plán](Implementacni-plan.md#materiály-kapalin-a-další-vývoj). Uchovat výchozí zákaz přímého převodu odlišných materiálů. Přidat výslovně povolené páry, parametry rozhraní, hmotnost každé složky, referenční teplotu a zdroj dat. U neznámé dvojice vrátit důvod bez změny stavu.
- [x] **62.2** V malé 3D nádrži zavést pro vodu a olej dvě nesmísitelné fáze, společnou tlakovou korekci, rozdílnou hustotu a viskozitu, symetrické síly na rozhraní a samostatné mezifázové napětí. U stěn zohlednit smáčení. Sledovat tloušťku vrstvy, velikost kapek a falešné proudy na klidném rozhraní.
- [x] **62.3** U částečně ponořeného tělesa určit objem v každé fázi a ověřit součet vztlaku. Otestovat převrácené vrstvy, rozvíření pohybem nádoby a následné oddělení bez přidaného emulgátoru. Při příliš tenké vrstvě ohlásit nedostatečné rozlišení, neodstranit její hmotnost.
- [x] **62.4** Pro vodu s medem přenášet hmotnost vody a rozpuštěné složky. Zahrnout uvolňování z nerozpuštěné části, proudění a omezenou difuzi. Z koncentrace a teploty získat hustotu a viskozitu z tabulky s vyznačeným intervalem platnosti. Než bude v63, použít pevnou referenční teplotu. Zkoušet klid, zamíchání, čisté koncové stavy a nehomogenní směs.
- [x] **62.5** Rozšířit odečet, uložení a převod 2D–3D o složení a vrstvu. Před přechodem na jednodušší model prokázat zachování hmotností, hybnosti a pořadí vrstev. Jinak převod odmítnout a ponechat původní oblast aktivní. Při migraci z v57 ponechat čistou vodu. Starší čtečka musí odmítnout neznámou směs bez přepsání dat.
- [x] **62.6 · Jádro a Blender** Připravit vzhled vrstev a rozhraní v Blenderu a předání parametrů pro UE. Index lomu, absorpci, rozptyl a barvu vázat na materiál, koncentraci a délku dráhy paprsku. Při ponoření kamery zvolit správné prostředí. Porovnat referenční tyčku přes rozhraní, čirou vodu, olej a několik koncentrací medu.
- [ ] **62.6 · UE5** Sestavit [komponentu](Start-UE5-v62.md), připravit materiál, porovnat tyčku přes rozhraní a zkontrolovat dráhu světla při pohybu kamery.
- [ ] **Kalibrace** Ověřit čas oddělení na další síti a proti měření, zkontrolovat zbytkové kapky po zatřesení a numerickou difuzi roztoku.

[Výsledky v62](protokoly/Smesi-v62.md) · [Laboratoř](../Lab/Mixtures/README.md). Převod vrstev podporujeme jen při nulové hybnosti. Protokol rozlišuje mez hmotnosti, ustálení a rovnoměrnost směsi.

**Převzetí v62.** V nádrži 10 × 10 cm použít 500 ml vody a 200 ml oleje. Teoretické výšky vrstev po oddělení jsou 5 a 2 cm. Měřit mimo meniskus s tolerancí jedné rozteče, tenčí vrstvu rozlišit nejméně osmi roztečemi. Na dvou sítích vykázat čas ustálení, zbytkovou rychlost a vzájemné pronikání fází. Těleso na rozhraní porovnat s `g Σ(ρᵢ Vᵢ)` do 5 % bez kapilárních sil. U 300 g vody a 100 g modelové rozpustné složky má homogenní směs hmotnostní zlomek 0,25. Ověřit rozsah 0–1, B1 pro obě složky, pokles rozptylu koncentrace a analytický difuzní pokus. U reálného medu započítat jeho počáteční obsah vody. Objem roztoku odvodit z hustoty. Doložit meze materiálových dat, migraci uložení a B4–B5 v `docs/protokoly/Smesi-v62.md`.

<a id="v63"></a>

## v63 · Teplota a změny skupenství

**Výsledek.** Voda se ohřeje od tělesa, při ochlazení vytvoří led a po dodání tepla znovu roztaje. V uzavřené komoře se část vody odpaří, zkondenzuje na chladném víku a vrátí se do nádrže.

- [x] **63.1** Přidat entalpii v joulech se společným referenčním stavem. U materiálu uložit měrnou tepelnou kapacitu, vodivost, skupenská tepla, závislosti hustoty a viskozity na teplotě a podporovaný rozsah tlaku. Začít čistou vodou při určeném tlaku. V jádře používat kelviny, v rozhraní uvádět jednotku. Starší stav dostane dokumentovanou výchozí teplotu.
- [x] **63.2** Přenášet entalpii spolu s hmotou. Vedení přes společnou plochu odepsat jedné straně a připsat druhé, včetně tělesa s vlastní tepelnou kapacitou. Evidovat okolí, ohřívač a případné teplo z disipace. Omezit krok podle stability vedení tepla nebo použít ověřený implicitní krok. Znovu vyhodnotit viskozitu a stabilitu po změně teploty.
- [x] **63.3** Určit podíl ledu z entalpie a skupenského tepla. Sledovat tloušťku, proměnu objemu, vytlačení vody, uzavírání průtoku a změnu dostupné volné hladiny pro vlnění. Při tání obnovit průřez a vrátit kapalnou hmotu. Předat stav povrchu etapě [E10](Implementacni-plan.md#e10). Mechanickou únosnost ledu nepředpokládat ze samotného zamrznutí.
- [x] **63.4** Oddělit povrchové odpařování podle teploty a vlhkosti od varu při daném tlaku. Omezit přechod hmotou a energií. Přidat zásobu vodní páry v plynném prostoru, přesun, kondenzaci na chladnější ploše, uvolnění tepla a návrat kondenzátu přes v58. V otevřeném prostoru vykázat únik páry jako odtok hmoty a entalpie. Kondenzované kapky odlišit od neviditelné páry.
- [x] **63.5** Napojit změny skupenství na dotazy, ukládání, materiály a zvukové události. U směsí sledovat, která složka odchází. Neodpařovat rozpuštěnou složku jako vodu. Neznámé fázové vlastnosti vrátit jako nepodporované. Ověřit zrychlený čas a přechod mezi úrovněmi detailu.
- [x] **63.4 · Mlha** Odvodit útlum viditelného světla od kondenzovaných kapek v horní zóně. Vykreslení v UE5 zbývá ověřit.
- [ ] **63.5 · UE5** Sestavit [komponentu](Start-UE5-v63.md), ověřit přenos do materiálu a zvukových událostí, napojit zimní povrch v krajině a ověřit výkon.

[Výsledky v63](protokoly/Teplo-v63.md) · [Laboratoř](../Lab/Thermal/README.md). Dvě zóny páry a jedna teplota nádrže při 101 325 Pa. Úroveň detailu mění četnost zobrazení. Prostorový přenos tepla a mechanika ledu zůstávají otevřené.

**Převzetí v63.** Ve dvou izolovaných stejně hmotných dávkách vody s konstantní tepelnou kapacitou při 10 a 30 °C získat 20 °C ± 0,1 °C. U ledu na bodu tání musí dodání poloviny energie potřebné k roztání převést polovinu hmotnosti s tolerancí 1 procentního bodu. V uzavřené komoře zopakovat deset cyklů změny skupenství. Zkontrolovat B1, nezáporné podíly s jednotkovým součtem a odchylku tepelné bilance do 0,1 % součtu absolutních přenesených tepel, při nulovém toku do 10⁻⁶ J. U otevřené komory vykázat rozdíl v odtocích. Ověřit dvě hodnoty viskozity proti vstupní tabulce a obnovu stavu uprostřed tání. Výsledky a rozsah kalibrace uvést v `docs/protokoly/Teplo-v63.md`.

<a id="v64"></a>

## v64 · Zvuk vody a MetaSounds

**Výsledek.** Z jednoho záznamu fyziky získáme opakovatelnou časovou osu zvuků. V UE posluchač přejde z břehu do proudu a pod hladinu. Spouštění zvuku lze vypnout bez zásahu do fyziky.

- [x] **64.1 · C++** Přidat v Runtime odběr potvrzených událostí a stavů z [jednotného kroku](#smlouva). Oddělit jednorázové nárazy od trvajících zdrojů. Třídit podle času, polohy, vrstvy a typu. Deduplikovat podle ID, spojit shluk kapek do lokálního zdroje, omezit počet hlasů podle významu a vzdálenosti.
- [x] **64.2 · Laboratoř** Připravit laboratorní záznamy všech dějů podle tabulky. Předávat fyzikální veličiny a jejich rozsah, převod na hlasitost, barvu a výšku zvuku ladit v datech. U trvajících zdrojů použít vyhlazení, oddělené meze zapnutí a vypnutí a plynulé ukončení.
- [ ] **64.3** V UE vytvořit volitelný adaptér a šablony MetaSounds. Číst pouze potvrzené kopie dat na straně zvuku. Assetům vyhradit obsah hostitelské laboratoře. Pokud budou součástí distribuce pluginu, předem upravit [deskriptor](../Plugins/FluidJenda/FluidJenda.uplugin), kde je nyní `CanContainContent=false`, a ověřit závislosti a zabalení. Dodávat jen použitelné vlastní či licencované zvukové zdroje.
- [x] **64.4 · Jádro a zdrojový adaptér** Z dotazu ve skutečné poloze posluchače určit ponoření, kapalinu a vrstvu. Při přechodu přes hladinu plynule míchat filtry a prostředí s hysterezí. Ošetřit překážky, oddělené vrstvy, zastaralý vzorek, pauzu, změnu světa a návrat z uložení. Trvající zdroje po načtení obnovit, jednorázové zvuky zpětně nepřehrávat.

| Zvuk | Spouštění a řízení | Kontrolní situace |
|---|---|---|
| Kapky | Impulz, materiál a poloha dopadu | Jedna kapka, poté hustý déšť a ticho |
| Šplouchnutí při chůzi | Kontakt chodidla s vodou, hloubka, relativní rychlost | Suchý krok, louže, stání v proudu, odchod |
| Potok | Místní průtok, sklon a turbulence odhadnutá ze změn rychlosti | Klid, průtok, přehrazení a obnovení |
| Vodopád | Průtok, výška pádu, energie dopadu, provzdušnění | Dvě výšky při stejném průtoku, poté zavření stavidla |
| Přelévání | Průtok přes okraj, materiál, místo dopadu, naplnění nádoby | Voda, olej a med při shodném pohybu, zastavení toku |
| Poslech pod hladinou | Hloubka posluchače vůči lokální hladině, druh kapaliny | Pomalý ponor, několik vln u hladiny a vynoření |

[Výsledky v64](protokoly/Zvuk-v64.md) · [Opakování](../Lab/Sound/README.md). Připraven je adaptér, šest vlastních WAV a dvě schémata zapojení. Navíc lze přehrát var z tepelné komory.

- [ ] **64.5 · Ověření UE5** [Sestavit projekt](Start-UE5-v64.md), vytvořit grafy v editoru, zkontrolovat skutečnou polohu posluchače, stínění dodané hrou, pauzu, načtení, přechod mapy, výkon a odezvu výstupu v obou režimech.

**Převzetí v64.** Jednorázový izolovaný kontakt vyvolá jednu událost. Odmítnutý krok žádnou. Ověřit shodnou stopu zdrojů při 30, 60 a 120 FPS, start do jednoho fyzikálního kroku plus změřená latence zvukové cesty. Při nárazu 1 000 kapek za sekundu dodržet navržený limit 32 současných hlasů na posluchače a vykázat počet sloučených a vynechaných událostí. Po zastavení vstupů a doběhnutí zdrojů žádný visící hlas. B4, T14 a poslech všech šesti situací v editoru i balíčku. Uložit protokol, časovou osu a ukázky v `docs/protokoly/Zvuk-v64.md`.

<a id="predani"></a>

## Jak uzavřít každou verzi

1. **Před změnou** uložit minimální scénu, počáteční stav, časované vstupy, verzi konfigurace, měrky, očekávání a meze. Vést zvlášť důkaz chování fyziky a kontroly vykreslení.
2. **Při vývoji** nejprve spustit dotčené testy a negativní případy, potom celou sadu v čistém sestavení. Pro výchozí kontrolu bez UE použít z kořene repozitáře `python3 Tools/verify.py`, na Windows `py -3 Tools/verify.py`. Benchmark spouštět zvlášť s `--benchmark`. Výchozím srovnáním je [protokol v57](protokoly/Vlny-v57.md).
3. **Před předáním** zopakovat dotčené scény při polovičním kroku a jemnějším rozlišení odděleně. Zaznamenat parametry, revizi, platformu, průběhy, nejhorší odchylku a čas, CPU, GPU, paměť a stav každé zkoušky podle [pravidel přejímky](Implementacni-plan.md#overeni). Nepoužít selhávající referenci jako důkaz, jak ukázalo [srovnání FLIP ve v56](protokoly/Makro-v56.md).
4. **Při selhání** uložit vstup těsně před první odchylkou, zastavit zveřejnění neověřené funkce jako hotové a zachovat poslední ověřený profil. Uloženou hru migrovat na kopii. Při regresi vypnout dotčené rozšíření pouze v kompatibilním stavu, aby se neztratily částice, složky či teplo. Opakovat test i s původní tolerancí.
5. **Při vydání** propojit úkoly s důkazy a aktualizovat README, START a hlavní plán. Zveřejnit protokol, vstupy, CSV, kontrolní součty a reprodukční příkazy. U viditelných změn připojit přehrávač nebo video a scénu pro Blender, u integrace také výpis UE a ověřený rozsah kompatibility. Před označením za obecně použitelný plugin provést [E13](Implementacni-plan.md#e13).

### První pracovní blok v58

- [x] Převzít testy `SurfaceExchangeTests` a `SurfaceWaveTests` jako dvě kontrolní sady. Přidat scénu 58.1 s vypnutou vazbou, měrky a časovou řadu energie.
- [x] Doplnit 58.2 a porovnat dva stejně velké zásahy v různých buňkách s dosavadním souhrnem. Ověřit odmítnutí duplicitního indexu bez vedlejšího účinku.
- [x] Připojit 58.3–58.4, změřit případ 1 ml při obou výškách pádu a teprve poté přidat dávku, odraz a plovák.
