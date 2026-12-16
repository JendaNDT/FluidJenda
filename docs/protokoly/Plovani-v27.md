# Plování a rychlost odtoku · v27

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v27/Plovani.mp4) · [Interaktivní záznamy](https://github.com/JendaNDT/FluidJenda/releases/download/v27/Plovani.html) · [Souhrn 16 pokusů](plovani/summary.csv) · [Sestavení a reprodukce](../../Lab/Float/README.md)

Při dopadu na hladinu se **nádoba současně ponořuje a otáčí**. Síly v různých místech stěn rozhodují o tom, jak vysoko vyplave a na kterou stranu se zhoupne. Ve třech zkouškách s různou hmotností byla po ustálení průměrná výška středu dna do 0,8 mm od předpovědi pro vodorovnou nádobu. Jde o shodu s výpočtem rovnováhy ve zvolené scéně. Skutečná voda ani Unreal Engine se zatím neměřily.

## Plování

Nádobu pouštíme z klidu s těžištěm 180 mm nad dnem nádrže. Otevřený hranol má vnější šířku 150 mm, výšku 90 mm a stěny i dno silné 15 mm. Hmotnost je rozložená rovnoměrně v plášti. Nádrž 360 × 270 mm obsahuje 11,664 l vody s počáteční hloubkou 120 mm. Vodu představuje 3 456 částic o rozteči 15 mm. V žádném ze sedmi záznamů plování jsme ve vzorcích nezaznamenali vodu uvnitř nádoby.

Svislé vedení prochází těžištěm. Umožňuje pohyb ve směru Z a otáčení kolem osy Y. Ostatní směry jsou omezené. Pro každý krok se určí nová poloha stěn, částicový výpočet vrátí svislý impulz a moment impulzu vůči posunutému těžišti. Svislá rychlost se změní o gravitační příspěvek a impulz dělený suchou hmotností. Úhlová rychlost se změní o moment impulzu dělený momentem setrvačnosti pláště. Tíha působí v těžišti. Vztlak je výsledkem tlaku a kontaktu částic, další vztlakovou sílu nepřičítáme.

### Kontrola podle Archimédova zákona

V klidu je vytlačený objem `V = m / ρ`, kde ρ je 1 000 kg/m³. Volná hladina se zvedne o `V / plocha nádrže`, ponor je `V / vnější plocha dna nádoby`. Výška středu dna nad dnem nádrže je počáteční hloubka plus toto zvednutí hladiny mínus ponor. Zahrnutí změny hladiny je v takto malé nádrži podstatné.

Počáteční náklon +12°, 480 Hz. Tabulka používá průměry za posledních 30 vzorků ze tří sekund, tedy za poslední půlsekundu.

| Suchá hmotnost | Výška dna v rovnováze | Simulace | Odchylka | Síla vody | Tíha |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 450 g | 104,63 mm | 105,40 mm | +0,77 mm | 4,415 N | 4,415 N |
| 750 g | 94,38 mm | 94,72 mm | +0,34 mm | 7,358 N | 7,358 N |
| 950 g | 87,55 mm | 88,25 mm | +0,69 mm | 9,319 N | 9,320 N |

Shoda průměrné síly s tíhou je očekávaná při ustálení rychlosti. Nezávislou kontrolu poskytuje výška dna. Při 950 g zůstává průměrný náklon asi −0,93°. Rozteč částic je hrubá vzhledem k ponoru. Malá odchylka průměru neposkytuje milimetrovou přesnost každého okamžiku dopadu.

### Citlivost na délku kroku

Při polovičním kroku se původní vyrovnávání rychlostí částic (XSPH) aplikuje dvakrát častěji. Nová volba `ParticleSettings::smoothingHz` umožňuje zadat frekvenci, pro kterou byl koeficient zvolen. Při kladné frekvenci se síla jednoho vyrovnání mění podle `1 − (1 − smoothing)^(dt × smoothingHz)`. Výchozí nula zachovává původní chování. Tato aproximace vychází z exponenciálního útlumu, skutečné okolí částic se při pohybu také mění.

Pro 750 g a +12° jsme při 960 Hz porovnali prvních 31 vzorků včetně počátku s během při 480 Hz. Jde o největší absolutní rozdíl během prvních 0,50 s.

| Výpočet při 960 Hz | Výška těžiště | Náklon |
| --- | ---: | ---: |
| Stálý koeficient 0,075 na krok | 4,23 mm | 1,68° |
| Koeficient 0,075 vztažený ke 480 Hz | 1,05 mm | 0,32° |

V první půlsekundě se průběhy přiblížily. Na konci pokusu zůstal při časovém tlumení větší zbytkový náklon. Volbu proto zachováváme jako samostatnou variantu. Dále archivujeme opačný náklon −12° a svislý dopad pro 750 g.

## Odtok při třech rychlostech

Tato druhá zkouška zachovává pevnou osu a geometrii [v26](Odtok-v26.md), aby šlo oddělit vliv rychlosti naklánění. Náplň 1 100 ml, otvor 100 × 100 mm, hloubka 130 mm, okraj `Flush`. Po 0,40 s v klidu se nádoba postupně nakloní na 45° podle křivky `u²(3 − 2u)`, kde u je podíl uplynulého času naklánění. Po dosažení cíle vždy čekáme 1,60 s. Nejdelší výpočetní krok je 1/960 s. Při odmítnutí kroku se délka půlí.

| Doba otáčení | Uvnitř při 10 mm | Uvnitř při 10 mm s časovým tlumením | Uvnitř při 5 mm | Rozdíl při 5 mm proti 800 ml |
| ---: | ---: | ---: | ---: | ---: |
| 1 s | 885 ml | 877 ml | 874,75 ml | +74,75 ml |
| 3 s | 886 ml | 872 ml | 868,50 ml | +68,50 ml |
| 6 s | 875 ml | 876 ml | 863,50 ml | +63,50 ml |

Při stejném základním tlumení snížilo zjemnění rozteče odchylku od geometrické meze o 10,25 až 17,50 ml za cenu zvýšení počtu částic z 1 100 na 8 800. Časové tlumení na hrubé rozteči pomohlo u prvních dvou dob a u poslední zhoršilo výsledek o 1 ml. U jemnější rozteče první střed částice překročil vnější obrys při 30,10°, 27,32° a 27,38°. Nejrychlejší přelití začalo při větším náklonu. Tato událost závisí i na tloušťce okraje.

Mez 800 ml vychází z geometrie rovné hladiny u nejnižšího okraje. Během odtoku může být hladina zvlněná. V každém vzorku všech devíti běhů dalo množství vody uvnitř, na cestě a ve spodních 50 mm nádrže dohromady 1 100 ml. V nejpomalejším jemném běhu to bylo 863,5 + 2,5 + 234 ml. Třísekundové běhy bez úpravy tlumení se shodují s archivy v26 při 960 Hz.

## Další ověření

Další zkouška by měla začít s částečně naplněnou plovoucí nádobou. Měřit současně změnu ponoru, rozkývání vnitřní hladiny a případné přelití. Před přechodem k volnému pohybu ve všech směrech srovnat video a zváženou náplň s fyzickým pokusem. Náraz tělesa do dna nebo boku nádrže zatím jádro neřeší.
