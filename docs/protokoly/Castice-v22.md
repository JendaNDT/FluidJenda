# FluidJenda v22 · přelévání a vlna kolem kamene

[Interaktivní litr vody](https://github.com/JendaNDT/FluidJenda/releases/download/v22/Prelevani.html) · [Video přelévání](https://github.com/JendaNDT/FluidJenda/releases/download/v22/Prelevani.mp4) · [Porovnání tří výpočtů](https://github.com/JendaNDT/FluidJenda/releases/download/v22/Potok-3D.html) · [Scéna pro Blender](https://github.com/JendaNDT/FluidJenda/releases/download/v22/FluidJenda-Potok-3D.blend)

Vlastní prostorové jádro FluidJendy dokáže přelít celý litr vody přes hranu nádoby. V pokusu s potokem zatím původní plošný výpočet předpovídá průchod vlny podobněji jako Blender FLIP. FLIP je další numerický model. K určení skutečné přesnosti potřebujeme nezávislé fyzikální měření.

## Přelij litr vody

Otevři stažený soubor `Prelevani.html` v prohlížeči s WebAssembly. Zvol **60°**, nech vodu odtékat a přepni na **0°**. Pak zvol **Vylít vše · 120°**. Prstem můžeš otáčet pohled. Pauza zastaví výpočet, změna úhlu ho znovu spustí. Na telefonu, který zobrazí jen náhled souboru, vyzkoušej video výše.

Přímo v prohlížeči běží stejné C++ jádro jako v testech. Vnitřní průřez nádoby je 10 × 10 cm a výška 13 cm. Otáčí se kolem vylévací hrany až o 90° za sekundu. Počáteční litr reprezentuje 1 000 částic po jednom mililitru. Zelená ukazuje středy uvnitř nádoby, modrá částice do výšky 8 cm nad dnem sběrné nádrže a oranžová zbytek. Oranžová zahrnuje i vodu těsně nad okrajem a odstřik. Hranice výpočetní oblasti jsou uzavřené.

| Automatický pokus | V nádobě na konci | Dole na konci | Nejvíc mezi oblastmi |
|---|---:|---:|---:|
| Nádoba v klidu | 1 000 ml | 0 ml | 0 ml |
| 90° a zpět | 144 ml | 856 ml | 299 ml |
| 120° a zpět | 0 ml | 1 000 ml | 303 ml |

Krok je 1/600 s. Při obou náklonech se nádoba začne otáčet po 0,2 s. Návrat začne v čase 1,75 s u 90° a 1,90 s u 120°. Výsledky odpovídají času 3,4 s, kontrola v klidu trvá 0,5 s. Část vody lze vylít už během naklánění. Jiná rychlost nebo doba držení může dát jiný výsledek. Test při každém kroku kontroluje součet, průnik do stěn a odchod částic přes otvor. Po návratu nádoby do svislé polohy v obou pokusech nezůstala mezi oblastmi žádná částice.

Pohyb nádoby předepisuje uživatel. Voda nádobu zatím nerozhýbe. Simulace nepočítá smáčení, povrchové napětí, vzduch ani samostatnou fyziku kapek pod zvoleným rozlišením. Barvy v ukázce slouží k měření.

## Vlna v potoce

![Snímek 18 ze scény FluidJenda 3D](../media/Potok-PBF.jpg)

V [přehrávači](https://github.com/JendaNDT/FluidJenda/releases/download/v22/Potok-3D.html) měníš v prvním okně výpočet FluidJendy. Druhé okno vždy ukazuje Blender FLIP. Vyber **U latě** a projdi snímky 18 až 22. V obou oknech se přehrávají předem vykreslené snímky. [Video](https://github.com/JendaNDT/FluidJenda/releases/download/v22/Potok-3D.mp4) ukazuje prostorový výpočet proti FLIP při čtvrtinové rychlosti.

V Blenderu 4.3.2 otevři `FluidJenda-Potok-3D.blend`. Otevře se scéna **03 • FluidJenda 3D** na snímku 18. Pro pohled s lomem světla zvol **Render → Render Image**. Ve výběru scén jsou také **01 • FluidJenda** a **02 • Blender FLIP**. Mají společnou kameru, světla, terén a materiál vody s indexem lomu 1,333. Soubory s výpočty ani externí skripty k přehrání nepotřebuješ.

Koryto 4 × 2 m, balvan, počáteční hladiny 46 a 16,5 cm a umístění měrek vycházejí z [potoka v21](Potok-v21.md). Vzorkujeme 49 snímků od 0 do 2 s při 24 snímcích za sekundu. Na čtyřech místech odečítáme první průsečík vodního povrchu při pohledu svisle shora. Výška je vztažená k nule latě. Číslo v posledním sloupci je průměr absolutních rozdílů proti FLIP přes všech 196 měření bez posunu časových os.

| Výpočet | První snímek nad 20 cm u latě | Maximum u latě | Průměrný rozdíl proti FLIP |
|---|---:|---:|---:|
| Blender FLIP | 19 | 28,13 cm | — |
| FluidJenda 2D, buňka 2,5 cm | 20 | 27,21 cm | 19,20 mm |
| FluidJenda 3D, rozteč 5 cm, 4 iterace | 23 | 22,93 cm | 35,14 mm |
| FluidJenda 3D, rozteč 3,125 cm, 4 iterace | 22 | 24,50 cm | 28,69 mm |
| FluidJenda 3D, rozteč 3,125 cm, 8 iterací | 21 | 24,40 cm | 28,36 mm |

V poslední variantě vlna překročila 20 cm o dva snímky později než ve FLIP, tedy přibližně o 83 ms. Vrchol byl o 3,73 cm nižší. Zjemnění rozteče v tomto pokusu přineslo větší změnu než zdvojnásobení počtu iterací. Liší se i počáteční plnění, kontakt s terénem a rekonstrukce hladiny. Rozdíl nelze připsat pouze tlumení.

[Odečty po snímcích](castice/levels.csv) · [Výsledky všech měrek](castice/vs-flip.csv) · [Bilance 20 × 4](castice/PBF20i4-particles.csv) · [32 × 4](castice/PBF32i4-particles.csv) · [32 × 8](castice/PBF-particles.csv)

## Co se skutečně zachovává

Jádro používá metodu Position Based Fluids. Po předpovědi polohy hledá blízké částice pomocí prostorové mřížky. Opakovaně opravuje příliš vysokou hustotu podle jádra Poly6, řeší kontakty a z pohybu vypočítá nové rychlosti. Sousední částice si při vyhlazení rychlostí předávají hybnost symetricky. Dno pro kontakt vychází z interpolace původní výškové sítě 160 × 80 včetně balvanu. Drobné oblázky, vegetace a samotná lať jsou dekorace.

- **Množství vody** vychází z počtu částic a třetí mocniny rozteče. Při hustotě 1 000 kg/m³ má každý mililitr hmotnost jeden gram. Částice se nevytvářejí ani nemažou. Tento účet nezaručuje přesnou lokální nestlačitelnost.
- **Potok** v hlavním běhu udržel 42 474 částic a 1,296204 m³ po všech 384 krocích bez odmítnutého kroku. Počáteční 2D objem byl 1,294877 m³. Opakování tří částicových běhů na stejném stroji dalo po snímcích shodné binární souřadnice.
- **Viditelný povrch** vzniká rozložením objemu na mřížku s krokem dvou třetin rozteče, Gaussovým vyhlazením se směrodatnou odchylkou 0,7 rozteče a extrakcí izoplochy na hodnotě 0,5. Objem výsledné sítě v hlavním běhu kolísal mezi 1,27099 a 1,27788 m³. Oproti objemu částic tak byl přibližně o 1,4 až 1,9 % menší. Při převodu mezi modely bude nutné vycházet z fyzikálního účtu.

## Ověření a další postup

Sedm testů jádra pokrývá pád, přenos hybnosti, odmítnutí chybného kroku, dva oddělené proudy nad sebou a tři pokusy s nádobou. Testy prošly i s kontrolou paměti a nedefinovaného chování. V Chromiu bez sítě jsme ověřili oba soubory HTML při rozměrech 360 × 800, 390 × 844 a 1280 × 860. Fyzický telefon, MacBook a UE ještě ověřené nejsou.

Dvě sekundy velkého potoka vyžadovaly na zdejším CPU v opakovaném běhu asi 106 sekund bez tvorby povrchu a vykreslování. Pro vodu v krajině zůstává vhodný plošný model. Prostorový výpočet je zatím samostatná zkouška v malé uzavřené oblasti. Před napojením obou modelů doporučujeme ověřit rychlost vlny a úbytek energie v rovném žlabu bez kamene proti známému řešení. Poté půjde zkoušet obousměrný přenos objemu a hybnosti.

[Sestavení a opakování](../../Lab/Particles/README.md) · [Souřadnice částic](https://github.com/JendaNDT/FluidJenda/releases/download/v22/Castice-data.zip) · [Podklady pro UE](https://github.com/JendaNDT/FluidJenda/releases/download/v22/Potok-UE-3D.zip) · [Postup importu](../../Lab/Blender/IMPORT.md)
