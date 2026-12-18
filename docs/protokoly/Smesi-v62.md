# v62 · Oddělování oleje a rozpouštění ve vodě

[Plán](../Plan-v58-v64.md#v62) · [Reprodukce](../../Lab/Mixtures/README.md) · [Přehrávač, Blender a data](https://github.com/JendaNDT/FluidJenda/releases/tag/v62) · [První sestavení UE5](../Start-UE5-v62.md)

**Závěr.** V samostatné nádrži se promíchaný olej vrátí nad vodu. Obě sítě předpovídají výšku rozhraní do jedné buňky. Čas oddělení se s jemností sítě výrazně mění. Rozpouštění a promíchání jsou dvě různé veličiny. I po uvolnění téměř celé dávky zůstávají místa s odlišným složením. Výsledky popisují zvolené modely při 20 °C. Kalibrace na skutečné kapaliny i zkouška v UE5 zůstávají otevřené.

## 1 · Voda a olej

Nádrž 100 × 100 mm s pevným víkem ve výšce 70 mm. Voda 500 g při 1 000 kg/m³ zabírá 500 ml, olej 180 g při 900 kg/m³ zabírá 200 ml. V klidu očekáváme vodu do 50 mm a nad ní 20 mm oleje. Rozteče 2,5 a 2 mm dávají 8 a 10 buněk přes olej. Údaj o výšce je součet příspěvků vody ve středním sloupci. Při rozptýleném oleji ukazuje ekvivalentní výšku, nikoli souvislou hranici.

Každý běh trval 60 s. Ustálení je první vzorek, od něhož do konce platí současně nejvýše 2 ml oleje pod 50 mm, nejvýše 1 mm/s maximálního výměnného toku a chyba středního sloupce nejvýše jedna rozteč. První dvě meze jsem zvolil pro toto porovnání. Vzorkování po 0,1 s. Překryv je součet menších objemů v buňkách obsahujících obě fáze.

| Běh | Rozteč a krok | Ustálení | Voda ve středu na konci | Tok na konci (mm/s) | Olej pod 50 mm (ml) | Překryv (ml) |
|---|---|---:|---:|---:|---:|---:|
| Promíchaný | 2,5 mm, 10 ms | 3,4 s | 50,087 mm | 0,01661 | 0,6400 | 1,2800 |
| Jemná síť | 2 mm, 10 ms | 7,2 s | 50,109 mm | 0,01904 | 0,6400 | 1,2799 |
| Poloviční krok | 2,5 mm, 5 ms | 3,2 s | 50,102 mm | 0,01107 | 0,5100 | 1,0200 |
| Zpočátku olej dole | 2,5 mm, 10 ms | 3,3 s | 50,000 mm | 0,000051 | 0,0293 | 0,0587 |
| Zatřesení | 2,5 mm, 10 ms | nesplněno | 49,942 mm | 0,10545 | 2,0219 | 4,0437 |

V základním běhu ubývá pod rozhraním ze 151,797 ml v čase 0 na 2,304 ml po 3 s. Při zatřesení má nádoba nejprve zrychlení (8, 4, −12) m/s² po dobu 0,6 s, dále stojí. Po 60 s zbývá nad limitem 0,0219 ml. Mez ponecháváme. Před použitím ve hře je potřeba prověřit vliv omezení toku, sítě a smáčení na čas oddělení.

**Model.** Omezený protisměrný pohyb dvou fází v pevném objemu. Pro každou stěnu buněk počítáme pohyblivosti mᵢ = k/μᵢ a společný tlakový gradient Σ(mᵢ Fᵢ)/Σmᵢ. Síly zahrnují efektivní tíhu a opačné příspěvky potenciálu rozhraní odvozeného z tloušťky sloupce a rozdílů objemových podílů. Výměna přes stěnu má stejný objem v obou směrech. Posun omezujeme na 0,45 rozteče za krok a tok podle dostupnosti fází. Největší vzorkované reziduum součtu rychlostí před omezením bylo 1,05 × 10⁻¹⁴ m/s nebo menší. Na rovném klidném rozhraní je tok nulový. Odečet tlaku je hydrostatický. Plné pole hybnosti, turbulence, vzduch nad hladinou a emulze jsou mimo tento model.

Základní hustoty a dynamické viskozity 0,001 a 0,065 Pa·s přebíráme z předvoleb v53. Efektivní propustnost 3,2 × 10⁻⁶ m², mezifázové napětí 0,025 N/m a neutrální úhel 90° jsou parametry pokusu. Změna úhlu na 65° mění podíly u stěny. Test ověřuje citlivost, přesnost menisku vyžaduje měření. Kapka je skupina buněk s podílem oleje nad 50 % spojených stěnami bez dotyku víka. Průměr odpovídá kouli se stejným objemem oleje v této skupině. Při 1 ml oleje dostaneme varování ThinLayer a celých 0,9 g zůstane ve výpočtu.

**Vztlak.** Kvádr 20 × 20 mm od výšky 40 do 85 mm protíná 4 ml vody a 8 ml oleje. Bez kapilární síly vychází 9,81 × (0,004 + 0,0072) = 0,109872 N. Test souhlasí do 10⁻¹² N, tedy uvnitř tolerance 5 %. Jde o odečet pro osově orientovaný kvádr bez zpětného vytlačování kapaliny.

## 2 · Rozpouštění

Pro 300 g vody a 100 g suché modelové složky dává homogenní roztok 25 % a objem 400 / 1,105 ≈ 361,99 ml. Při použití 100 g medu s předpokládanými 18 % vody máme 318 g vody a 82 g rozpustné složky. To dává 20,5 %. Hmotnosti nerozpuštěné a rozpuštěné části sčítáme pro bilanci. Do objemu kapaliny patří pouze voda a rozpuštěná část podle lokální hustoty.

| Běh | Síť, krok | Rozptyl ve 12 s | Rozptyl v 60 s | Podíl v 60 s | Objem v 60 s |
|---|---|---:|---:|---:|---:|
| Klid | 16³, 10 ms | 0,054765 | 0,026641 | 25 % | 361,879 ml |
| Střídavé míchání | 16³, 10 ms | 0,007250 | 0,002961 | 25 % | 361,733 ml |
| Jemná síť | 24³, 10 ms | 0,012553 | 0,005099 | 25 % | 361,730 ml |
| Poloviční krok | 16³, 5 ms | 0,006923 | 0,002822 | 25 % | 361,734 ml |
| Med s vodou | 16³, 10 ms | 0,005467 | 0,002229 | 20,5 % | 368,657 ml |

Rozptyl hmotnostního zlomku vážíme hmotností kapaliny. Zpočátku je nulový, protože dávka na dně ještě není v roztoku. Po uvolnění vzroste a následně klesá. Žádný z pěti běhů nedosáhl do minuty současně rozptylu pod 10⁻⁵ a zbytku pod 1 mg. Míchání snížilo konečný rozptyl proti klidu přibližně devětkrát. Výrazná změna na jemnější síti ukazuje i vliv numerické difuze.

**Model.** Zásoba na dně se uvolňuje s konstantou 1,1 s⁻¹. Dva předepsané víry přenášejí obě hmotnosti, směr se obrací po 2 s do času 12 s, amplituda je 0,048 m/s. Difuze v referenční síti má zrychlený modelový koeficient 8 × 10⁻⁶ m²/s. Přes vnější stěny nepřenášíme nic. Skutečná výška vrstev pro odečet závisí na hustotě. V přehrávači mají vrstvy roztoku stejnou grafickou výšku. Viskozita je dostupná pro odečet, zatím nemění předepsaný pohyb. Z modelu nelze určit, jak dlouho se bude rozpouštět konkrétní med.

Tabulka 1 v Mixture.cpp platí jen při 20 °C a zlomku 0 až 1. Uzly jsou 0, 0,10, 0,25, 0,50, 0,75, 0,82 a 1. Hustota a index lomu se interpolují lineárně, viskozita logaritmicky. Voda a bod 0,82 navazují na předvolby v53 (med 1 420 kg/m³ a 10 Pa·s). Ostatní hodnoty i optické koeficienty jsou modelové. Bod 1 je matematická mez.

**Nezávislé kontroly.** Kosinový profil po 10 s na síti 16³ má proti analytickému řešení maximální chybu zlomku 0,00004603 při mezi 0,00006. V samostatném testu s jedním směrem míchání na síti 12³ při 0,045 m/s vyšel po 10 s rozptyl 0,001259 proti 0,057515 v klidu. Původní pokusná mez 0,001 v 10 s nevyšla. Test nyní v 10 s vyžaduje méně než 3 % hodnoty v klidu a ve 12 s kontroluje i absolutní mez 0,001. Výsledek ve 12 s je 0,000493.

## 3 · Bilance, obnova a rozhraní

- **B1.** Po každém potvrzeném kroku se kontrolují hmotnosti každé složky. Největší chyba v 6 010 vzorcích ze všech deseti běhů byla pod 3,58 × 10⁻¹³ kg. Objem vody v olejové nádrži se počítá z konstantní hustoty.
- **B4.** Pevný krok 1/120 s, seskupení do 30, 60 a 120 snímků za sekundu. Po sekundě shodné bajty obou experimentů včetně obnovy v půlce u 60 a 120 FPS. CI navíc kontroluje záznamy do 2 s a obnovení deseti stavů z Windows na Linuxu. Samostatná nádrž neposílá herní události. Úplná bilance impulzu a práce B2–B3 v pohybujícím se světě zůstává otevřená.
- **B5.** Záporné hmotnosti, neplatná teplota, nestabilní krok, porušený kontrolní součet, podvržená hlavička a nesprávná mapa vedou k odmítnutí bez náhrady předchozího stavu. Formát FJMX 1 je samostatný. Při načtení Údolí z v57 zůstala čistá voda a stejná data. Původní čtečka v57 soubor FJMX odmítla.
- **2D a 3D.** Převod povolujeme jen pro stav bez pohybu, s nulovou hybností, dostatečným rozlišením a přesnou rekonstrukcí každé buňky v toleranci 10⁻¹¹ místní hmotnosti. Obrácené vrstvy, zbytek k rozpuštění a nezachytitelný profil ponechají aktivní 3D model. Přímý převod mezi odlišnými materiály zůstává zakázán.

## 4 · Optika

Blender Cycles ukazuje čirou vodu, olej, dvě vrstvy a roztoky 10, 25 a 50 %. Společná tabulka optics.csv obsahuje indexy 1,333, 1,467, 1,348, 1,372 a 1,420 pro pět homogenních prostředí. Na vnitřním rozhraní používáme relativní index vody vůči oleji. Drobné odsazení 0,01 mm omezuje souběh ploch. Bloky nemají skleněnou stěnu. Stínovým paprskům dovolujeme projít povrchem pro přiblížení přímého osvětlení bez výpočtu kaustiky. Pruhy na tyčce a dně slouží ke srovnání lomu. Snímek je statická reference, pohyb v přehrávači pochází výhradně z C++.

Propustnost přímého světla v kanálu je exp(−(absorpce + rozptyl) × dráha v metrech). Pro 25% roztok klesne v modrém kanálu z 49,39 % na 5 cm na 24,39 % na 10 cm. U různých prostředí se propustnosti úseků násobí. Komponenta UE5 dodává parametry pro jednu lokální vrstvu. V editoru zbývá vytvořit materiál, určit délky úseků paprsku, ověřit přechody kamery a porovnat obraz se scénou Blenderu.
