# E05 · Zaplavování bez postrčení

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v34/Zaplaveni.mp4) · [Přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v34/Zaplaveni.html) · [Souhrn měření](zaplaveni/summary.csv) · [Opakování pokusu](../../Lab/Flooding/README.md)

**V obou bězích se celá nádoba dostala pod odhadovanou hladinu.** Za 20 s ani jednou nedosáhla pomocného dorazu. Celkové množství vody souhlasí v každém kroku, ale v poslední sekundě působí voda na plášť přibližně o 6 N větší silou vzhůru, než předpovídá hydrostatika. Tento rozdíl zatím neumíme vysvětlit.

## Kdy se nádoba zaplaví

Prodloužili jsme oba pokusy s roztečí 10 mm z [v33](Vrstvy-v33.md). Všechna původní čísla do času 8,1 s se reprodukovala v toleranci 0,000001 v jednotkách daného sloupce. Jediným rozdílem mezi běhy je kontaktní poloměr částice u nádoby. Výchozí hodnota zůstává 4,8 mm.

Nádrž má půdorys 330 × 270 mm. Nádoba o hmotnosti 1,6 kg má vnější rozměry 150 × 150 × 90 mm a otevřenou dutinu 120 × 120 × 75 mm. Může se zvedat, klesat a naklánět kolem jedné osy. Od 0,5 do 4,7 s přidáváme 180 ml/s přímo dovnitř. Po zbytek pokusu už žádnou vodu nepřidáváme.

| Měření | [4,8 mm](zaplaveni/fill-48.csv) | [3,8 mm](zaplaveni/fill-38.csv) |
|---|---:|---:|
| První vzorek s vodou z nádrže uvnitř | 6,13 s | 5,37 s |
| Obsah v 8,1 s | 768 ml | 929 ml |
| První vzorek s více než litrem uvnitř | 17,20 s | 8,88 s |
| Střed dna nad podlahou ve 20 s | 19,16 mm | 17,42 mm |
| Nejvyšší bod okraje nad podlahou ve 20 s | 109,91 mm | 107,77 mm |
| Odhad hladiny u stěn nádrže ve 20 s | 122,45 mm | 121,32 mm |
| Změna výšky středu dna za poslední sekundu | −0,247 mm | −0,007 mm |
| Vtok / odtok přes okraj za poslední sekundu | 29 / 19 ml | 2 / 1 ml |

Při menším odstupu nádoba překročila litr o 8,32 s dříve. Při větším odstupu se i na konci záznamu obsah a výška dna dál měnily. Dvacet sekund nestačí k závěru o trvalé rovnováze. Nejnižší roh ve vzorcích zůstal nejméně 17,71 a 17,05 mm nad podlahou. Reakce dorazu ve výšce 10 mm byla po celou dobu nulová.

## Kam se voda dostala

Jedna částice představuje 1 ml. Z původních 9 342 ml v nádrži a dávky 756 ml vychází po naplnění **10 098 ml v každém pokusu**. Identita částic umožňuje sledovat původ vody i opakované přechody přes okraj.

| Bilance ve 20 s | 4,8 mm | 3,8 mm |
|---|---:|---:|
| Z dávky zůstalo uvnitř | 752 ml | 754 ml |
| Z nádrže zůstalo uvnitř | 304 ml | 322 ml |
| Celkem uvnitř z kapacity 1 080 ml | 1 056 ml | 1 076 ml |
| Vně dutiny | 9 042 ml | 9 022 ml |
| Součet všech vtékajících objemů přes okraj | 497 ml | 471 ml |
| Součet všech vytékajících objemů přes okraj | 197 ml | 151 ml |

Obsah vychází stejně i z průtoků. V prvním běhu je to 756 + 497 − 197 = 1 056 ml, ve druhém 756 + 471 − 151 = 1 076 ml. Po každém přijatém kroku kontrolujeme objem, přípustnou polohu částic a změny strany stěny pod okrajem. Kontrola nezachytila průchod stěnou. Mezi jednotlivými kroky polohy neznáme. Časový krok byl nejvýše 1/480 s, při opakování se zkrátil. Data ukládáme při 60 Hz.

## Jak odhadujeme hladinu a sílu

Pro danou výšku hladiny h v mm a zaznamenanou polohu nádoby určíme ponořený vnější objem D(h) v ml včetně dutiny. Ekvivalentní klidová hladina splňuje rovnici `89,1 × h − D(h) = objem vody vně dutiny`. Při úplném ponoření má vnější obálka 2 025 ml, samotný materiál pláště 945 ml. Analytický výpočet v C++ a nezávislý ořez příčného řezu v Pythonu souhlasily u všech 2 402 vzorků do 0,000001 ml pro objemy a 0,000001 mm pro výšku.

Druhý odhad vychází z dvojnásobku průměrné výšky částic v pásu u stěn nádrže mimo středový čtverec 210 × 210 mm. Předpokládá rovnoměrnou hustotu od podlahy k hladině. Vlny a vrstvení částic tento předpoklad porušují. Hladinu přímo u okraje nádoby tím měříme jen přibližně.

| Kontrola | [4,8 mm](zaplaveni/balance-48.csv) | [3,8 mm](zaplaveni/balance-38.csv) |
|---|---:|---:|
| Ekvivalentní klidová hladina ve 20 s | 124,21 mm | 123,98 mm |
| Odchylka odhadu u stěn od klidové hladiny | −1,76 mm | −2,66 mm |
| Pod středem dna ve 20 s podle částic / geometrie | 198 / 191,59 ml | 186 / 174,21 ml |
| Síla vody na plášť v poslední sekundě, průměr | 15,639 N | 15,696 N |
| Klidový odhad za stejný interval | 9,541 N | 9,318 N |
| Rozdíl | **+6,098 N** | **+6,378 N** |

Pod dnem porovnáváme hranol o půdorysu 100 × 100 mm. I při přesné celkové bilanci se lokální hustota liší od geometrického odhadu.

Pro vodu o hustotě 1 000 kg/m³ a tíhové zrychlení 9,81 m/s² je klidový odhad síly vody na plášť v newtonech `0,00981 × (D − obsah v ml)`. Zahrnuje zatížení vodou uvnitř. Tíha samotného pláště 15,696 N působí zvlášť dolů. Pro stejnou dávku bez dalšího přítoku by i při maximálním vytlačení vody převažovala tíha o `(1 600 + 756 − 2 025) × 0,00981 = 3,24711 N`. Jde o výpočet statické meze. Samostatnou dynamickou zkoušku s pevnou hmotností jsme v této sérii neprovedli.

## Další měření

V samostatném jádře mimo Unreal Engine zafixovat hmotnost, vyloučit proměnlivý přítok a proměřit plně ponořené těleso ve vzdálenostech 10 až 25 mm od podlahy. Rozdělit svislý impuls podle místa kontaktu a oddělit příspěvek korekcí poloh. Tím lze ověřit, zda přebytek síly vzniká hlavně ve vrstvě vody pod dnem. Do té doby ponechat nastavení fyziky beze změny.
