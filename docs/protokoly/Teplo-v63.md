# v63 · Teplota a změny skupenství

[Plán](../Plan-v58-v64.md#v63) · [Opakování pokusů](../../Lab/Thermal/README.md) · [Soubory vydání](https://github.com/JendaNDT/FluidJenda/releases/tag/v63) · [První sestavení UE5](../Start-UE5-v63.md)

**Výsledek.** V samostatném jádře vycházejí teploty, hmotnosti i tepelná bilance uvnitř mezí v63. Při zamrznutí se uzavře průtočný profil a při oblevě se znovu otevře. Uzavřená komora vrací kapky přes výpočet v58. Otevřená vykazuje odchozí vodu i energii. Všechny pokusy proběhly při 101 325 Pa. Doby změn jsou výsledkem zvolených výkonů a rychlostí přenosu. Pro skutečnou nádobu je potřeba tyto parametry změřit.

## Ověření

Šest pokusů běží po dobu 60 s s kroky 50 a 25 ms. Záznam ukládá 601 vzorků na běh, bilance se kontroluje v každém kroku. Čísla v následující tabulce patří ke kroku 50 ms.

| Pokus | Zadání | Výsledek |
|---|---|---|
| Vyrovnání teplot | 100 g při 10 °C a stejná tepelná kapacita při 30 °C, izolovaná dvojice | 19,999585 a 20,000415 °C. Přenos 4 179,83 J. Cíl 20 ± 0,1 °C. |
| Mráz a obleva | 100 g při 5 °C, 30 s chladit výkonem 1 216,5 W a stejně dlouho ohřívat | Při −5 °C je všech 100 g led, po návratu na 5 °C všech 100 g voda. Výška vzroste z 10,001 na 10,905 mm a vrátí se zpět. |
| Tání | 100 g ledu při 0 °C, dodat 33 355 J rovnoměrně během minuty | V polovině po dodání 16 677,5 J zbývá 50,000 g ledu. Cíl 50 ± 1 procentní bod. Teplota zůstává na bodu tání. |
| Uzavřená komora | 300 g při 60 °C, víko 10 °C, deset cyklů | Zpět dopadlo 19 kapek po 0,1 g. Žádný únik. Konečná teplota vody 55,890 °C. |
| Otevřená komora | Totéž s odvětráním | Vráceno 10 kapek. Odchází 1,057405 g a 2 745,84 J. Konečná teplota vody 55,769 °C. |
| Var | 100 g při 100 °C, výkon 25 W, bez chlazení víka | 1 500 J vytvořilo 0,664599 g páry. Odpovídá 1 500 / 2 257 000 kg. |

Při nulovém toku platí mez 10⁻⁶ J, jinak 0,1 % součtu absolutních tepel. Největší absolutní chyba ve všech dvanácti bězích byla pod 3,58 × 10⁻⁹ J a hmotnostní chyba pod 8,47 × 10⁻¹⁵ kg. Podíly ledu, veškeré kapalné vody včetně filmu a mlhy a páry jsou nezáporné se součtem 1. Při kontrole celkové hmotnosti se přičte také odtok. Jednotkový test samostatně kontroluje stav bez buzení.

### Citlivost na časový krok

| Komora a krok | Odpařeno (g) | Kondenzace (g) | Zpět (g) | Film (g) | Pára (g) | Únik (g) | Teplo víka (J) |
|---|---:|---:|---:|---:|---:|---:|---:|
| Uzavřená 50 ms | 2,02666 | 1,94082 | 1,9 | 0,04082 | 0,08584 | 0 | 4 959,14 |
| Uzavřená 25 ms | 2,01017 | 1,92289 | 1,9 | 0,02289 | 0,08728 | 0 | 4 913,37 |
| Otevřená 50 ms | 2,16362 | 1,04828 | 1,0 | 0,04828 | 0,05793 | 1,05741 | 2 678,39 |
| Otevřená 25 ms | 2,14632 | 1,02718 | 1,0 | 0,02718 | 0,05923 | 1,05991 | 2 624,50 |

Poloviční krok změnil množství odpařené vody v uzavřené komoře o 0,81 %. Počet kapek zůstal shodný. Rozdíl ve filmu je významný vůči jeho malé zbývající hmotnosti. Test ukazuje citlivost na časové dělení. Pro kalibraci rychlosti odpařování je nutný nezávislý experiment.

## Co počítá jádro

**Entalpie a přenos.** Nula odpovídá kapalné vodě při 273,15 K. Na kilogram ledu při bodu tání připadá −333 550 J. Mezi tímto stavem a nulou zůstává teplota konstantní a hmotnost ledu je −H / 333 550. Pro vodu používáme 4 180, pro led 2 100 a pro páru 1 860 J/(kg·K). Při 373,15 K je měrné teplo vypaření 2 257 000 J/kg. Přenos kapaliny mezi dvěma komorami přenáší její měrnou entalpii. Při změně hustoty se přepočítá objem.

**Těleso.** Hmotu s konečnou tepelnou kapacitou reprezentuje jeden uzel. V prvním pokusu má 418 J/K jako 100 g vody. Přes společnou plochu přejde G × rozdíl teplot × čas kroku. Obě strany účtují stejné množství s opačným znaménkem. G = 35 W/K zahrnuje geometrii a odpor kontaktu. Vedení uvnitř tělesa prostorově neřešíme. Krok omezují kapacity, výměna plynu a odhad viskózního omezení na rozteči 1 cm. Ohřívač, okolí, dodaná disipace a teplo odvedené termostatem jsou samostatné položky.

**Led a hladina.** Dno má 10 × 10 cm. Led o hustotě 917 kg/m³ určuje ekvivalentní tloušťku a objem vody vytlačený podle hmotnosti ledu. Průtočný podíl a dostupnou plochu pro vlnění aproximujeme podílem kapalné hmotnosti v nádrži. Odečet pro zimní povrch vrací i výšku vodního ekvivalentu. Plovoucí kry, únosnost, tříštění, podchlazení a zpětná vazba na proud v krajině zůstávají otevřené. Řez v přehrávači i Blenderu zobrazuje ekvivalentní vrstvy.

**Pára.** Plyn nad hladinou zabírá 4 litry rozdělené na dvě stejně velké zóny. Přenos mezi nimi nese hmotnost a entalpii. Hustotu při nasycení odhadujeme Buckovou rovnicí pro vodu a stavovou rovnicí ideálního plynu. U hladiny rozhoduje rozdíl mezi nasycením a místní koncentrací. Odpaření je omezeno dostupnou vodou a teplem nad bodem tání. Při varu jde přebytek entalpie do páry. Nedostatek kapacity při pevném tlaku nebo pokus ponechat méně než 10 g v nádrži odmítne celý krok. Tlak v uzavřené tlakové nádobě a stlačitelnost vzduchu nejsou součástí výpočtu. Uzavření zde znamená nulový únik vody.

Jeden cyklus trvá 6 s. První 3 s je povrchový přenos 1 l/s, další 3 s nulový. Výměna zón má koeficient 1,5 l/s, kondenzace 2 l/s a volitelný odvod 1 l/s. Tyto koeficienty násobí koncentrace či jejich rozdíly v kg/m³. Na víku se účtuje rozdíl mezi entalpií odebrané páry a kapaliny při teplotě víka. Vizuální kapky se řídí hmotností filmu. Plyn sám je neviditelný. Ve výchozích záznamech se veškerý kondenzát zachytí na víku.

**Mlha.** Volitelně část kondenzátu vznikne v ochlazeném vzduchu u víka. Kapky mají teplotu víka a přecházejí na jeho povrch s časovou konstantou 2 s bez druhého započtení skupenského tepla. Pro modelový poloměr 10 µm, účinnost extinkce 2 a koncentraci kapalné hmotnosti C v kg/m³ vychází koeficient útlumu 3 × 2 × C / (4 × 10⁻⁵ × 1 000) v m⁻¹. Test při podílu 25 % ověřuje nulový útlum samotné páry, vznik mlhy a po zastavení kondenzace pokles její hmotnosti na 1/e za 2 s. Horní zónu považujeme za homogenní. Prostorové vykreslení vyžaduje UE5.

**Návrat kapek.** Po dosažení 0,1 g se nejvýše jednou za krok uvolní kapka na kapalnou hladinu. Při záporné entalpii nádrže zůstane na víku. Okamžitý dopad z ekvivalentní výšky 5 cm zpracuje SurfaceExchange::LandWaves nad pomocnou klidnou mřížkou v58 při referenční hustotě 1 000 kg/m³. Až po přijetí přesuneme hmotnost a entalpii z filmu do nádrže. Impulz události je dostupný pro další použití. Samostatná komora neudržuje historii vln ani nepřičítá mechanickou energii dopadu jako zdroj tepla.

## Data, obnova a rozhraní

- Materiálová tabulka v [Thermal.cpp](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Thermal.cpp) používá zaokrouhlené technické hodnoty pro čistou vodu při 0, 4, 20, 40, 60, 80 a 100 °C. Hustotu, vodivost a viskozitu interpolujeme lineárně. Kontroly reprodukují 0,001002 Pa·s při 20 °C a 0,000354 Pa·s při 80 °C. Jde o kontrolu tabulky, přesnost vůči laboratornímu měření není vyhodnocena. Led podporujeme do −20 °C. Jiný tlak je nepodporovaný.
- Import starší uložené oblasti s jedinou mřížkou vody převezme hmotnost při původní hustotě, nastaví 293,15 K a vytvoří samostatnou komoru. Zachová původní data. Geometrii, proud a vlny oblasti do ní nepřenáší. U směsí přijímáme do tepelné komory jen čistou vodu. Pro roztok z v62 umí DrySolution odděleně odebrat zadanou dávku vody z horní vrstvy při 20 °C a vyčíslit potřebné vnější teplo. Po odebrání 1 g z 300 g vody a 100 g složky zůstává 299 g vody a 100 g složky. Olej a křivky změn skupenství směsí jsou nepodporované.
- Při 30, 60 a 120 FPS používáme shodný vnitřní krok 1/120 s. Seskupení 4, 2 a 1 kroku, změna frekvence čtení i načtení v polovině cyklu dávají shodný konečný stav a stejná ID a pořadí událostí. Úroveň detailu mění pouze frekvenci prezentace. Po načtení se jednorázové události znovu nevysílají. Poškozený soubor, chybná mapa a nestabilní krok zachovají původní stav.
- Na Windows a Linuxu prošlo 236 testů samostatného jádra. CI porovnává všech 12 záznamů a na Linuxu pokračuje z uložených stavů Windows. Všechny nové testy prošly i s AddressSanitizer a UndefinedBehaviorSanitizer. Komponenta UE5 připravuje odečet, parametry materiálu a události. Ověření Blueprintů, mapy, grafiky a zvuku v enginu čeká na PC s UE5.
