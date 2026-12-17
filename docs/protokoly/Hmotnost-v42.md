# E05 · Tři hmotnosti pod vodou

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v42/Hmotnost.mp4) · [Přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v42/Hmotnost.html) · [Přehled posunů](https://github.com/JendaNDT/FluidJenda/releases/download/v42/Hmotnost.jpg) · [Opakování pokusu](../../Lab/Mass/README.md)

**Při odstupu 3,8 mm lehký blok po příjezdu shora vystoupal za deset sekund o 8,13 mm. Po příjezdu zdola skončil o 0,24 mm pod výchozí polohou. Předchozí pohyb tedy ovlivnil i směr výsledného posunu.**

## Co by měl udělat ponořený blok

Uzavřený blok o rozměrech 150 × 150 × 90 mm vytlačuje při úplném ponoření 2,025 l vody. Při hustotě vody 1 000 kg/m³ a tíhovém zrychlení 9,81 m/s² je klidový vztlak 19,86525 N. V klidné vodě by výsledek závisel na hmotnosti bloku.

| Hmotnost | Tíha | Klidový vztlak po odečtení tíhy | Očekávání v klidu |
|---|---:|---:|---|
| 1,694 kg | 16,61814 N | +3,24711 N | Stoupání |
| 2,025 kg | 19,86525 N | 0 N | Setrvání v původní poloze |
| 2,356 kg | 23,11236 N | −3,24711 N | Klesání |

V hlubší nádrži z [v41](Klesani-v41.md) jsme připravili čtyři výchozí stavy. Konečný přesun o 2,5 mm vedl buď shora, nebo zdola. V obou případech jsme vyzkoušeli kontaktní odstup středu částic od bloku 4,8 a 3,8 mm. Odstup u podlahy byl vždy 4,8 mm. Po pěti sekundách držení byla mezera nade dnem 47,5 mm a horní stěna ležela 32,5 mm pod objemovou hladinou.

**Pro každou trojici jsme měnili jen hmotnost při uvolnění.** Všechny tři bloky začínaly s nulovou rychlostí. Stav kapaliny včetně poloh, rychlostí a času jsme zkopírovali beze změny. Blok se mohl pohybovat pouze svisle. Předchozí dráhy po příjezdu shora a zdola se lišily i délkou. Mezi těmito dvěma skupinami se proto může lišit rozložení částic i proudění.

## Posun od uvolnění

Všechny hodnoty jsou v mm. Kladné znaménko označuje pohyb vzhůru. Každá dvojice sloupců ukazuje tentýž blok po dvou a po deseti sekundách.

| Příjezd a odstup | Lehký 2 s | Lehký 10 s | Neutrální 2 s | Neutrální 10 s | Těžký 2 s | Těžký 10 s |
|---|---:|---:|---:|---:|---:|---:|
| Shora, 4,8 mm | +9,756 | +10,453 | +0,978 | +1,013 | −3,717 | −5,618 |
| Zdola, 4,8 mm | +0,197 | +0,246 | −2,211 | −2,341 | −5,859 | −6,154 |
| Shora, 3,8 mm | +6,946 | +8,134 | +0,404 | +0,392 | −6,187 | −7,951 |
| Zdola, 3,8 mm | −0,265 | −0,238 | −3,130 | −3,357 | −6,946 | −7,178 |

U lehkého bloku po příjezdu zdola s odstupem 3,8 mm leží všech 600 uložených volných poloh pod výchozí úrovní. Nejhlouběji se dostal po 0,183 s, kdy klesl o 0,361 mm. V poslední sekundě už vystoupal o 0,020 mm. Záznam nevylučuje pozdější návrat.

V každé trojici skončil lehký blok nejvýš a těžký nejníž. Neutrální blok po příjezdu shora vystoupal o 0,39 až 1,01 mm. Po příjezdu zdola klesl o 2,34 až 3,36 mm. Největší rozdíl mezi příjezdy vyšel u lehkého bloku při odstupu 4,8 mm a činil 10,21 mm.

## Co se stalo v prvním kroku

V prvním kroku trvajícím přibližně 2,08 ms se blok ještě neposune. Voda tedy reaguje ve všech třech větvích na stejnou geometrii. Od jejího impulsu odečteme impuls tíhy a rozdíl vydělíme hmotností. Tím získáme rychlost pro další krok. Od druhého kroku se již mohou lišit i síly vody.

| Příjezd a odstup | Impuls vody (mN·s) | Lehký (mm/s) | Neutrální (mm/s) | Těžký (mm/s) |
|---|---:|---:|---:|---:|
| Shora, 4,8 mm | 44,0946 | +5,592 | +1,338 | −1,722 |
| Zdola, 4,8 mm | 35,1836 | +0,332 | −3,063 | −5,504 |
| Shora, 3,8 mm | 42,6391 | +4,733 | +0,619 | −2,339 |
| Zdola, 3,8 mm | 33,8066 | −0,481 | −3,743 | −6,088 |

Při příjezdu zdola a odstupu 3,8 mm odpovídá první impuls vody průměrné síle 16,227 N. I nejlehčí blok má tíhu 16,618 N, takže během prvního kroku převážila tíha o 0,391 N. Při odstupu 4,8 mm činila síla vody po stejném příjezdu 16,888 N. Na lehký blok tak působila výsledná síla 0,270 N vzhůru. Rozdíl ve směru pohybu je měřitelný už před prvním posunem bloku.

V [přehrávači](https://github.com/JendaNDT/FluidJenda/releases/download/v42/Hmotnost.html) otevři část **Prvních 16,67 ms**. Spodním posuvníkem můžeš procházet osm kroků prvního snímku. Horní posuvník prochází celých deset sekund záznamu při 60 Hz.

## Doznívání pohybu

Změna polohy jen za poslední sekundu 9–10 s v mm ukazuje, jestli blok ještě pokračoval v původním směru.

| Příjezd a odstup | Lehký | Neutrální | Těžký |
|---|---:|---:|---:|
| Shora, 4,8 mm | +0,010 | +0,004 | −0,044 |
| Zdola, 4,8 mm | +0,002 | +0,002 | −0,037 |
| Shora, 3,8 mm | +0,029 | +0,002 | −0,019 |
| Zdola, 3,8 mm | +0,020 | −0,014 | +0,012 |

Největší absolutní hodnota průměrné výsledné síly za poslední sekundu byla 0,099 mN. Malá výsledná síla odpovídá malé změně rychlosti. Sama o sobě nepotvrzuje správnost hydrostatiky. Při pohybu a proudění se ke vztlaku přidávají další síly. U neutrálního bloku také neexistuje jediná rovnovážná hloubka, do které by se po vychýlení musel vracet.

## Proč mohl lehký blok zůstat níž

Při odstupu 3,8 mm po příjezdu zdola porovnejme průměr za poslední sekundu. Hodnoty jsou v N. Síla shora je velikost síly působící dolů. Sloupec síly vody ukazuje rozdíl mezi působením na spodní a horní stěnu. U každé stěny odečítáme pro srovnání hydrostatický odhad podle její aktuální hloubky.

| Hmotnost | Zdola | Shora | Síla vody | Odchylka zdola | Odchylka shora |
|---|---:|---:|---:|---:|---:|
| 1,694 kg | 23,467 | 6,849 | 16,618 | −3,626 | −0,379 |
| 2,025 kg | 27,045 | 7,180 | 19,865 | −0,732 | −0,732 |
| 2,356 kg | 30,868 | 7,755 | 23,112 | +2,243 | −1,004 |

Na spodní stěnu lehkého bloku působila voda v průměru o 3,626 N slaběji, než vychází z hydrostatického odhadu. Horní síla byla menší o 0,379 N. Výsledná podpora tak byla přibližně o 3,247 N menší než klidový vztlak a skoro přesně odpovídala tíze lehkého bloku. U těžkého bloku byl rozdíl vůči klidovému vztlaku opačný. Tabulka ukazuje, jak se síly v simulaci rozložily. Z tohoto měření nelze oddělit vliv proudění od vlivu rozlišení a způsobu výpočtu kontaktu.

## Ověření a omezení

- Přepočítali jsme všechny čtyři přípravy a první volný snímek těžkých bloků. Včetně čtyř počátečních stavů jde o 2 252 záznamů porovnaných se všemi původními sloupci v41 v toleranci 0,000001. V tomto přepočtu se navíc přesně shodovaly i jednotlivé bajty společných dat a všech 1 208 společných řezů. Desetisekundové průběhy těžkých bloků přebíráme z v41. Osm desetisekundových běhů ostatních hmotností je nových.
- V každém běhu zůstalo 13 122 částic po jednom mililitru. Rozteč při naplnění byla 10 mm a dosah odpuzování 9 mm. Nejmenší naměřená vzdálenost mezi středy částic od uvolnění činila 8,654 mm. Nad horní stěnou zbývalo podle objemové hladiny nejméně 22,047 mm vody a podle odhadu z okrajového pásu nejméně 19,859 mm.
- U všech dvanácti průběhů jsme nezávisle přepočítali polohu a rychlost v osmi jednotlivých krocích prvního snímku. Přes celý záznam kontrolujeme rychlost z impulsů i rozklad síly zdola a shora. Výpočet běžel na CPU mimo Unreal Engine. Výchozí fyzika jádra zůstala stejná.

[Přehled všech běhů](hmotnost/overview.csv) · [Osm kroků z každého běhu](hmotnost/steps.csv) · [Síly a pohyb v jednotlivých intervalech](hmotnost/windows.csv) · [Zdrojová měření](hmotnost)

## Další pokus

Dalším krokem je ze stejného stavu vody porovnat tři stejně dlouhé přípravy neutrálního bloku. Jednou zůstane na místě, jednou se zvedne o 2,5 mm a vrátí a jednou klesne o 2,5 mm a vrátí se. Po pěti sekundách držení porovnat první impulsy a posuny po uvolnění. Tím oddělíme vliv posledního pohybu od rozdílně dlouhé cesty nádrží ve v42. Podle výsledku pak půjde cíleně zkoušet úpravy kontaktu a vyrovnávání rychlostí částic.
