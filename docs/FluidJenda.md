# FluidJenda

**Fyzika vody a terénu pro Unreal Engine** · Návrh 1.0 · 14. prosince 2026

[PDF se schématy a grafem](FluidJenda.pdf) · [Úvod projektu](../README.md)

## Obsah

**Rozhodnutí**

- [01 · Co má FluidJenda umět](#k01)
- [02 · Tři hry, tři různá měřítka](#k02)
- [03 · Co převzít z Unreal Engine](#k03)
- [04 · Jaký model vody zvolit](#k04)
- [05 · První hratelná zkouška](#k05)

**Fyzika vody**

- [06 · Co si pamatuje jedna buňka](#k06)
- [07 · Účet za každou kapku](#k07)
- [08 · Jak voda přejde přes hranu](#k08)
- [09 · Břeh, sucho a klidná hladina](#k09)
- [10 · Čas, rychlost a stabilita](#k10)
- [11 · Přítok, odtok a odpor dna](#k11)
- [12 · Hráz, přeliv a spodní výpust](#k12)
- [13 · Co se stane při změně terénu](#k13)

**Počasí a půda**

- [14 · Od kapky k povodni](#k14)
- [15 · Vsakování a podzemní voda](#k15)
- [16 · Vpusti, potrubí a čerpadla](#k16)
- [17 · Bahno, tlak a hloubka koleje](#k17)
- [18 · Jak se kolej naplní vodou](#k18)
- [19 · Sníh, led a obleva](#k19)
- [20 · Eroze, nánosy a stabilita břehů](#k20)

**Herní scénáře**

- [21 · Grand Tour Pilsen a skutečný reliéf](#k21)
- [22 · Pilot na Anglickém nábřeží](#k22)
- [23 · Rallye a síly na vozidlo](#k23)
- [24 · Závod, který mění každý průjezd](#k24)
- [25 · Strategie a hospodaření s vodou](#k25)
- [26 · Grafika, zvuk a čitelnost](#k26)

**Stavba doplňku**

- [27 · Rozdělení vlastního pluginu](#k27)
- [28 · Rozhraní pro hry a Blueprinty](#k28)
- [29 · Souřadnice, jednotky a přesnost](#k29)
- [30 · Velký svět bez mizení vody](#k30)
- [31 · Procesor a grafická karta](#k31)
- [32 · Paměť a rozpočet snímku](#k32)
- [33 · Ukládání, přehrávání a verze](#k33)
- [34 · Nástroje pro autora mapy](#k34)

**Ověřování**

- [35 · Přejímací testy fyziky](#k35)
- [36 · Přejímací testy ve hře](#k36)
- [37 · Co ověřil pokus s průrvou](#k37)
- [38 · Jak pokus zopakovat](#k38)

**Plán vývoje**

- [39 · E01–E04 • První funkční údolí](#k39)
- [40 · E05–E09 • Od vody k jízdě](#k40)
- [41 · E10–E13 • Rozšíření a vydání](#k41)
- [42 · Rizika a hranice projektu](#k42)
- [43 · Jak zadávat práci při vibecodingu](#k43)
- [44 · Slovníček a orientace v pojmech](#k44)

**Prameny**

- [45 · Unreal Engine a jeho rozhraní](#k45)
- [46 · Výpočty, příklady a mapová data](#k46)

<a id="k01"></a>

## 01 · Co má FluidJenda umět

Ve hře prší na polní cestu. První auto vyjede dvě koleje, druhé už jimi projíždí ve vodě. O několik kilometrů dál se stejný déšť vsakuje do louky a z asfaltu teče do vpusti. Hráč sleduje jeden svět. Vývojář přitom musí uhlídat, že voda z jedné oblasti opravdu přibyla ve druhé.

**FluidJenda** má být vlastní doplněk pro Unreal Engine 5. Tři hry budou sdílet výpočet vody, popis povrchů, ukládání a měření. Každá si určí, kde potřebuje detail a jak bude na výsledek reagovat. Návrh nevyžaduje koupi doplňku z tržiště Fab.

### První rozhodnutí

|Otázka|Doporučení pro první verzi|
|---|---|
|Co postavit jako první?|Malé hratelné údolí se dvěma cestami vody, hrází, brodem a jedním vozem.|
|Kde počítat fyziku?|Začít na procesoru. Na grafickou kartu převést měřenou zátěž až po ověření výsledků.|
|Čemu věřit při jízdě?|Stejnému údaji o hloubce a proudu, ze kterého vzniká hladina. Ozdobné vlnky do něj nezasahují.|
|Co zatím odložit?|Celou Plzeň, podzemní vodu, volnou erozi, síťovou hru a objemovou simulaci celé řeky.|

### Co je skutečně ověřeno

Podklady zahrnují dokumentaci Epicu, veřejný stav Grand Tour Pilsen a samostatný výpočet rozlivu v přímém kanálu. V kapitolách 37 a 38 jsou naměřené chyby tohoto výpočtu i celý postup pro zopakování.

> Toto je návrh verze 1.0. Plugin dosud není sestavený ani otestovaný v Unreal Engine. Čísla označená jako cíle, rozpočty nebo příklady se teprve ověří v prototypu.

<a id="k02"></a>

## 02 · Tři hry, tři různá měřítka

Společná otázka zní „kolik vody je na tomto místě, jak rychle proudí a co je pod ní?“ Odpověď využije řidič, správce města i umělá inteligence. Podrobnost musí odpovídat tomu, co hráč může změnit.

|Vlastnost|Grand Tour Pilsen|Rallye|Strategie|
|---|---|---|---|
|Rozhodnutí hráče|Projedu podjezdem?|Zvolím kolej, nebo krajnici?|Kudy svedu přebytečnou vodu?|
|Důležitý detail|Výška nábřeží, vpusť, vozovka|Záběr každého kola a proměna stopy|Objem nádrže, průtok, zásoba v půdě|
|Trvalá změna|Zatopení ulice a uzavírka|Koleje dalších startujících|Stavby, výkopy, změna využití půdy|
|Co může být levné|Řeka daleko od dění|Vzdálená krajina mimo trať|Pěna a jednotlivé kapky|
|Selhání návrhu|Most působí jako hráz|Kolo visí nad vyjetou stopou|Při zrychlení času vzniká voda|

### Rozsah společné části

Jádro zná reliéf, zásoby, čas a přenos mezi místy. Nezná konkrétní ulici, značku vozidla, ekonomiku města ani pravidla závodu. Herní projekt rozhodne, jak hluboký brod považuje jeho konkrétní vůz za průjezdný nebo kolik stojí oprava.

### Jak poznat dobrý výsledek

Po zavření stavidla se musí změnit i silnice pod ním. Po návratu kamery tam voda stále je, po načtení uložené hry pokračuje odtok a při snížení grafické kvality zůstane průjezdnost stejná.

> Pokud by každá hra po čase potřebovala vlastní kopii zdrojového kódu pro stejnou rovnici, selhalo rozdělení projektu. Rozdíly patří do nastavení a herních pravidel.

<a id="k03"></a>

## 03 · Co převzít z Unreal Engine

Epic dovoluje rozšířit engine projektovým pluginem a přidat vlastní výpočty na grafickou kartu. Funkce editoru lze oddělit od částí potřebných při hraní. Tím se sníží rozsah budoucích úprav při změně verze enginu. [S01](#s01) [S02](#s02)

|Součást|Práce, kterou převezme|Co musí dodat FluidJenda|
|---|---|---|
|Water System|Říční tvary, vodní plochy a výchozí vzhled.|Výpočet rozlivu do ulic, vazbu na objem a vlastní zobrazení měnících se břehů. [S03](#s03)|
|Water Advanced|Ukázky mělké vody, interakce a předpočítané řeky.|Ověření použití v sestavené hře. Výpočet hry nesmí záviset na experimentální součásti. [S04](#s04) [S05](#s05)|
|Niagara Fluids|Lokální vodní efekty a testy 2D i 3D kapalin.|Zdroj síly efektu, časování, omezení výkonu a vypnutí detailů. [S06](#s06)|
|Chaos Vehicles|Podvozek, kola, odpružení a údaje o prokluzu.|Vztah mezi vlhkostí, únosností půdy, odporem a hloubkou koleje. [S07](#s07) [S08](#s08)|
|Chaos Destruction|Rozpad připravených objektů na kusy.|Pravidlo poruchy a změnu průtočného profilu. [S09](#s09)|
|World Partition|Načítání a uvolňování částí herního světa.|Pokračování vody mimo dohled, předání toku a uložení stavu. [S10](#s10)|

### Pravidlo pro závislosti

Před první implementací se vybere jedna konkrétní stabilní oprava UE 5.x. Verze se zapíše k výsledkům. Číslo v online dokumentaci samo o sobě nedokládá sestavitelnost na cílovém počítači. Projekt musí umět otevřít testovací mapu i bez volitelného balíčku pro vzhled vody.

<a id="k04"></a>

## 04 · Jaký model vody zvolit

Proud v řece a voda v převržené lahvi vypadají podobně, ale kladou na výpočet jiné požadavky. Pro krajinu potřebujeme hlavně směr pohybu, hloubku a rychlost šíření změny.

|Metoda|Kde je užitečná|Hlavní omezení|
|---|---|---|
|Animovaná hladina|Jezero v dálce, odlesky, vítr|Sama neurčí, přes který břeh voda přeteče.|
|Síť zásobníků|Nádrže, propustky a vzdálená povodí|Uvnitř jedné nádrže chybí tvar proudění.|
|Dvourozměrné rovnice mělké vody (SWE)|Řeky, rozlivy, brody, přelití přes cestu|Na místě je jedna hladina a rychlost zprůměrovaná přes hloubku.|
|Lokální 3D kapalina|Detailní proud z výpusti, tříšť, krátká scéna|Vyšší nároky na výkon i paměť. Pro velkou krajinu obtížně škáluje. [S06](#s06)|

### Proč volit mělkou vodu

Rozhoduje poměr hloubky k vodorovnému rozměru proudění. Zjednodušení dobře vystihne mnoho situací v krajině. V bezprostředním okolí strmého vodopádu, pod převisem nebo při prudkém svislém výtrysku se jeho předpoklady porušují. Podobnou rodinu rovnic používají také odborné modely povodní. [S15](#s15) [S16](#s16)

### Jak vyřešit dvě hladiny nad sebou

Mostovka dostane samostatnou vrstvu pro déšť, koryto vlastní dno a pilíře. Propustek pod náspem funguje jako spoj dvou míst. Pokud voda dosáhne mostovky, propojení obou vrstev se aktivuje podle výšky přelivu.

> Výpočet je určen pro herní rozhodování. Jeho výstupy nelze vydávat za ověřenou předpověď skutečné povodně ani posudek stavby.

<a id="k05"></a>

## 05 · První hratelná zkouška

Před zpracováním celého města vznikne mapa **Údolí**. Návrh používá oblast 128 × 64 m a buňky o straně 0,5 m. To odpovídá 256 × 128 buňkám. Malý rozměr umožní stejnou situaci mnohokrát zopakovat.

*Schéma údolí je v PDF. Zleva doprava se nachází nádrž s měrkou A, hráz, koryto a brod s měrkou B. Vedlejší trasu přes louku kontroluje měrka C.*

### Průběh zkoušky

1. Naplnit nádrž známým objemem, zastavit přítok a vyčkat. Bez otevření hráze se suchá cesta nesmí namočit.
2. Otevřít spodní výpust. Voda projde pod náspem, ale přes jeho korunu zatím nepoteče. Změřit průtok na obou koncích.
3. Ve druhém běhu vytvořit v hrázi průrvu. Sledovat čas příchodu čela k brodu a maximální hloubku na obou trasách.
4. Projet brodem nízkým a vysokým vozem. Uložit hru, odjet, vrátit se a zkontrolovat změnu stopy i zůstatku vody.

### Co uvidí tester

Tři měrky zobrazí čas, hloubku a rychlost. Přepínač ukáže pouze výpočetní mřížku, aby odlesky nemohly skrýt chybu. Záznam připojí objem vody v nádrži, na cestě, v půdě a za odtokem.

> První úspěch nastane, když se po změně jediné překážky změní výběr sjízdné trasy a vývojář dokáže změnu vysvětlit z měření.

<a id="k06"></a>

## 06 · Co si pamatuje jedna buňka

Představme si území jako síť malých nádob bez stěn. Každá má jinou výšku dna. Voda mezi nimi proudí přes společné hrany. Zvlášť můžeme popsat nízký obrubník nebo úzkou zeď, která by se do jediné buňky nevešla.

|Značka|Význam a jednotka|Pravidlo|
|---|---|---|
|z|Výška dna v metrech|Společná výšková reference pro sousedy.|
|h|Hloubka v metrech|Vždy nezáporná. V suchu je nulová.|
|η|Výška hladiny v metrech|η = z + h. V suché buňce sama o sobě nedokazuje přítomnost vody.|
|qx, qy|Průtok na jednotku šířky v m²/s|Součin hloubky a příslušné složky rychlosti. Lze uchovat i při velmi malé hloubce.|
|A|Plocha buňky v m²|U čtverce délka strany na druhou.|
|V|Objem v m³|V = h × A při plně dostupné ploše.|
|n|Manningova drsnost v s/m^(1/3)|Popis odporu dna. Odlišit od tření pneumatiky.|

### Dvě jámy a vodorovná hladina

Dno vlevo je v úrovni 310,0 m, vpravo 310,7 m. Hloubky 1,0 m a 0,3 m dají na obou stranách hladinu 311,0 m. Při nulové rychlosti musí voda zůstat v klidu. Přelévání čistě podle rozdílu hloubek by zde vytvořilo trvalý falešný proud.

### Co je nutné uložit navíc

Vedle stavu vody existuje typ půdy, propustnost, zásoba půdní vody a případná změna terénu. Sousední buňky sdílejí jediný záznam o průtoku přes hranu. Stavba má vlastní identifikátor, výšku koruny a pravidlo otevření.

<a id="k07"></a>

## 07 · Účet za každou kapku

Vodu má smysl sledovat jako převody mezi zásobami. Vpust odebere vodu ulici a předá ji potrubí. Pokud je potrubí stále součástí modelu, celková zásoba se nezměnila.

### Bilance za časový úsek

**Chyba = konečná zásoba − počáteční zásoba − vnější přítoky + vnější odtoky.** Všechny položky přepočítat na m³. Každou zásobu počítat jen jednou. K zásobě patří i sníh ve vodním ekvivalentu, půda, potrubí, nádrže a voda v dočasně odložených oblastech.

|Příklad uzavřeného území|Objem|Způsob zápisu|
|---|---|---|
|Na začátku|200 m³|Počáteční součet všech zásob|
|Déšť 12 mm na 10 000 m²|+120 m³|Vnější přítok|
|Vsáknutí do půdy|35 m³|Povrch −35, půda +35|
|Přesun do kanalizace|20 m³|Povrch −20, síť +20|
|Odtok z hranice světa|−18 m³|Vnější odtok|
|Výpar|−2 m³|Vnější odtok|
|Očekávaný konec|300 m³|200 + 120 − 18 − 2|

### Jak chytit nenápadnou chybu

Pokud celkový součet sedí, mohou se stále vyrušit dvě lokální chyby. Zaznamenávat proto také nejhorší dlaždici, rozdíl na každém předávacím rozhraní a zaokrouhlovací opravy. V prázdné mapě měřit absolutní chybu, procento z nuly nemá smysl.

> Kapky vykreslené jako efekt mají v první verzi nulovou účetní hmotnost. Jejich zmizení nesmí odčerpat další vodu. Totéž platí pro pěnu za autem.

<a id="k08"></a>

## 08 · Jak voda přejde přes hranu

Pro první výpočet doporučujeme metodu konečných objemů. Při každém kroku určí, kolik vody a hybnosti prošlo hranou. Obě sousední buňky použijí tentýž přenos vody s opačným znaménkem.

### Technický zápis pro implementaci

Stav ve směru normály k hraně je U = (h, h·un, h·ut). Symbol un značí rychlost kolmo k hraně, ut podél ní. Fyzikální tok je F = (h·un, h·un² + g·h²/2, h·un·ut). Tíhové zrychlení g pro testy je 9,81 m/s².

**První numerický tok** použije Rusanovův vzorec F* = (FL + FR)/2 − a·(UR − UL)/2. Odhad a je větší z hodnot |un| + √(g·h) na obou stranách. Člen s rozdílem stavů stabilizuje výpočet, ale rozmazává ostré čelo. Kapitola 37 ukazuje velikost této chyby v jednom rozměru.

### Postup jednoho kroku

1. Zkopírovat platná data sousedů a určit délku kroku pro celou spojenou oblast.
2. Na každé hraně zrekonstruovat stavy nad vyšším dnem a přidat odpovídající tlakové opravy. [S14](#s14)
3. Zapsat přenos přes hranu jednou. První složku toku násobit délkou hrany a časem, čímž vznikne objem v m³.
4. Z příspěvků všech hran sestavit další stav. Doplnit tření, srážky a další zdroje, omezit odběry a ověřit bilanci.
5. Teprve poté vyměnit starou a novou sadu dat. Výsledek tak nezávisí na pořadí procházení buněk.

> Pro svah se liší tlakové opravy hybnosti na obou stranách hrany. Průtok vody musí i na svahu zůstat jediný a společný.

<a id="k09"></a>

## 09 · Břeh, sucho a klidná hladina

Nejvíc poruch vzniká tam, kde voda téměř mizí. Malé množství dělené ještě menší hloubkou může vytvořit extrémní rychlost. Na šikmém dně zase stačí nepatrná nerovnováha a jezero začne samo vyrábět vlny.

### Rekonstrukce hladiny u schodu

Pro levou a pravou stranu vybereme vyšší dno z* = max(zL, zR). Na hraně použijeme h* = max(0, η − z*) pro každou stranu zvlášť. Původní rychlost přeneseme do nové hloubky a u sucha ji vynulujeme. Ke složce normálové hybnosti příslušné strany se při shodné orientaci toku doplní g·(h² − h*²)/2. Návrh vychází z hydrostatické rekonstrukce. [S14](#s14)

|Porucha|Jak ji odhalit|Náprava|
|---|---|---|
|Vlny ze stojaté vody|Jezero nad nerovným dnem bez přítoku|Zkontrolovat tlakovou korekci a výškový počátek.|
|Záporná hloubka|Mělká louže s několika odtoky|Omezit společný odběr podle dostupného objemu, případně opakovat kratší krok.|
|Blikající břeh|Sledovat počet změn mokro/sucho|Pro grafiku zavést dva různé prahy. Objem v účetnictví ponechat.|
|Mizící déšť|Série malých srážek na suché ploše|Zachovat i vodu pod mezí pro výpočet rychlosti.|

### Praktická pojistka

Pro první pokus lze rychlost přestat vyhodnocovat pod hloubkou 0,1 mm. Tento práh je experimentální. Ověřit citlivost při jeho desetině a desetinásobku. Automatické přepsání každé záporné hodnoty na nulu bez záznamu by uměle přidávalo vodu.

<a id="k10"></a>

## 10 · Čas, rychlost a stabilita

Při propadu snímkové frekvence se smí hra vykreslit později. Voda ale nesmí jediným velkým skokem přeskočit hráz. Proto má vlastní čas a jeden snímek může obsahovat více kratších kroků.

### Kolik času smí krok zabrat

Pro první 2D výpočet s oběma směry v jednom kroku zvolme opatrný orientační limit **Δt ≤ C / (ax/Δx + ay/Δy)**. Hodnoty ax a ay jsou nejvyšší směrové rychlosti šíření včetně vlny √(g·h). Začít s C = 0,4 a ověřit zvlášť mokré čelo, zdroje a přelivy. Tabulka uvádí čas simulovaného světa.

|Příklad při h = 1 m a klidné vodě|Limit kroku|Kroků za 1 s nejméně|
|---|---|---|
|Buňka 2 m|127,7 ms|8|
|Buňka 0,5 m|31,9 ms|32|
|Buňka 0,1 m|6,39 ms|157|
|Buňka 0,02 m|1,28 ms|784|

### Proč nepoužívat centimetry všude

Při zmenšení strany buňky na polovinu vzroste jejich počet na stejné ploše čtyřikrát. Při obdobném proudění se zároveň zhruba zdvojnásobí počet kroků. Výpočet tak může být osmkrát dražší. Centimetrový detail patří především do vrstvy deformace půdy u kola.

### Co když počítač nestíhá

Omezit množství pěny, časovou četnost vzdálených dějů a velikost detailní oblasti. Pokud výpočet stále zaostává, ukázat zpoždění a ve strategii snížit urychlení času. Při testech zaznamenat neodsimulovaný čas. Žádný krok nesmí potichu zahodit přítok.

<a id="k11"></a>

## 11 · Přítok, odtok a odpor dna

Mapa končí na okraji dlaždice, řeka pokračuje dál. Bez správného okraje se může vlna odrazit zpět do města nebo se nádrž vyprázdní rychleji, než odpovídá otevření výpusti.

|Druh okraje|Realizace|Kontrola|
|---|---|---|
|Nepropustná stěna|Zrcadlit normálovou rychlost, zachovat tečnou složku a hloubku.|Nulový průtok hmoty přes okraj.|
|Přítok s daným průtokem|Rozdělit předepsané m³/s mezi aktivní hrany podle šířky a situace v korytě.|Integrovaný objem odpovídá časovému průběhu přítoku.|
|Odtok do známé hladiny|Podle směru a režimu toku určit příchozí informaci z okolí. Umožnit zpětné vzdutí.|Zvýšení dolní hladiny zpomalí odtok.|
|Hranice dlaždic|Předat skutečný sousední stav a společný tok.|Na švu nevznikne hráz ani zdroj vody.|

### Drsnost podloží

Pro širokou mělkou vrstvu lze aproximovat zpomalení pomocí Manningova vztahu. Má-li vektor rychlosti délku v, poloimplicitní krok dělí obě složky faktorem 1 + Δt·g·n²·v/h^(4/3). V suché buňce tento výraz nepočítat. Při stejném spádu má hrubší povrch více brzdit proud, aniž odstraní objem.

### Kontrolní hydrogram

Hydrogram je průtok v čase. Zadat lineární vzestup z 0 na 4 m³/s za 30 s, poté pokles na nulu za dalších 30 s. Plocha obou trojúhelníků činí **120 m³**. Přítok integrovat přes přesnou část kroku na každé straně vrcholu. Test zopakovat s krokem, který nedělí 30 sekund beze zbytku.

<a id="k12"></a>

## 12 · Hráz, přeliv a spodní výpust

Hráz je vhodné popsat pomocí hran mřížky a výšky koruny. I úzká zeď potom zastaví vodu. Spodní výpust je samostatné spojení mezi nádrží a korytem. Může protékat, i když voda ještě nedosáhla vršku hráze.

*Schéma v PDF ukazuje horní nádrž, korunu hráze, spodní výpust a nižší hladinu pod hrází.*

### Tři odlišné režimy

|Režim|Zjednodušené herní pravidlo|
|---|---|
|Přeliv přes korunu|Pro volný nezatopený přeliv zkusit Q = Cw·b·H^1,5. H je výška vody nad korunou, b šířka. Součinitel Cw závisí na geometrii i jednotkách.|
|Ponořený otvor|Zkusit Q = Cd·A·√(2g·ΔH). U plně ponořeného otvoru použít kladný rozdíl hladin a směr určit zvlášť. Cd je bezrozměrný.|
|Porušený úsek|V čase měnit šířku průrvy a výšku jejího dna. Pro otevřenou část povolit běžný tok mezi buňkami.|

### Co hlídat při implementaci

U téhož otevřeného průřezu nesmí zároveň běžet speciální přeliv a běžný tok. Každý přenos omezí dostupný objem zdroje. Při zatopení přelivu z dolní strany přepnout na vhodný vztah pro vzdutí nebo dočasně použít řešené otevřené buňky. Prostý volný přeliv by průtok nadhodnotil.

<a id="k13"></a>

## 13 · Co se stane při změně terénu

Hráč staví cestu v zaplavené nivě. Po zvýšení dna nelze zároveň zachovat původní hladinu, uložený objem i původní smáčenou plochu. První verze zachová objem a nechá hladinu i proudění přizpůsobit změně reliéfu.

### Zvednutí a snížení dna

U buňky o 4 m² s hloubkou 0,5 m jsou uvnitř 2 m³ vody. Zvýšení dna o 0,2 m při zachování původní výšky hladiny by bez dalšího přenosu smazalo 0,8 m³. Místo toho zvýšit hladinu spolu se dnem a nechat vodu odtéct. Prudkou změnu rozdělit na menší kroky.

### Stavba přes celou buňku

1. Předem určit zablokovanou plochu a zásobu, kterou je nutné vytlačit.
2. Vyhledat dosažitelné sousedy. Zohlednit zdi i uzavřené okraje. Rozdělit přemístěný objem a zapsat původ i cíl.
3. Pokud se voda nemá kam přesunout, stavbu pozdržet nebo vyžádat odčerpání. V první verzi nedovolit tiché odstranění vody.
4. V jediném potvrzeném kroku uložit novou překážku, změněnou kolizi a nový stav. Až poté přehrát efekt stavby.

### Rozpad hráze v Chaos

Herní pravidlo může sledovat dobu přelévání, stav konstrukce a materiál. Po překročení herního prahu předá událost s časem, úsekem a rozsahem poškození. Chaos obstará viditelný rozpad. Jen velké kusy se stanou zjednodušenými překážkami. [S09](#s09)

> Přerušit hru během rozšiřování průrvy a znovu načíst. Její šířka, zbývající čas rozpadu i uvolněný objem musí navázat. Událost se nesmí spustit podruhé.

<a id="k14"></a>

## 14 · Od kapky k povodni

Déšť má pro grafiku počet viditelných kapek a pro fyziku intenzitu v milimetrech za hodinu. Viditelné kapky lze šetřit podle výkonu. O množství vody rozhoduje pouze intenzita, plocha a čas.

### Převod, který se vyplatí testovat

**Přírůstek v m³ = intenzita v mm/h × plocha v m² × čas v s / 3 600 000.** Na parkovišti o 2 000 m² za 15 minut při 24 mm/h naprší 12 m³. Pokud odtečou 4 m³ a 2 m³ se vsáknou v přilehlé zeleni, zbude na povrchu 6 m³.

|Vrstva|Co dostane|Kam předá přebytek|
|---|---|---|
|Střecha|Déšť podle vodorovného půdorysu|Svody do vpusti nebo na dvůr|
|Vozovka|Déšť na nezakryté ploše, přítok ze svahů|Žlab, nižší pruh, vpusť|
|Půda|Vodu dostupnou k vsaku|Hlubší zásoba, později vývěr|
|Vodní plocha|Přímou srážku|Změna hladiny a následný odtok|

### Když začne pršet jen nad částí města

Oblast deště bude mít vlastní polohu, časový průběh a pole intenzit. Při přesunu bouřky vypočítat překrytí s plochou buňky. Nad střechou srážku započítat jen jednou. Pod mostem musí zůstat suchá část vozovky, kam voda nepřitekla z okolí.

### Vysychání

Výpar omezí dostupná zásoba. Mokrá barva povrchu může přetrvávat po zmizení souvislé vrstvy vody. Obnovu přilnavosti proto řídit povrchovým filmem a vlhkostí materiálu. Samotné zastavení deště nestačí.

<a id="k15"></a>

## 15 · Vsakování a podzemní voda

Pro herní prototyp stačí u každého druhu půdy evidovat kapacitu, obsazenou část a rychlost příjmu vody. Až hratelná zkouška ukáže, zda je třeba podrobnější vztah mezi vlhkostí, časem a hloubkou.

### Zásobník pro první verzi

Nechť S je současná zásoba vody v půdě vyjádřená jako výška vodního sloupce a Smax je její kapacita. Za krok se vsákne nejvýše minimum ze tří veličin, a sice dostupné hloubky, volné kapacity a rychlosti vsaku násobené časem. Všechny tři členy převést na metry.

|Zkušební materiál|Chování, které má test ukázat|
|---|---|
|Utěsněná vozovka|Při vypnuté kanalizaci vede déšť ke stékání po spádu a plnění prohlubní.|
|Propustná krajnice|Přijímá vodu z povrchu do vyčerpání kapacity. Po dlouhém dešti se odtok zvýší.|
|Jílovitá cesta|Pomalý příjem vody, možnost měkké vrstvy nad pevnějším podložím.|
|Zhutněná stopa|Mění propustnost i únosnost. Směr změny určit pro konkrétní materiál měřením.|

### Druhá vrstva pro strategii

Pod povrchovou půdou může pracovat hrubší síť dlouhodobých zásob. Pomalá výměna mezi sousedy závisí na rozdílu hydraulických výšek. Studna odebírá jen dostupnou vodu. Vývěr ji vrací do povrchové buňky. Přenosy se při účetní uzávěrce párují podle místa a času.

> Vyzkoušet stejnou bouřku dvakrát, nejprve po období sucha a potom při téměř plných zásobách. Druhý pokus má vykázat větší povrchový odtok, pokud ostatní podmínky zůstávají stejné.

<a id="k16"></a>

## 16 · Vpusti, potrubí a čerpadla

Kanalizaci lze popsat jako síť uzlů a spojů. Vpusť má polohu a kapacitu, šachta zásobní objem, trubka omezený průtok a výustní objekt navazuje na řeku. Počáteční herní model stačí ověřit na jediné ulici. Pro odbornou inspiraci poslouží veřejné podklady EPA SWMM. [S17](#s17)

### Zkouška zaplaveného podjezdu

Plochý podjezd má 600 m². Po dobu pěti minut přitéká z okolí 90 l/s. Čistá vpusť a volná síť odvedou 60 l/s. Rozdíl 30 l/s za 300 sekund vytvoří 9 m³, tedy průměrnou hloubku 1,5 cm při rovnoměrném rozlití. V prohlubni bude hloubka větší.

|Stav odvodu|Skutečný odtok|Zbytek za 5 minut|Průměr na 600 m²|
|---|---|---|---|
|Průchodný|60 l/s|9 m³|1,5 cm|
|Z poloviny ucpaný|30 l/s|18 m³|3,0 cm|
|Uzavřený|0 l/s|27 m³|4,5 cm|

### Přeplnění a zpětné proudění

Pokud se naplní navazující šachta, vpusť přestane přijímat další vodu. Při vyšší tlakové výšce v síti a chybějící zpětné klapce se voda může vrátit na ulici. Čerpadlu zadat výkonovou křivku nebo pro prototyp omezený průtok a stav napájení.

### Co ukázat hráči

Po označení vpusti zobrazit aktuální průtok, využitou kapacitu a skutečné místo omezení. Jestliže je ucpaný výtok do řeky, větší vpusť nepomůže. Hra musí hráči umožnit tuto příčinu zjistit.

<a id="k17"></a>

## 17 · Bahno, tlak a hloubka koleje

Bahno má dvě vlastnosti, které hráč pocítí odděleně. Pneumatika může klouzat po hladkém podkladu nebo se bořit do měkké vrstvy a tlačit před sebou zeminu. Stejná změna tření nevystihne obě situace.

### Vstupy z každého kola

Zaznamenat bod kontaktu, normálové zatížení, odhad styčné plochy, rychlost obvodu kola a rychlost náboje vůči podkladu. V rozhraní Chaos Vehicles ověřit skutečné jednotky i dostupnost údajů pro vybranou verzi. [S07](#s07) [S08](#s08)

|Veličina|Jak ji použít|
|---|---|
|Střední tlak|Síla dělená plochou. Například 4 000 N na 0,02 m² odpovídá 200 kPa. Toto je ilustrační výpočet.|
|Vlhkost a nasycení|Podle tabulky materiálu změnit mez únosnosti, přilnavost a odpor vytlačování.|
|Smyk|Při protáčení se akumuluje délka smyku i tehdy, když vozidlo stojí.|
|Hloubka měkké vrstvy|Omezit propad pevným podložím. Část deformace po odlehčení vrátit, trvalou stopu uložit.|

### Postup kalibrace

Začít nastavitelnou křivkou tlaku a zaboření. Zkoušet stejné kolo pod různým zatížením na suchém a mokrém vzorku. Pro vyšší věrnost lze později porovnat s přístupem používaným v modelu SCM projektu Chrono, který rozlišuje zaboření, smyk a vytlačování zeminy. [S18](#s18)

> První verze používá vlastní zjednodušený vztah. Bez měření konkrétní půdy a pneumatik nelze označit hodnoty za fyzikálně kalibrované.

<a id="k18"></a>

## 18 · Jak se kolej naplní vodou

Detailní otisk běhounu může být jen ve vzhledu povrchu. Prohlubeň pod celou pneumatikou už musí měnit oporu kola, odtok vody i jízdu dalšího auta. Tyto tři pohledy se nesmějí časem rozejít.

*V příčném řezu v PDF jsou dvě zaplavené prohlubně, boční valy a suchý střed.*

### Praktický zápis stopy

1. V místech dotyku rozložit tlak do eliptické plochy. Při rychlé jízdě vyplnit i dráhu mezi minulým a novým vzorkem.
2. Oddělit zhutnění půdy od vytlačené části. Z vytlačeného množství vytvořit valy podél koleje. Uložit i materiál odnesený mimo stopu.
3. Převést detailní profil na objem pro vodní buňku. Nízká voda nejdříve obsadí prohlubeň, potom přeteče přes okraj.
4. Aktualizovat fyzickou oporu kola a viditelnou geometrii ze stejné revize dat. Při změně oblasti uložit rozdíl vůči původnímu terénu.

### Ručně ověřitelný příklad

Dvě pravoúhlé koleje široké 0,25 m, dlouhé 10 m a hluboké 0,08 m pojmou celkem **0,40 m³ neboli 400 litrů**. Příklad předpokládá uzavřené konce a vodorovnou cestu. Pouhé zprůměrování výšky v široké buňce ztratí informaci, že prostředek cesty může zůstat suchý.

<a id="k19"></a>

## 19 · Sníh, led a obleva

Pro účetnictví potřebujeme množství vody, které by vzniklo roztáním sněhu. Pro jízdu potřebujeme výšku vrstvy, její únosnost a stav povrchu. Ulehnutím může sněhu výškově ubýt, aniž se ztratí jediný litr.

### Dvě veličiny pro jednu vrstvu

Při vrstvě 0,20 m a modelové hustotě 150 kg/m³ připadá na metr čtvereční 30 kg sněhu. Po úplném roztání získáme přibližně 30 litrů vody, tedy 30 mm. Zhutnění do výšky 0,10 m při dvojnásobné hustotě výsledek nezmění.

|Proces|Změna ve světě|Kontrolní podmínka|
|---|---|---|
|Sněžení|Roste vodní ekvivalent a výška vrstvy.|Stejná srážka se v kroku nesmí přidat znovu jako déšť.|
|Průjezd auta|Sníh se stlačí, část odhrne do stran.|Součet vody ve stopě a valech zůstane zachován.|
|Mrazivá noc|Voda na povrchu přechází do ledu podle teploty povrchu a času.|Zamrznutí nezruší objem z bilance vodního ekvivalentu.|
|Oteplení|Odtává dostupný sníh a voda proudí do vpustí.|Tání je vnitřní převod mezi zásobami.|

### Zimní závod

Odlišit čerstvý sníh, zhutněnou stopu, hladký led a mokrou břečku. Vizuální materiál i přilnavost budou číst stejné složení. První model použije omezenou rychlost tání podle teploty a hysterezi, tedy rozdílné meze pro začátek a konec přechodu. Plnou tepelnou bilanci odložit do doby, kdy se prokáže její herní přínos.

<a id="k20"></a>

## 20 · Eroze, nánosy a stabilita břehů

Proud může postupně rozšiřovat výmol nebo ukládat materiál v klidné zátoce. Pokud každá změna dna zrychlí proud a ten znovu prohloubí dno, vznikne nekontrolovaná zpětná vazba. Erozi proto zapnout až po zvládnutí stabilní vody nad neměnným dnem.

### Samostatná bilance zeminy

Pro první verzi zvolit jednu minerální složku. V každé buňce sledovat hmotnost suché zeminy ve dně a hmotnost unášeného materiálu v kg. Přepočet na změnu výšky závisí na objemové hmotnosti půdy. Voda i pevná složka mají vlastní součet.

|Událost|Pravidlo pro herní prototyp|
|---|---|
|Odtržení|Při překročení prahu smykového namáhání přesuň omezenou část dostupného dna do proudu.|
|Transport|S přenášenou vodou přesuň odpovídající díl sedimentu. Nepřekroč zásobu zdrojové buňky.|
|Uložení|Při oslabení proudu ukládej část materiálu. Při vyschnutí zbylou pevnou složku zachovej na místě.|
|Obnažení podloží|Další zahloubení zastav na vrstvě skály, opevnění či základu stavby.|

### Jak poznat, že výsledek není stabilní

Pustit stejný přítok přes měkký a zpevněný břeh. Po deseti minutách porovnat odnesenou hmotu, profil dna a bilanci při polovičním časovém kroku. Jestliže se prohloubení při jemnějším kroku násobně změní, zpomalit vazbu a prověřit jednotky.

> Sesuv celého svahu je samostatný herní mechanismus. Nasycení půdy může být jedním ze vstupů. Z pouhé hloubky vody nelze rozhodnout o stabilitě skutečného svahu.

<a id="k21"></a>

## 21 · Grand Tour Pilsen a skutečný reliéf

Výchozí projekt vychází z dat DMR 5G od ČÚZK, využívá také model povrchu a mapové vrstvy. Jeho dokumentace uvádí pro herní terén krok 8 m, na vybraných dlaždicích 4 m a úpravy pod silnicemi. To je použitelný přehled krajiny. Obrubníky a úzká koryta budou vyžadovat samostatný popis. [S19](#s19)

### Co přenést z webové verze

|Podklad|Jak ho použít v UE|Co ověřit před převodem|
|---|---|---|
|Původní reliéf|Vytvořit podklad pro povodí a sklony.|Výškové jednotky, orientaci os, původní rozlišení a chybějící místa.|
|Upravené silnice|Převzít polohy a profily pro jízdní povrch.|Zda vyrovnání svahu nevytvořilo umělou hráz.|
|Budovy a mosty|Půdorysy jako překážky, podpěry jako lokální zúžení.|Průchody, podjezdy, otevřené dvory a úroveň mostovky.|
|Říční linie a plochy|Vymezit osu a počáteční rozsah hladiny.|Hloubku dna nelze spolehlivě odvodit z obrysu hladiny.|
|Povrchy a počasí|Převést typy na materiály FluidJenda.|Rozlišit grafickou texturu, přilnavost a propustnost.|

### Import, který lze zopakovat

U každé vrstvy vést zdroj, verzi, oprávnění k použití, souřadnicový a výškový systém, jednotku, způsob úpravy a kontrolní body. Převod provádět z původních dat, kde jsou dostupná. Webovou zjednodušenou síť použít pro srovnání. Jemnější převzorkování samo nevrátí ztracené příkopy.

> Pro každý chybějící profil označit původ jako měřený, převzatý, odhadnutý nebo autorský. Herní úpravu lze potom vyměnit bez přepsání ostatních dat.

<a id="k22"></a>

## 22 · Pilot na Anglickém nábřeží

Jako první skutečnou lokalitu doporučujeme přechod mezi Wilsonovým mostem, Anglickým nábřežím a Radbuzou. Ve webovém projektu je pro toto místo popsaný konkrétní problém s vyhlazením výšek mezi vozovkou a řekou. Před opravou ležel v jednom místě povrch silnice asi 2,4 m pod okolním terénem. [S20](#s20)

### Zkušební řez od řeky do ulice

Nejprve vyznačit dno, vodní hladinu, líc zdi, korunu zdi, chodník, obrubník a jízdní pruh. U každého bodu uvést zdroj výšky. Kde chybí měření, ověřovat rozdíly při změně odhadované výšky. První verze pracuje s modelovými hladinami.

|Běh|Změnit jedinou podmínku|Co zkontrolovat|
|---|---|---|
|P1|Běžný průtok bez deště|Pod mostem proudí voda, nahoře je sucho. Na rozhraní mapy hladina neskáče.|
|P2|Zvýšit hladinu těsně pod nejnižší korunu|Nábřeží se nezaplaví skrz neporušenou zeď. Ostatní přítoky jsou vypnuté.|
|P3|Překročit korunu o známou výšku|První přelití se objeví na skutečném nejnižším průchozím místě modelu.|
|P4|Přidat bouřku a výust pod vodou|Odvodnění reaguje na vzdutí. Oddělit přítok z řeky od vody ze střech.|

### Doprava musí mít stejná data

Silnici rozdělit na úseky a vzorkovat zvlášť jízdní pruhy a podjezdy. Dočasnou uzavírku vyvolá souvisle neprůjezdná část pro danou kategorii vozidla. Po opadnutí vody ji uvolnit až po krátké stabilní době. Záznam ukáže konkrétní bod a příčinu změny trasy.

<a id="k23"></a>

## 23 · Rallye a síly na vozidlo

Při průjezdu brodem mohou dvě kola jet po pevném štěrku, třetí zapadnout do bahna a čtvrté ztratit kontakt. Jediná průměrná hodnota za celé auto takovou situaci skryje. Samostatně vyhodnotíme kola, ponořenou část karoserie a proud vůči vozidlu.

### Smyčka každého kola

1. Zjistit skutečný kontakt, zatížení a typ povrchu. Při ztrátě kontaktu nevytvářet stopu ani hnací sílu od půdy.
2. V místě kontaktu přečíst vrstvu vody, materiál, zaboření a stáří fyzikálního vzorku.
3. Určit podélný prokluz z rozdílu obvodové rychlosti a rychlosti vůči zemi. Jmenovatel omezit malou kladnou hodnotou pro rozjezd.
4. Odvodit změnu přilnavosti a odporu. Zvolit jediného vlastníka každé síly. K již vypočtenému záběru nepřidávat druhý plný model pneumatiky.
5. Odeslat zatížení a dráhu smyku do dalšího kroku deformace.

### Voda působí i na karoserii

Pro vztlak lze vyjít z F = ρ·g·Vponořené. Odpor v daném směru přibližně roste s druhou mocninou relativní rychlosti. Směřuje proti pohybu vůči vodě. Při stejném směru i rychlosti vozu a proudu má být příslušná odporová síla nulová. Síly v různých bodech vytvoří náklon.

### Opačný účinek vozidla na proud

Při ponoření roste vytlačený objem. Do okolních buněk rozdělit změnu objemu pod hladinou a při vynoření vrátit uvolněnou kapacitu. Testovat nejdřív stojící kvádr v uzavřené nádrži. Při ponoření objemu 0,5 m³ do nádrže s půdorysem 10 m² vzroste rovnovážná hladina o 5 cm, pokud jde o konečný vytlačený objem. Samotné pěnové částice tento test nesplní.

> Vestavěný příklad vztlaku používá pomocné koule. U vlastního vodního pole bude nutné ověřit napojení nebo počítat síly podle vlastních vzorků. Při zapnutí obou metod současně hrozí dvojí vztlak. [S21](#s21)

<a id="k24"></a>

## 24 · Závod, který mění každý průjezd

Testovací úsek má rovný rozjezd, dva pruhy stejné půdy, příčný brod a výjezd do kopce. Umožňuje porovnat čistou stopu s rozježděnou a oddělit vliv vody od chování pneumatik.

|Jízda|Podmínky|Měřený výsledek|
|---|---|---|
|R1|Suchá cesta, stejné pneumatiky a zatížení|Čas, brzdná dráha, prokluz, zdvih kol.|
|R2|Stejná cesta po přesně zadané srážce|Změna přilnavosti a odporu, přírůstek hloubky stopy.|
|R3|Pátý průjezd stejnou stopou|Příčný profil koleje, množství vytlačené půdy, voda ve stopě.|
|R4|Jízda vedle koleje|Rozdíl mezi volbou řidiče a průjezdem uvnitř stopy.|
|R5|Brod s proudem zprava, potom zleva|Boční odchylka vozu po změně směru proudu.|
|R6|Uložit po třetím autě a znovu načíst|Porovnat průjezd čtvrtého vozu s nepřerušeným během.|

### Aquaplaning jako samostatný režim

Na zpevněné vozovce vytvořit vrstvu tenkého filmu. Vyzkoušet křivku ztráty kontaktu podle rychlosti, hloubky, pneumatiky a zatížení. Při poklesu rychlosti obnovovat kontakt plynule. Dokud nejsou naměřená data, jde o laditelnou herní aproximaci. Nezavádět jednu univerzální rychlost pro všechny vozy.

### Pravidla soutěže

Pro časovku nabídnout obnovu stejné počáteční stopy a počasí pro všechny. Pro vytrvalostní režim uchovat následky předchozích průjezdů. Záznam výsledku musí uvést režim, verzi fyziky, materiály a identifikátor počátečního stavu.

<a id="k25"></a>

## 25 · Strategie a hospodaření s vodou

Ve strategii může hráč během chvíle přehradit řeku, zastavět louku nebo odpojit čerpadlo. Musí dokázat zjistit příčinu následků i tehdy, když právě sledoval druhý konec mapy.

### Vzorová čtvrť před výstavbou a po ní

Na 1 km² spadne během události 20 mm. Celkový přísun je 20 000 m³. V samostatném orientačním výpočtu předpokládejme, že z nezpevněného povrchu odteče 20 % a ze zpevněného 80 %. Jde o zvolené scénářové hodnoty pro rychlý odhad.

|Varianta|Zpevněná plocha|Odhad odtoku|Rozdíl|
|---|---|---|---|
|Původní louky a domy|25 %|7 000 m³|Výchozí stav|
|Nová čtvrť|65 %|11 800 m³|+4 800 m³|
|Čtvrť s prázdnou retenční nádrží|65 %|Nejméně 8 800 m³ během události při zadržení nejvýše 3 000 m³|Záleží na přítoku do nádrže|

### Co ve hře skutečně spočítat

Při plném výpočtu používat srážku, vsak, terén a síť odvodnění. Uvedené koeficienty pak nepřidávat podruhé. Nádrž sníží špičku průtoku jen tehdy, je-li včas dostupná a voda k ní skutečně doteče. Zadržená voda po skončení deště může ještě odtékat.

### Hráč potřebuje vysvětlení

Nabídnout přepínatelné mapy hloubky, směru toku, nasycení půdy, obsazení kanalizace a maximální dosažené hladiny. U zatopeného domu uvést čas, hlavní přítok a nejbližší omezení. Náhled plánované stavby počítat nad kopií stavu a označit nejistotu tam, kde chybí podklady.

<a id="k26"></a>

## 26 · Grafika, zvuk a čitelnost

Hráč před brodem čte sílu proudu z pěny, směr z plovoucích listů a hloubku z ponořených předmětů. Pokud pěna teče proti fyzice nebo viditelná hladina leží nad suchou silnicí, přestane hře věřit.

|Signál výpočtu|Vizuální nebo zvuková reakce|
|---|---|
|Výška hladiny a mokrá plocha|Vykreslit jen zaplavené části. U stěn nevyhladit vodu skrz překážku.|
|Rychlost a směr proudu|Posouvat drobnou kresbu povrchu, pěnu a listy podle vektoru proudu.|
|Prudká změna hladiny|Zvýšit lokální pěnu a zvuk přelivu. Samotný sklon dna nestačí.|
|Rychlost kola vůči vodě|Směrovat odstřik. V hlubokém brodu připojit přední vlnu a tlumení.|
|Doba od vyschnutí|Mokré skvrny a tmavší zemina pomalu mizí podle materiálu.|

### Jak propojit hladinu a vodopád

Horní a dolní oblast spojit měřeným průtokem. Při viditelném pádu jej lze po dobu letu evidovat v malé přechodné zásobě. Niagara vykreslí proud a tříšť podle stejného údaje. Vypnutí částic nesmí vypnout přítok do spodní tůně.

### Zkouška čitelnosti

Pustit stejnou situaci s nejvyšším a nejnižším detailem. V obou musí hráč rozeznat zatopenou cestu. Opakovat v noci a za deště. Směr proudu zobrazit na vyžádání šipkami a hloubku číslem, aby rozhodnutí nezáviselo pouze na rozlišení barev.

> Vizuální hladinu lze mezi dvěma fyzikálními kroky interpolovat. V měřicím režimu zobrazit i poslední potvrzenou hladinu, stáří údaje a odchylku od grafiky.

<a id="k27"></a>

## 27 · Rozdělení vlastního pluginu

Cílem je jediný zdrojový projekt FluidJenda. Každá hra používá konkrétní označenou verzi. Oprava výpočtu se vyzkouší v malé laboratoři a teprve poté ji převezmou ostatní projekty.

|Navržený modul|Odpovědnost|Závislost|
|---|---|---|
|FluidJendaCore|Čisté výpočty, čas, bilance, referenční testy.|Bez vykreslování a bez herních map.|
|FluidJendaRuntime|Správa světa, dotazy, události a ukládání.|Jádro a běhové části UE.|
|FluidJendaRender|Převod dat na hladinu, výpočet na GPU, měřicí zobrazení.|Dobrovolná cesta přes grafické rozhraní UE.|
|FluidJendaSoil|Vlhkost, zhutnění, sníh a stopy.|Jádro a události kontaktu.|
|FluidJendaVehicles|Převod údajů pro kola a karoserii.|Volitelné napojení na Chaos Vehicles.|
|FluidJendaEditor|Import, nástroje autora, měrky, kontrola mapy.|Pouze editor. Hra musí umět načíst připravená data bez něj.|

### Jak začít bez zbytečné složitosti

V E01 vytvořit pouze jádro a běhový modul. Zbývající hranice nejprve popsat rozhraním. Oddělit do dalších modulů až při skutečné potřebě. Pro přídavné funkce vyžadující jiné pluginy zvážit samostatné rozšiřující pluginy, aby strategie nemusela přibalovat vozidla.

### Jak sdílet změny

Do pracovního projektu vložit plugin do složky Plugins/FluidJenda. Ověřenou verzi připojit přes konkrétní revizi repozitáře nebo balíček vydání. Hra zaznamená revizi, verzi uložených dat a verzi UE. Aktualizaci nejprve zkusit na kopii uložené mapy. [S01](#s01)

<a id="k28"></a>

## 28 · Rozhraní pro hry a Blueprinty

Blueprint je vizuální skript, ve kterém autor spojuje funkce uzly. V něm má být možné přidat déšť, změnit stavidlo a zjistit průjezdnost. Opakovaný výpočet stovek tisíc buněk zůstane ve výkonné části doplňku.

### Návrh názvů pro implementaci

|Navržená funkce|Vstup a výstup|
|---|---|
|SampleWater|Poloha a vrstva → platnost, hloubka, výška hladiny, proud, čas a číslo kroku.|
|SampleGround|Bod kontaktu → výška opory, povrch, nasycení, únosnost, zbylá hloubka měkké vrstvy.|
|SubmitWheelPatch|Identita kola, interval, dráha kontaktu, zatížení a smyk → potvrzení přijetí.|
|SetGateOpening|Identita stavidla, otevření 0 až 1, čas a pořadí → naplánovaná změna.|
|ApplyTerrainEdit|Oblast, nová geometrie a revize → úspěch, nebo důvod odmítnutí a objem k přemístění.|
|ReadWaterBudget|Oblast a interval → počáteční stav, přítok, odtok, konečný stav, rozdíl.|
|OnFloodStateChanged|Přechod přes práh s časovou prodlevou → zpráva dopravě nebo správě města.|

### Pravidla pro chybějící data

Rozlišit platný suchý vzorek, platnou vodu, data po době platnosti a místo mimo známý model. Nula v neznámém podjezdu není důkaz průjezdnosti. U vozidla použít poslední platný vzorek po omezenou dobu a pak předem určené konzervativní chování.

> Uvedené názvy jsou návrhem rozhraní FluidJenda. V čistém projektu Unreal Engine takové uzly zatím nenajdeme. První krok implementace musí vytvořit a otestovat jejich skutečné podpisy.

<a id="k29"></a>

## 29 · Souřadnice, jednotky a přesnost

Výpočty uvnitř jádra budou v metrech, sekundách a kilogramech. Unreal Engine pro délku standardně používá centimetry. Převody soustředit do rozhraní, jinak stejná chyba změní hloubku stokrát a plochu desetitisíckrát. [S11](#s11)

|Kontrolní bod|Očekávaný výsledek|
|---|---|
|Jeden metr ve světě|100 cm na vstupu do prostorových souřadnic UE, zpět přesně 1 m.|
|Rychlost 36 km/h|10 m/s v jádře a 1 000 cm/s v rozhraní pracujícím v cm/s.|
|Průtok 250 l/s|0,25 m³/s, po 40 s přibylo 10 m³.|
|Čtverec 2 × 2 m, voda 5 cm|0,20 m³, tedy 200 litrů.|
|Tlak a síla|Ověřit jednotky konkrétní funkce Chaos na izolovaném tělese známé hmotnosti.|

### Kde bude počátek

Pro geografickou mapu zvolit ověřený převod do místního metrického systému. Uchovat souřadnice původu a transformaci do hry. Na grafickou kartu předávat hodnoty vztažené k blízkému počátku dlaždice. Při předání mezi dlaždicemi vyrovnat rozdílné výškové počátky, jinak vznikne na švu falešný jez.

### Tři body před načtením celé Plzně

Ověřit alespoň tři nekolineární orientační body a několik známých výšek. Projet tam i zpět převodem ze zdrojových souřadnic do mapy a zpět. Zkontrolovat východ, sever, svislou osu a znaménko sklonu. Body na obou stranách řeky nesmějí po převodu skončit na stejném břehu.

<a id="k30"></a>

## 30 · Velký svět bez mizení vody

World Partition načítá části světa podle zdrojů streamování, například polohy hráče. Fyzika povodí potřebuje vlastní rozhodování. Nádrž se může začít plnit daleko od kamery a za několik minut ovlivnit město. [S10](#s10)

### Tři úrovně podrobnosti

|Úroveň|Navržený první pokus|Co musí zachovat|
|---|---|---|
|Detail kontaktu|Buňky 2–5 cm pro pevný povrch a stopy v malé ploše u vozidla.|Profil, objem prohlubní a pevný podklad.|
|Aktivní voda|Mřížka 0,25–1 m podle překážek a měřeného výkonu.|Objem, průtok, směr proudu a časy zaplavení.|
|Povodí v dálce|Hrubší dlaždice nebo propojené zásobníky s křivkou objem–hladina.|Objem, zpoždění přítoku, kapacitu a důležité hráze.|

### Předání mezi dvěma mřížkami

Když jedna hrubá hrana sousedí se dvěma jemnými a jemná oblast provede dva kratší kroky, výsledný objem přes hrubou hranu je součtem všech čtyř přenosů. Na společném konci kroku se účet obou stran vyrovná. Převzorkování samotné výšky hladiny nestačí.

### Návrat hráče

Před přepnutím uložit stav hrubé oblasti ke stejnému okamžiku. Detailní buňky plnit podle skutečné dostupné plochy, s oddělením nepřipojených nádrží. Po převodu zkontrolovat objem a vodu za hrází. Původní oblast přestane být vlastníkem zásoby dříve, než se rozběhne nový krok.

> První dvě sousední oblasti musí mít stejnou velikost buněk a stejný čas. Jemnější přechody přidat až po průchodu testu s vlnou přes šev.

<a id="k31"></a>

## 31 · Procesor a grafická karta

Procesor je vhodný pro čitelný referenční výpočet a malé testy. Grafická karta umí zpracovat mnoho podobných buněk současně. Největší integrační riziko představuje čekání hry na data, která grafická karta ještě nedokončila.

### Pořadí práce v jednom kroku

1. Herní smyčka připraví seřazené vstupy s číslem kroku. Po dobu výpočtu je nemění.
2. Výpočet načte okrajové hodnoty a vytvoří přenosy přes hrany. Další průchod z nich sestaví nový stav.
3. Zmenšením dat vypočítá součty, nejvyšší rychlost a vzorky v místech kol či měrek. Úplná mřížka zůstane u výpočtu.
4. Výsledek se předá se značkou času. Vykreslení i fyzika poznají, ke kterému kroku patří.

### Jak zabránit čekání na grafiku

V UE může závislosti výpočetních průchodů řídit Render Dependency Graph. Pro návrat dat použít frontu dokončených vzorků. Nevyžadovat synchronní kopii celé mapy pro každé kolo. Skutečné zpoždění změřit v zabalené hře. [S02](#s02) [S12](#s12)

### Proč může jediný snímek vadit

Při 108 km/h ujede auto za 1/60 s půl metru. Vzorek starý dva snímky může patřit na opačnou stranu kaluže. Zkusit číst i předpokládanou dráhu kola. Pro kritické kontakty raději ponechat malou oblast na procesoru, pokud návrat není dost rychlý.

> Jedna fyzická oblast má právě jednoho vlastníka. Současný výpočet na CPU a GPU je přípustný pro porovnání, ale pouze jedna strana smí zapsat výsledný objem do světa.

<a id="k32"></a>

## 32 · Paměť a rozpočet snímku

Pro první odhad předpokládejme **48 bajtů na jednu buňku**. Dva stavy po třech 32bitových číslech vyžadují 24 bajtů. Dalších 24 připadá na terén, vlastnosti a část pracovních dat. Skutečné přenosy hran, pomocné textury, okraje, geometrie i kopie pro zobrazení mohou nároky podstatně zvýšit.

|Síť|Počet buněk|Odhad paměti|Šířka při kroku 0,5 m|
|---|---|---|---|
|256 × 128|32 768|1,5 MiB|128 m|
|512 × 512|262 144|12 MiB|256 m|
|1 024 × 1 024|1 048 576|48 MiB|512 m|
|2 048 × 2 048|4 194 304|192 MiB|1 024 m|
|4 096 × 4 096|16 777 216|768 MiB|2 048 m|

### Kolik času zbývá na vodu

Při 60 snímcích za sekundu trvá celý snímek 16,67 ms. Pro první měření zkusit cíl do 2 ms na výpočet vody na GPU a do 1 ms na práci CPU kolem doplňku. Samostatně měřit hladinu a efekty. Časy CPU a GPU se mohou překrývat. O výsledku rozhoduje celá hra.

### Jak měřit

Srovnat stejnou zaznamenanou jízdu s vypnutou vodou, samotnou fyzikou a celým vzhledem. Po zahřátí třikrát měřit 120 sekund. Uvést medián, 95. a 99. percentil, nejhorší snímek, paměť a zpoždění vzorků. Zkoušet Windows i macOS, u obou uvést rozlišení, verzi UE a grafické rozhraní. [S13](#s13)

> Jde o výchozí rozpočet. Pro cílové počítače zatím nebylo změřeno FPS, spotřeba paměti ani maximální použitelná plocha.

<a id="k33"></a>

## 33 · Ukládání, přehrávání a verze

Uložená hra musí zachovat i vodu na cestě mezi místy. Typickou chybou je uložení horní nádrže po odtoku a dolní ještě před příjmem. Rozdíl se projeví až po načtení.

### Obsah jednoho konzistentního snímku

|Blok|Povinné položky|
|---|---|
|Hlavička|Verze formátu, revize fyziky, kontrolní otisk mapy, simulovaný čas, číslo kroku.|
|Voda|Hloubky a průtoky, zásobníky v dálce, potrubí, přenosy čekající na potvrzení.|
|Půda a počasí|Rozdíly výšek, zhutnění, zásoba vody, sníh, led, sedimenty, plán počasí.|
|Stavby|Otevření stavidel, poruchy, čerpadla a časově rozpracované úpravy terénu.|
|Opakovatelnost|Pořadí vstupů, stav generátoru náhodných čísel a poslední zpracované události.|

### Postup při zápisu

Dokončit společný krok, pořídit neměnnou kopii a ověřit součty. Nejprve zapsat novou verzi do dočasného souboru, zkontrolovat čitelnost a až poté nahradit předchozí stav. Při změně formátu zachovat původní kopii. Nekompatibilní mapu odmítnout s jasným vysvětlením.

### Přehrávání a hra více hráčů

Pro testy lze přehrávat vstupy a porovnávat fyzikální ukazatele v toleranci. Různé grafické karty nemusí dojít ke shodným posledním bitům. Pro budoucí soutěžní režim má rozhodující stav spravovat server a klienti mohou dopočítávat vzhled. Potřebná šířka přenosu a opravy rozdílů jsou samostatná vývojová etapa mimo první vydání.

<a id="k34"></a>

## 34 · Nástroje pro autora mapy

Autor scény potřebuje v editoru odpovědět na tři otázky. Kudy voda poteče, kde ji něco zadržuje a jak poznám, že výsledek je chybný? Před jemným laděním vzhledu má vzniknout jednoduchý měřicí panel v češtině.

|Ovládací prvek|Praktické použití|
|---|---|
|Překryv výšek|Ukáže dno a koruny zdí v metrech. Kliknutí zobrazí původ výšky.|
|Řez mezi dvěma body|Profil podloží, hladina, překážky a průtočné otvory. Užitečné na nábřeží i v koleji.|
|Měrka a průřez|Záznam místní hloubky a součet průtoku přes zadanou čáru v m³/s.|
|Pozastavit a krokovat|Jeden krok výpočtu včetně seznamu přidaných a odebraných objemů.|
|Mapa stáří dat|Zvýrazní oblast, kde vozidlo používá opožděné údaje nebo kde se čeká na import.|
|Obnovit scénář|Vrátí počáteční stav a spustí stejný déšť i události ve stejném pořadí.|

### Kontrola před spuštěním mapy

Při importu vypsat buňky bez výšky, nulovou šířku otvorů, křížení nepropojených vrstev, osamocené výusti a zdroje bez časového rozsahu. Upozornit na zeď tenčí než mřížka bez samostatného popisu hrany. Při každém nálezu umožnit přesun kamery na souřadnice.

### Připravené šablony

Dodávat prázdnou nádrž, údolí, podjezd a měkkou cestu. Každá šablona má výchozí stav, krátký návod, sledované veličiny a seznam očekávaných výsledků. Změnu parametrů ukládat do samostatného profilu, aby kontrolní předloha zůstala opakovatelná.

<a id="k35"></a>

## 35 · Přejímací testy fyziky

Hodnoty níže jsou předběžná kritéria pro malé řízené scény. Při změně tolerance je třeba popsat důvod a znovu ukázat původní i nový výsledek. První kontrolu provést na procesoru ve dvojité přesnosti. V UE využít automatické testy. [S22](#s22)

|Test|Scéna a postup|Navržený výsledek|
|---|---|---|
|T01 Klid|Uzavřená nádrž, nerovné dno, 600 s bez přítoku.|Odchylka hladiny v trvale mokré části pod 1 mm, rychlost pod 0,001 m/s.|
|T02 Bilance|Uzavřená vlna, 600 s. Kontrola po každém kroku.|Nezáporná hloubka, konečná i průběžná odchylka do 0,01 % počáteční zásoby.|
|T03 Déšť|24 mm/h po 15 min na 2 000 m² bez odtoku.|Přírůstek 12 m³ s odchylkou nejvýše 0,012 m³.|
|T04 Příval|Trojúhelníkový přítok z kapitoly 11.|120 m³ s chybou do 0,12 m³. Opakovat s jiným časovým krokem.|
|T05 Průrva|Přímý kanál podle kapitoly 38. Porovnat čtyři hustoty sítě.|Chyba klesá v každém porovnání. Při 640 buňkách průměr pod 5 mm.|
|T06 Suchý břeh|Opakovat deset cyklů naplnění a vypuštění.|Žádné neplatné číslo, záporná hloubka ani nevysvětlený úbytek zásob.|
|T07 Hráz|Uzavřít výpust, poté ji otevřít a znovu zavřít.|Před otevřením žádný průsak. Úbytek odpovídá příjmu a vodě na cestě.|

> Při nulovém referenčním objemu pro malou kontrolní scénu použít absolutní toleranci 0,001 m³. Chybu pod mezí stále zaznamenat. Jakékoliv neplatné číslo zastaví test bez ohledu na součet.

<a id="k36"></a>

## 36 · Přejímací testy ve hře

Druhá skupina kontrol hledá chyby v propojení systémů. Každou scénu spustit se stejnými uloženými vstupy. Důležité jsou také první krok po načtení a první kontakt po příjezdu do oblasti.

|Test|Provedení a mez pro první prototyp|
|---|---|
|T08 Dlaždice|Pustit vlnu přes šev a porovnat s jednou souvislou mapou stejného rozlišení. Rozdíl přeneseného objemu do 0,1 %, bez viditelné stojaté čáry.|
|T09 Uložení|Uložit při otevírání hráze, pokračovat 60 s a porovnat s během bez načtení. Rozdíl zásoby do 0,01 %, žádná opakovaná událost.|
|T10 Kola|Zvednout jedno kolo nad zem. Bez kontaktu nesmí přibýt stopa. Při jízdě musí každé kolo reagovat na vlastní podklad.|
|T11 Koleje|Dvě uzavřené pravoúhlé stopy z kapitoly 18. Kapacita 400 l s odchylkou do 2 % při přesně zadaném profilu.|
|T12 Síť|Spustit tři varianty podjezdu. Po 300 s očekávat 9, 18 a 27 m³ s odchylkou do 0,1 %.|
|T13 Čas|Zopakovat scénu při 30, 60 a 120 snímcích za sekundu při stejných fyzikálních krocích. Rozdíl času příchodu do jednoho kroku.|
|T14 Grafika|Vypnout pěnu, odrazy a částice. Výška u měrek a rozhodnutí o průjezdnosti zůstanou stejná.|
|T15 Platformy|Stejný scénář na CPU a GPU, potom Windows a macOS. Navržený limit rozdílu maximální hloubky na mokrých měrkách 2 cm. Zvlášť hodnotit čelo.|

### Postup při neúspěchu

Uchovat poslední dobrý a první vadný krok, vstupy, profil výšek a revizi. Nejprve odstranit grafiku a obsluhu vozidla. Pokud chyba přetrvá, zmenšovat mapu při zachování jevu. Opravu doplnit testem, který na původní verzi selhal.

<a id="k37"></a>

## 37 · Co ověřil pokus s průrvou

Modelový přímý kanál má délku 80 m a jednotkovou šířku. V levé polovině stojí 1 m vody, pravá je suchá. V čase nula zmizí přepážka. Po 2 sekundách porovnáme vypočtenou hloubku ve středech buněk s analytickým Ritterovým řešením pro ideální vodorovné dno bez tření. [S15](#s15)

*Graf v PDF znázorňuje hodnoty z následující tabulky.*

|Buňky|Rozměr buňky|Průměrná absolutní chyba hloubky|Odchylka objemu|
|---|---|---|---|
|160|50 cm|8,719 mm|0 m³|
|320|25 cm|6,036 mm|0 m³|
|640|12,5 cm|3,908 mm|0 m³|
|1 280|6,25 cm|2,405 mm|asi 7,1 × 10^(-15) m³|

### Co z měření vyplývá

Při osminásobném počtu buněk klesla průměrná chyba přibližně 3,6krát. Objem zůstal blízko výchozích 40 m³ i na hrubé síti. Dobrá bilance sama tedy nezaručuje správný tvar vlny. Průměr přes celý kanál navíc zahrnuje klidné úseky a může zakrýt velkou místní chybu.

> Výsledky pocházejí ze samostatného jednorozměrného výpočtu v Pythonu. Nezahrnují svah, skutečnou stavbu, 2D rozliv, Unreal Engine ani měření rychlosti na grafické kartě.

<a id="k38"></a>

## 38 · Jak pokus zopakovat

Stačí Python 3 a knihovna NumPy. Následující krátký program je úplný. Vypíše pro každou síť počet buněk, jejich rozměr v metrech, průměrnou chybu v metrech a odchylku objemu v m³ pro šířku 1 m. Na krajích je nulový průtok vody. Čelo během testu k hranici nedojde.

```python
import numpy as np
g, T = 9.81, 2.0
def run(n):
    dx = 80 / n
    x = (np.arange(n) + 0.5) * dx - 40
    h = np.where(x < 0, 1., 0.)
    q = np.zeros(n)
    t = 0.
    while t < T:
        u = np.divide(q, h, out=np.zeros(n), where=h > 1e-10)
        a = np.abs(u) + np.sqrt(g*h)
        dt = min(T-t, 0.45*dx/a.max())
        s = np.maximum(a[1:], a[:-1])
        def flux(f, w):
            return (f[1:]+f[:-1]-s*np.diff(w))/2
        fh = np.r_[0., flux(q,h), 0.]
        p = g*h*h/2
        fq = np.r_[p[0], flux(q*u+p,q), p[-1]]
        h -= dt/dx*np.diff(fh)
        q -= dt/dx*np.diff(fq)
        assert h.min() >= 0 and np.isfinite(q).all()
        t += dt
    c = np.sqrt(g)
    exact = np.clip((2*c-x/T)/(3*c), 0, 1)**2
    return dx, np.mean(abs(h-exact)), abs(dx*h.sum()-40)
for n in (160,320,640,1280):
    print(n, run(n))
```

Ve vzorci pro přesné řešení je c = √(g·1 m). Čelo dosáhne po 2 s vzdálenosti přibližně 12,53 m od původní přepážky. V místě přepážky dává ideální řešení hloubku 4/9 m. Zaokrouhlení posledních míst se může mezi knihovnami lišit.

<a id="k39"></a>

## 39 · E01–E04 • První funkční údolí

Každá etapa má jeden pozorovatelný výsledek. Dokončení se dokládá reprodukovatelnou scénou a protokolem. Ověření v editoru doplní běh v samostatně sestavené hře.

### E01 • Prázdný doplněk a měřicí mapa

Založit samostatný testovací projekt UE, dva základní moduly a mapu Údolí v pravém měřítku. Vystavit dotaz na konstantní hladinu známé výšky. Uložit verzi nástrojů a ověřit čisté sestavení po novém stažení. Zatím žádné vozidlo ani grafický výpočet. Výstupem je měrka ukazující stejnou hloubku v editoru a ve hře.

### E02 • Referenční voda

Převést jednorozměrný příklad z kapitoly 38 do jádra a srovnat chyby na všech čtyřech sítích. Potom přidat druhý směr, uzavřené stěny a průřez průtoku. Otočit zkušební kanál o 90° a ověřit shodu. Projít T05, u 2D řešení porovnat každý příčný řádek při shodném kroku.

### E03 • Reliéf a spolehlivost

Přidat proměnlivé dno, mokré a suché oblasti, stabilní krok a bilanci zdrojů. Zapnout kontrolu neplatných hodnot po každém kroku. Povinné jsou T01–T04 a T06. Při chybě zastavit na první problémové hraně. Zobrazit původní i nové hodnoty a odebraný objem.

### E04 • Stavby a interakce

Přidat kreslení překážky, stavidlo, řízenou průrvu a jeden propustek. Ověřit T07 a opakovatelnou změnu sjízdnosti dvou tras pomocí měrek. Výpočet musí fungovat i se zcela vypnutými efekty a se stejnou vodou po uložení.

> Po E04 je možné rozhodnout, zda proudění stačí pro plánovaný způsob hraní. Teprve teď má smysl investovat do vzhledu řeky a náročnějšího výpočtu.

<a id="k40"></a>

## 40 · E05–E09 • Od vody k jízdě

### E05 • Hladina a srozumitelné efekty

Napojit vykreslenou hladinu, pěnu a zvuk na potvrzený stav. Přidat testovací přepínač hrubé mřížky a zobrazit rozdíl mezi výškou grafiky a vzorky. Ověřit T14, včetně suchého prostoru za zdí. Vytvořit záznam přejezdu se stejnou kamerou pro další měření.

### E06 • Rozhodnutí o grafické kartě

Změřit 256 × 128, 512 × 512 a 1 024 × 1 024 buněk. Zapsat délku simulovaného času za reálnou sekundu a dobu práce CPU. Pokud procesor vyhovuje cíli první hry, přesun na GPU odložit. Jinak převést nejprve tok přes hrany, potom aktualizaci buněk. Porovnat T05 a T15 a zachovat referenční výpočet.

### E07 • Počasí a povodí

Napojit časový průběh srážek, materiály, omezený vsak a jednu vpusť. Ověřit T03 a T12 včetně případu zaplněné sítě. Přidat přehled zdrojů a uložit výchozí bouřku. Z této etapy může vzniknout první samostatná ukázka městského zatopení.

### E08 • Měkký terén

Vytvořit rovnou zkušební dráhu a zátěžovou desku. Změřit zaboření při rostoucím zatížení a návrat po odlehčení. Přidat trvalou stopu, valy a lokální kapacitu pro vodu. Projít T11, odejít z oblasti a zkontrolovat profil po návratu.

### E09 • Vozidlo

Zapojit jediný automobil se čtyřmi samostatnými kontakty. Začít jízdou na suchu, potom přidat odpor bahna, brod a proud. Ověřit T10, R1–R6 a T13. Pokud ztrácí kola kontakt s vizuální stopou, nejprve opravit geometrii opory. Změnou výkonu motoru by se příčina skryla.

<a id="k41"></a>

## 41 · E10–E13 • Rozšíření a vydání

### E10 • Zimní povrch

Přidat sněhovou vrstvu, stlačení, vodní ekvivalent a omezenou rychlost tání. Zopakovat příklad z kapitoly 19 s průjezdem i bez něj. Dokončení vyžaduje stejnou celkovou vodní zásobu po roztání při vypnutých ztrátách a odlišnou odezvu vozidla na ledu a sněhu.

### E11 • Sedimenty a eroze

Zavést jednu zrnitost a stabilní bilanci zeminy. Změřit odnesenou hmotu přes výstupní průřez a porovnat dva časové kroky. Eroze musí jít samostatně vypnout. Tuto etapu lze odložit, pokud první hra nepotřebuje dlouhodobé změny koryt.

### E12 • Rozsáhlé mapy

Ověřit T08, T09 a T15. Nejprve propojit dvě dlaždice, poté přidat hrubou oblast a detailní okno. Vyzkoušet rychlý přesun kamery i vozidla. Změřit okamžik nejvyšší paměti při výměně. Až po úspěšném předání zásob zpracovat pilot u Radbuzy a vzdálené povodí strategie.

### E13 • Použitelnost v další hře

Dokončit import, české popisy parametrů, šablony a převod uložených stavů. Do čistého projektu bez rallye přidat pouze vodu. V projektu vozidel spustit stejnou bouřku. Vydání označit konkrétní verzí UE, seznamem ověřených platforem a známými omezeními.

|Požadovaná ukázka|Doporučená cesta|
|---|---|
|Přelití hráze|E01–E05, bez zimy a modelu bahna|
|Městský podjezd|E01–E07, pro širší mapu přidat E12|
|Rallye v bahně|E01–E09, pro zimní trať E10|
|Strategie s výstavbou|E01–E07, síť odvodnění, změny terénu, E12–E13|

<a id="k42"></a>

## 42 · Rizika a hranice projektu

Vývoj bez placených doplňků omezuje závislosti a dává kontrolu nad herními pravidly. Nejdražší částí bude čas potřebný na ověřování chování při kombinaci několika systémů. Každé riziko proto dostává konkrétní rozhodovací zkoušku.

|Riziko|Včasný signál|Co udělat|
|---|---|---|
|Výpočet zvládá jen malou mapu|Délka kroku roste rychleji než plocha.|Změřit počet vnitřních kroků, omezit aktivní oblast, zjednodušit vzdálené povodí.|
|Přenos dat brzdí řízení|Vůz reaguje na brod pozdě.|Zaznamenat stáří vzorků, ponechat kritický kontakt na CPU.|
|Zdrojová data jsou hrubá|Voda teče skrz násep nebo po mostovce.|Doplnit popis hrany a propustku, ověřit řezy.|
|Propojení dvou her mění výsledky|Stejná scéna vykazuje jiný objem.|Porovnat verze pluginu, pořadí vstupů a profily materiálů.|
|Složitost přeroste možnosti projektu|Nedaří se dokončit první scénu.|Odložit erozi, 3D tříšť a podzemní vodu. Zachovat měřitelný brod s hrází.|
|Změna verze UE rozbije plugin|Editor funguje, samostatná hra selže.|Držet známou funkční revizi, migraci ověřovat odděleně na čistém projektu.|

### Rozhodnutí před první větší mapou

Vybrat cílovou snímkovou frekvenci, minimální počítač a největší oblast, ve které hráč současně může změnit proudění. Rozlišit požadavek na vývoj na macOS od vydání macOS verze. Pro každou zvolenou platformu získat skutečný protokol.

> Doporučené pořadí investic je správná bilance, hratelná interakce, opakovatelnost, výkon a nakonec další fyzikální jevy. Do té doby nelze spolehlivě odhadnout termín celého systému.

<a id="k43"></a>

## 43 · Jak zadávat práci při vibecodingu

Nejúčinnější zadání obsahuje známý počáteční stav, jednu změnu, očekávaný výsledek a způsob ověření. Asistent může připravit kód a automatické testy. V prostředí bez Unreal Engine je nutné oddělit úspěšný výpočet od skutečně spuštěné hry.

### Připravené zadání pro E01

> Projdi repozitář FluidJenda a dokumentaci kapitol 5, 27 až 29 a 39. Zjisti dostupnou verzi Unreal Engine a nástrojů. Vytvoř minimální projektovou strukturu pluginu s odděleným jádrem a běhovým modulem. Přidej test převodu jednotek a dotaz na známou hladinu. Měrka nad dnem 310,7 m při hladině 311,0 m musí ukázat 0,30 m. Ověř i suchý bod a bod mimo model. Zapiš přesně, co se podařilo sestavit a spustit. Nepřidávej placené závislosti, vozidla ani výpočet na GPU.

### Připravené zadání pro E02

> Použij referenční pokus v kapitole 38. Přenes výpočet do samostatně testovatelného jádra C++. Změř čtyři sítě, vypiš průměrnou chybu, minimum hloubky a odchylku objemu. Uveď rozdíl proti kapitole 37. Po shodě rozšiř kanál na obdélník se zrcadlovými bočními stěnami a ověř oba směry. Neměň tolerance jen kvůli úspěšnému testu.

### Co má obsahovat odevzdaná etapa

- Přehled změněných souborů a stručný český návod, jak si výsledek vyzkoušet.
- Verzi enginu, operační systém, revizi kódu a přesnou scénu.
- Tabulku očekávaných a skutečných hodnot, selhání a neprovedené zkoušky.
- Odkaz na záznam nebo snímek, pokud se mění vzhled. U fyziky také číselný protokol.
- Nejmenší další úkol, který odstraní konkrétní nejasnost nebo ověří další vlastnost.

<a id="k44"></a>

## 44 · Slovníček a orientace v pojmech

|Pojem|Jak mu rozumět při vývoji hry|
|---|---|
|Plugin|Doplněk, který se připojí k projektu a přidá nové funkce.|
|Blueprint|Vizuální skript, jehož uzly může autor v editoru spojovat do herních pravidel.|
|CPU a GPU|Hlavní procesor a grafický procesor. První řídí obecný výpočet, druhý umí zpracovat mnoho podobných úloh souběžně.|
|Compute shader|Malý výpočetní program běžící na grafickém procesoru. Může například zpracovat přenos vody mezi buňkami.|
|Solver|Výpočetní část, která z dnešního stavu a vstupů určí další stav.|
|SWE|Rovnice mělké vody. Na ploše počítají hloubku a vodorovný pohyb zprůměrovaný přes hloubku.|
|CFL|Vztah mezi rychlostí šíření signálu, velikostí buněk a časovým krokem. Pomáhá určit bezpečně krátký krok numerické metody.|
|Hydrogram|Průtok v čase, například průběh přívalové vlny.|
|Výšková mapa|Síť výšek. Bez doplnění nepopíše dvě různé úrovně pod stejným místem.|
|Dlaždice|Část světa, kterou lze načíst, přepočítat a uložit nezávisle při správném předání okrajů.|
|Kolizní povrch|Povrch, o který se skutečně opírá pneumatika nebo jiné fyzikální těleso.|
|Kalibrace|Nastavení parametrů podle měření. Ověření pak musí proběhnout i na jiném příkladu.|
|Regresní test|Opakovatelná kontrola dříve funkčního chování po změně kódu.|
|95. percentil|Hodnota, pod kterou leží přibližně 95 % měření. Ukáže i zpomalení, která průměr schová.|
|MCP|Protokol pro propojení asistenta s nástroji. Ovládání editoru záleží na konkrétním připojení. Výpočet vody na něm nezávisí.|

<a id="k45"></a>

## 45 · Unreal Engine a jeho rozhraní

Odkazy vedou na dokumentaci Epic Games a výukové materiály Epic Developer Community. Čísla v kapitolách odkazují na jednotlivé položky. Online dokumentace se průběžně mění. Při implementaci vždy vybrat verzi odpovídající projektu.

- <a id="s01"></a>**S01** · [Práce s pluginy v UE](https://dev.epicgames.com/documentation/unreal-engine/working-with-plugins-in-unreal-engine)
- <a id="s02"></a>**S02** · [Vlastní programy pro GPU v pluginu](https://dev.epicgames.com/documentation/unreal-engine/overview-of-shaders-in-plugins-unreal-engine?lang=en-US)
- <a id="s03"></a>**S03** · [Water System a vodní plochy](https://dev.epicgames.com/documentation/en-us/unreal-engine/water-system-in-unreal-engine)
- <a id="s04"></a>**S04** · [Water Advanced, zařazení a závislosti](https://dev.epicgames.com/documentation/unreal-engine/API/PluginIndex/WaterAdvanced)
- <a id="s05"></a>**S05** · [Předpočítaná simulace řeky v UE](https://dev.epicgames.com/community/learning/tutorials/Y5J6/unreal-engine-baked-river-simulations-overview-and-quick-start)
- <a id="s06"></a>**S06** · [Niagara Fluids, 2D a 3D šablony](https://dev.epicgames.com/documentation/unreal-engine/niagara-fluids-reference-in-unreal-engine)
- <a id="s07"></a>**S07** · [Nastavení vozidel a kol v Chaos Vehicles](https://dev.epicgames.com/documentation/unreal-engine/how-to-set-up-vehicles-in-unreal-engine)
- <a id="s08"></a>**S08** · [Stav kol a prokluz v rozhraní vozidla, UE 5.6](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/ChaosWheeledVehicleMovementComponent?application_version=5.6)
- <a id="s09"></a>**S09** · [Chaos Destruction a rozpad objektů](https://dev.epicgames.com/documentation/en-us/unreal-engine/destruction-overview)
- <a id="s10"></a>**S10** · [World Partition a načítání světa](https://dev.epicgames.com/documentation/unreal-engine/world-partition-in-unreal-engine)
- <a id="s11"></a>**S11** · [Jednotky používané v Unreal Engine](https://dev.epicgames.com/documentation/unreal-engine/units-of-measurement-in-unreal-engine?lang=en-US)
- <a id="s12"></a>**S12** · [Render Dependency Graph a plánování průchodů](https://dev.epicgames.com/documentation/unreal-engine/render-dependency-graph-in-unreal-engine)
- <a id="s13"></a>**S13** · [Timing Insights pro měření času CPU a GPU](https://dev.epicgames.com/documentation/unreal-engine/timing-insights-in-unreal-engine)

<a id="k46"></a>

## 46 · Výpočty, příklady a mapová data

Pro numerické postupy jsou výchozím bodem odborné publikace. Odkazy na jiné simulátory slouží ke srovnání principů. Návrh nevyžaduje instalaci těchto programů ani převzetí jejich zdrojových kódů.

- <a id="s14"></a>**S14** · [Audusse a kol. • Hydrostatická rekonstrukce a zachování klidné hladiny](https://publications.imp.fu-berlin.de/478/)
- <a id="s15"></a>**S15** · [Delestre a kol. • SWASHES, analytická řešení pro kontrolu mělké vody](https://arxiv.org/abs/1110.0288)
- <a id="s16"></a>**S16** · [USACE • HEC-RAS, průrva v hrázi a dvourozměrná oblast](https://www.hec.usace.army.mil/confluence/rasdocs/hgt/latest/tutorials/2d-unsteady-flow/dam-breach-analysis-with-2d-areas)
- <a id="s17"></a>**S17** · [US EPA • SWMM, srážkový odtok a síť odvodnění](https://www.epa.gov/water-research/storm-water-management-model-swmm)
- <a id="s18"></a>**S18** · [Project Chrono • SCM, parametry deformovatelné půdy](https://api.projectchrono.org/development/classchrono_1_1vehicle_1_1_s_c_m_terrain.html)
- <a id="s19"></a>**S19** · [Grand Tour Pilsen • Zdroje terénu a dat, revize 3f86d21](https://github.com/JendaNDT/Grand-Tour-Pilsen/blob/3f86d218cdb3aa2397a2dd87765733f16220c5fa/README.md)
- <a id="s20"></a>**S20** · [Grand Tour Pilsen • Výškový profil Anglického nábřeží, revize 3f86d21](https://github.com/JendaNDT/Grand-Tour-Pilsen/blob/3f86d218cdb3aa2397a2dd87765733f16220c5fa/docs/nabrezi.md)
- <a id="s21"></a>**S21** · [Epic Games • Vztlak a pomocné koule ve Water System](https://dev.epicgames.com/documentation/unreal-engine/water-buoyancy-component-in-unreal-engine)
- <a id="s22"></a>**S22** · [Epic Games • Automatizované testy v UE](https://dev.epicgames.com/documentation/unreal-engine/automation-test-framework-in-unreal-engine)

### Poznámka k původu hodnot

Výpočetní příklady, zkušební prahy, rozdělení modulů a plán E01–E13 jsou součástí tohoto návrhu. Podklady Grand Tour Pilsen jsou odkázány na konkrétní revizi. Při importu geografických dat je třeba samostatně zachovat údaje o zdrojích jednotlivých vrstev a ověřit podmínky jejich dalšího použití.
