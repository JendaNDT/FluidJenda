# Nabírání pod úhlem · v25

[Interaktivní srovnání](https://github.com/JendaNDT/FluidJenda/releases/download/v25/Naklon.html) · [Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v25/Naklon.mp4) · [Měření v CSV](naklon/summary.csv) · [Sestavení a rozhraní](../../Lab/Tilt/README.md)

**Příspěvek stěn k výpočtu hustoty snížil přeplnění svislé nádoby.** Při rozteči 10 mm jsme se stejnou geometrií naměřili 1 409 ml uvnitř bez příspěvku stěn a 1 268 ml s ním. Nádoba má objem 1 300 ml. Z pohledu síly na nádobu je část problému stále otevřená. Dalších 94 ml se drží nad otvorem a svislá síla odpovídá zátěži 1 362 g. To je asi o 62 g více, než váží plná náplň.

Všechny zde uvedené výsledky jsou ze simulace. Skutečné měření, ověření v Unreal Enginu, vazba na Chaos a výkon na fyzickém telefonu teprve přijdou.

## Jak pokus číst

Otevři stažený soubor `Naklon.html` v prohlížeči. Pohybuj posuvníkem nebo klepni na graf. Změna úhlu a rozteče zachová právě zvolený čas. **Výsledek** přejde na poslední snímek. V režimu **Pouze kontakt** je pro porovnání připravený svislý pokus se stejnou dráhou a geometrií.

- Řez uprostřed nádrže zobrazuje pás široký 30 mm. Hodnoty pod obrázkem zahrnují celou nádrž. Modré částice se pohybují v okolní vodě i mimo nádobu.
- **Zeleně** jsou středy částic mezi vnitřními stěnami, dnem a rovinou otvoru. **Oranžově** jsou středy v prodloužení vnitřních stěn nad otvorem. Když je nádoba pod vodou, jsou některé oranžové částice součástí okolní vody.
- Přerušovaná čára vychází z nejnižšího bodu vnitřního okraje. Udává nejvyšší klidnou hladinu po vytažení v ideálním případě bez povrchového napětí. Během ponoru nebo zrychlování se okamžitá náplň od této hodnoty přirozeně liší.
- **Síla vody** je průměr svislé složky reakce stěn za předchozí 1/60 s. Kladná míří nahoru. Při zvedání zatěžuje ruku navíc i vlastní hmotnost nádoby 180 g. Hodnota na displeji zahrnuje jen vodu.
- Video má oba pokusy synchronizované. Čas v obraze odpovídá času výpočtu. Přehrávání je dvakrát zpomalené.

## Co se změnilo

V [ukázce v24](Ponor-v24.md) se voda při ponoření počítá pomocí plošného modelu a průtoku přes okraj. Prostorové částice tam nastupují po vytažení. Ve v25 počítá celou nádrž od začátku do konce metoda Position Based Fluids (PBF). Okamžitá náplň vychází ze skutečných poloh částic. Žádná částice se kvůli porovnání s kapacitou nemaže ani nepřemísťuje.

1. `OpenVessel` převádí polohy částic do souřadnic nádoby. Vnější hrany používají vzdálenost středu kulové částice od nejbližšího bodu povrchu. Při náklonu by prosté rozšíření stěn o poloměr na všech osách zvětšovalo rohy. U bodů bez dotyku se ponechá původní poloha, aby převod souřadnic nevyvolal chybnou kolizi s podlahou.
2. V každé iteraci přidává `SupportAt` odhad části vyhlazovacího jádra Poly6, která zasahuje za stěnu. Pro rovinu je to integrál přes poloprostor. Záporný gradient směřuje od stěny do vody. U hran, rohů a tenkých stěn jde o aproximaci. Příspěvky vnitřních ploch se blízko rohu mohou překrývat. Vně nádoby se používá nejbližší část jejího povrchu. Samotné stěny nádrže mají v obou režimech zrcadlení.
3. `BoundaryImpulse` sčítá reakci na geometrické i tlakové korekce částic. Pro každý dílčí krok vzniká příspěvek `−m Δx / Δt`. Počítají se pouze posuny od nádoby, odděleně od vnějšího boxu a vzájemného působení částic. Průměrná síla za poslední půlsekundu dělená tíhovým zrychlením dává odhad zátěže. Rozkývání obsahu a odtékající voda ho mohou ovlivnit.
4. Výpočet `VolumeBelow` integruje průřez pod zadanou vodorovnou rovinou. `RetentionLimit` vrací geometrickou mez po vytažení. V rozsahu 0° až 45° a při použitých rozměrech vychází `1 300 − 500 tan(|úhel|)` ml. Například při 45° jde o 800 ml. Jádro umí také případ, kdy hladina protíná dno.

## Výsledky

Nádrž má rozměry 32 × 32 cm a na začátku obsahuje 20,48 l vody do výšky 20 cm. Vnitřek nádoby má rozměry 10 × 10 × 13 cm, tloušťka dna i stěn je 8 mm. Střed otvoru se po počátečních 0,3 s spustí z 38 na 17 cm za 1,4 s. Při sestupu se nádoba postupně nakloní okolo osy Y. Ve spodní poloze zůstane 0,6 s a ve stejném náklonu se vrátí za 1,4 s vzhůru. Posledních 0,8 s se nepohybuje. Dráha je předepsaná. Počítaná reakce zatím sama nemění polohu ani úhel.

### Vliv náklonu při rozteči 10 mm

Tabulka ukazuje stav v čase 4,50 s. Jedna částice představuje 1 ml vody. Zátěž vychází ze síly za posledních 0,5 s. Znaménko rozdílu porovnává vnitřní objem s klidnou mezí.

| Náklon | Klidná mez | Uvnitř | Rozdíl | Nad otvorem | Zátěž od vody |
|---:|---:|---:|---:|---:|---:|
| [0°](naklon/wall-100-0.csv) | 1 300 ml | 1 268 ml | −32 ml | 94 ml | 1 362 g |
| [15°](naklon/wall-100-15.csv) | 1 166 ml | 1 239 ml | +73 ml | 3 ml | 1 243 g |
| [30°](naklon/wall-100-30.csv) | 1 011 ml | 1 107 ml | +96 ml | 4 ml | 1 115 g |
| [45°](naklon/wall-100-45.csv) | 800 ml | 922 ml | +122 ml | 3 ml | 932 g |

Při 30° vychází při rozteči 20 mm uvnitř 1 120 ml a při 10 mm 1 107 ml. Geometrická mez je přibližně 1 011 ml. Samotné zjemnění v tomto rozsahu nestačí.

Při 45° a rozteči 20 mm jsme prodloužili klidovou fázi z 0,8 na 4,8 s. V čase 4,50 s i 8,50 s bylo uvnitř 968 ml. Na konci se ustálila také zátěž na 968 g. V tomto pokusu přetrvává rozdíl 168 ml i po delším čekání. [Celý průběh prodlouženého pokusu](naklon/settle-50-45.csv) zachycuje i dočasné pohyby částic na okraji.

### Oddělení vlivu času, geometrie a hustoty

| Svislá nádoba | Rozteč | Frekvence | Uvnitř | Nad otvorem |
|---|---:|---:|---:|---:|
| [Původní pokus v24](ponor/pbf-50.csv) | 20 mm | 240 Hz | 1 536 ml | 80 ml |
| [Stejná geometrie v24](naklon/legacy-50.csv) | 20 mm | 480 Hz | 1 544 ml | 40 ml |
| [Nový kontakt](naklon/contact-50.csv) | 20 mm | 480 Hz | 1 488 ml | 136 ml |
| [Kontakt a tlak](naklon/wall-50-0.csv) | 20 mm | 480 Hz | 1 296 ml | 16 ml |
| [Kontakt a tlak](naklon/wall-50-240.csv) | 20 mm | 240 Hz | 1 320 ml | 8 ml |
| [Původní pokus v24](ponor/pbf-100.csv) | 10 mm | 480 Hz | 1 416 ml | 106 ml |
| [Nový kontakt](naklon/contact-100.csv) | 10 mm | 480 Hz | 1 409 ml | 99 ml |
| [Kontakt a tlak](naklon/wall-100-0.csv) | 10 mm | 480 Hz | 1 268 ml | 94 ml |

Při původní geometrii a rozteči 20 mm změnilo zkrácení kroku vnitřní objem o 8 ml, tedy o jednu částici. Při rozteči 10 mm a stejném novém kontaktu zmenšilo zapnutí příspěvku stěn absolutní odchylku vnitřního objemu od 1 300 ml ze 109 na 32 ml. Odhad zátěže klesl z 1 508 g na 1 362 g. Z těchto dvou roztečí zatím nelze odvodit přesnost pro jiné nádoby ani potvrdit konvergenci.

## Kontroly a další práce

Prošlo 68 testů samostatného projektu včetně kontroly uložených dat. Pět testů nového modelu a šest testů ponoru prošlo i s kontrolou paměti a nedefinovaného chování. V Chromiu bez sítě jsme porovnali počty uvnitř a nad otvorem s CSV u všech 1 360 snímků v deseti záznamech. Ovládání jsme ověřili při šířkách 320, 360, 390, 820 a 1 280 pixelů. S upraveným jádrem prošly i webové testy v22 až v24.

Počet částic je stálý, buď 2 560 po 8 ml, nebo 20 480 po 1 ml. Při změně příslušnosti částice musí úsečka mezi jejími dvěma polohami v souřadnicích nádoby protnout otvor. Program při nesouladu zastaví běh. Tato diskrétní kontrola nevylučuje veškeré kolize, které by mohly nastat uvnitř jednoho kroku.

[Souhrn](naklon/summary.csv) obsahuje výsledky standardních běhů. [Časové řady](naklon) mají frekvenci 60 Hz. `in_count` a `out_count` jsou kumulativní počty průchodů. `inside_ml` vychází z jejich rozdílu a objemu na částici. `above_rim_ml` udává objem nad otvorem v lokálních souřadnicích. `wall_reaction_N` je svislá síla vody na nádobu. `retries` udává počet opakování s kratším krokem. Archiv kontroluje příkaz `python3 Lab/Tilt/web.py --audit`.

Další pokus má oddělit odtok přes okraj od samotného nabírání. Naplníme nádobu známým objemem nad suchou záchytnou nádrží, pomalu ji nakloníme a porovnáme okamžik první odtékající částice, zbylý objem a zatížení. Při pevné rozteči budeme samostatně měnit kontaktní poloměr a aproximaci hustoty u horní hrany. Stejnou dráhu pak půjde ověřit na skutečné nádobě se siloměrem.
