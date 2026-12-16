# E05 · Vliv hloubky nádrže

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v40/Hloubka.mp4) · [Přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v40/Hloubka.html) · [Přehled posunů](https://github.com/JendaNDT/FluidJenda/releases/download/v40/Hloubka.jpg) · [Opakování pokusu](../../Lab/Depth/README.md)

**Po snížení dna o 30 mm blok klesl ve všech čtyřech případech.** Při příjezdu shora a kontaktním odstupu 4,8 mm se původně blok zvedl o 0,97 mm. V hlubší nádrži klesl za stejnou dobu o 3,72 mm. Záleží tedy i na vrstvě vody pod blokem. Vliv předchozího pohybu přitom zůstává měřitelný.

## Stejné ponoření ve dvou nádržích

Jako kontrolu jsme použili čtyři uložené běhy [v39](OdPocatku-v39.md) s dosahem odpuzování 9 mm. Ve čtyřech nových bězích jsme přidali tři vrstvy po 891 částicích. Při rozteči 10 mm představuje každá částice 1 ml vody. Objem vzrostl z 10 449 na 13 122 ml.

| Při držení bloku | Původní nádrž | Hlubší nádrž |
|---|---:|---:|
| Klidová hladina nad podlahou | 140 mm | 170 mm |
| Mezera pod blokem | 17,5 mm | 47,5 mm |
| Hloubka spodní stěny pod hladinou | 122,5 mm | 122,5 mm |
| Hloubka horní stěny pod hladinou | 32,5 mm | 32,5 mm |

Blok má rozměry 150 × 150 × 90 mm a hmotnost 2,356 kg. Tíha činí 23,11236 N. V klidné vodě o hustotě 1 000 kg/m³ očekáváme sílu 27,039 N zdola a 7,174 N shora. Jejich rozdíl dává vztlak 19,865 N. Při plném ponoření tedy převažuje tíha o 3,247 N.

V každé dvojici jsme zachovali dráhu vůči klidové hladině až do uvolnění. Poslední přesun byl vždy o 2,5 mm dolů nebo nahoru. Po příjezdu zůstal blok pět sekund na místě. Pak jsme mu na dvě sekundy umožnili volný svislý pohyb bez zásahu do rychlostí vody. Odstup středu částic od bloku činil 4,8 nebo 3,8 mm, u podlahy vždy 4,8 mm.

## Pohyb po uvolnění

Kladný posun znamená zvednutí, záporný pokles. Každý posun měříme od polohy v okamžiku uvolnění. Poslední sloupec ukazuje, jak daleko se blok v hlubší nádrži posunul jen za závěrečných 0,5 s ze dvou sekund volného pohybu.

| Příjezd a odstup | Původní dno | Dno o 30 mm níž | Závěrečných 0,5 s |
|---|---:|---:|---:|
| Shora, 4,8 mm | [+0,969 mm](od-pocatku/down-48-9.csv) | [−3,717 mm](hloubka/down-48.csv) | −0,410 mm |
| Shora, 3,8 mm | [+0,343 mm](od-pocatku/down-38-9.csv) | [−6,187 mm](hloubka/down-38.csv) | −0,402 mm |
| Zdola, 4,8 mm | [−0,056 mm](od-pocatku/up-48-9.csv) | [−5,859 mm](hloubka/up-48.csv) | −0,138 mm |
| Zdola, 3,8 mm | [−0,172 mm](od-pocatku/up-38-9.csv) | [−6,946 mm](hloubka/up-38.csv) | −0,127 mm |

Ve všech hlubších bězích se blok posunul dolů i v poslední půlsekundě. Po dvou sekundách zůstala pod blokem mezera 40,55 až 43,78 mm. Zatím nevíme, zda bude klesat dál. Při odstupu 4,8 mm se vzdálenost konečných poloh po různých příjezdech zvětšila z 1,025 na 2,142 mm a při 3,8 mm z 0,515 na 0,759 mm.

## Síly těsně před uvolněním

Šipky vedou od původní k hlubší nádrži. Hodnoty jsou průměry za posledních 0,2 s držení. Síla vody na celý blok je rozdíl mezi silou zdola a velikostí síly shora. Rychlost v mezeře je časový průměr kvadratických průměrů rychlostí částic pod blokem.

| Příjezd a odstup | Zdola (N) | Shora (N) | Celý blok (N) | Rychlost v mezeře (mm/s) |
|---|---:|---:|---:|---:|
| Shora, 4,8 mm | 33,45 → 27,18 | 6,34 → 6,01 | 27,12 → 21,17 | 0,48 → 0,77 |
| Shora, 3,8 mm | 32,43 → 26,53 | 6,46 → 6,07 | 25,96 → 20,47 | 0,25 → 0,85 |
| Zdola, 4,8 mm | 29,82 → 23,88 | 7,25 → 6,99 | 22,57 → 16,90 | 0,59 → 2,05 |
| Zdola, 3,8 mm | 28,39 → 23,05 | 7,01 → 6,83 | 21,38 → 16,23 | 3,51 → 0,65 |

Při příjezdu shora s odstupem 4,8 mm klesla síla zdola o 6,27 N. Síla shora se snížila jen o 0,32 N. V původní nádrži převážila síla vody, v hlubší převážila tíha bloku. Při příjezdu zdola se stejným odstupem působila v hlubší nádrži síla 16,90 N, tedy o 2,97 N méně než klidový vztlak. Samotný pokles bloku proto nestačí k potvrzení správné velikosti vztlaku.

Průměrná absolutní odchylka síly vody od klidového vztlaku za posledních 0,2 s držení se změnila z 4,39 na 2,13 N. Za celou poslední sekundu vychází 4,34 a 2,14 N. Každý ze čtyř případů má stejnou váhu. Absolutní hodnotu počítáme až po zprůměrování síly v daném okně. Voda se během měření pohybovala, takže odchylka zahrnuje i dynamické účinky.

Po příjezdu shora se při obou odstupech síla přiblížila ke klidovému vztlaku, po příjezdu zdola se od něj vzdálila. Rozdíl sil mezi příjezdy při stejném ponoření zůstal v hlubší nádrži 4,27 N a 4,24 N. V původní nádrži to bylo 4,55 N a 4,59 N. Změnu směru pohybu tak doprovází jen malé snížení závislosti na předchozí dráze.

[Porovnání směrů příjezdu](hloubka/comparison.csv) · [Síly na obě stěny a pohyb](hloubka/faces.csv) · [Všechna časová okna](hloubka/summary.csv)

## Kontroly a omezení

Výpočet proběhl na CPU mimo Unreal Engine. Ve čtyřech nových bězích jsme zkontrolovali 21 792 kroků po 1/480 s. Archiv obsahuje 2 728 nových vzorků včetně výchozích stavů a využívá stejně velkou kontrolní sadu v39. V každém páru jsme do uvolnění ověřili shodu hloubky ponoření. Zároveň jsme kontrolovali objem, rozestupy, kontakty se stěnou a shodu rychlosti volného bloku s nezávislou integrací výsledné síly.

Minimální rozestup středů v hlubší nádrži byl 8,667 mm, v původní 8,207 mm. Nezaznamenali jsme žádnou dvojici pod 8 mm. Odhad podle objemu v okrajové části nádrže ukazuje vždy alespoň 21,4 mm vody nad horní stěnou. Skutečná hladina může místně kolísat.

Výsledky platí pro tuto rozteč, geometrii a dráhy. Snížením podlahy se současně mění objem vody i počet vrstev částic. Pokus sám neurčuje, jakou část změny způsobuje fyzikální proudění kolem bloku a jakou část numerický výpočet. Výchozí nastavení jádra jsme zachovali.

**Další pokus** má prodloužit volný pohyb v hlubší nádrži ze dvou na deset sekund. Při stejném nastavení nejdřív ověříme shodu prvních dvou sekund s v40. Dál budeme po sekundách měřit posun, rychlost bloku, síly na obě stěny a proudění v mezeře. Tím rozlišíme pokračující klesání od dočasného poklesu a následného zastavení nad dnem.
