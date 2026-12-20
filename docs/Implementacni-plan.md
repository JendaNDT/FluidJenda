# FluidJenda – implementační plán

**[Plán prostorové simulace v65–v76](Plan-3D.md)** navazuje na [audit jádra v64](protokoly/Audit-jadra-v64.md) a rozpracovává zejména E03–E06, E09, E12 a E13.

**[Devět návrhů pro hru a film podle etap](Plan-3D.md#voda-hra-film)** · Od přehrávání záznamu nádrže přes břehy, pěnu, vztlak a měření výkonu až po české předvolby. U každé funkce je uvedena zkouška, podle které ji převezmeme.

**[Navazující implementační plán v58 až v64](Plan-v58-v64.md)** · Výchozí stav v57. Otevřené úkoly, závislosti, přejímací testy a postup pro první spuštění na PC s UE5. Číslování E01–E13 a T01–T22 zůstává v platnosti.

[58 · Dopady](Plan-v58-v64.md#v58) · [59 · Tělesa](Plan-v58-v64.md#v59) · [60 · Windows a výkon](Plan-v58-v64.md#v60) · [61 · Pěna](Plan-v58-v64.md#v61) · [62 · Směsi](Plan-v58-v64.md#v62) · [63 · Teplo](Plan-v58-v64.md#v63) · [64 · Zvuk](Plan-v58-v64.md#v64)

**[Zvuk v64](protokoly/Zvuk-v64.md)** · 252 testů samostatného jádra. Sedm záznamů, rozpočet 32 hlasů, přechod pod hladinu a [podklady pro MetaSounds](../Lab/Sound/README.md). Následuje [první sestavení UE5](Start-UE5-v64.md), poslech v editoru i balíčku a měření zpoždění.

**[Teplo v63](protokoly/Teplo-v63.md)** · 236 testů samostatného jádra. Přenos tepla, mráz a obleva, odpařování, var, kondenzace a odtok páry. [Ověřit UE5](Start-UE5-v63.md) a použít záznamy událostí pro v64.

**[Směsi v62](protokoly/Smesi-v62.md)** · 222 testů samostatného jádra. Oddělování oleje, vztlak na rozhraní, rozpouštění, obnova složení a optika při 20 °C. [Ověřit UE5](Start-UE5-v62.md) a změřit závislost na rozlišení před kalibrací.

**[Přepad v61](protokoly/Prepad-v61.md)** · 208 testů samostatného jádra. Přenos vody přes hranu, unášení pěny, výstup vzduchu a obnova celé dvojice oblastí. Na novém PC [ověřit UE5](Start-UE5-v61.md), připravit materiál a Niagara System. Bez enginu následuje [práce s více kapalinami](Plan-v58-v64.md#v62).

**[Obnova a výkon v60](protokoly/Provoz-v60.md)** · 197 testů samostatného jádra na Windows a Linuxu. Jednotný odečet hladiny a tři okamžiky obnovy vln a těles po dobu 60 s. [Měření CPU](../Lab/Operations/README.md) zahrnuje i přípravu výšek. Další krok je [ověřit UE5 na Windows](Start-UE5-v60.md) včetně Blueprintů a měření grafiky.

**[Tělesa ve vodě v59](protokoly/Telesa-v59.md)** · Samostatné jádro počítá obousměrnou vazbu vedeného plováku, ponoření koule, práci taženého trupu a vlny při dojezdu. Šest stupňů volnosti má samostatná částicová zkouška. Celkem 189 testů. Další krok je [první sestavení na Windows](Start-UE5-v59.md), potom napojení na Chaos a jednotný odečet hladiny.

**[Dopad vody v58](protokoly/Dopad-v58.md)** · Samostatné jádro propojuje uvolněné částice, hladinu a jednosměrný plovák. Při změnách se ověřuje i seznam 181 testů na Windows a Linuxu. Na novém PC začít [ověřením projektu](Start-UE5-v58.md), v další verzi přidat obousměrnou výměnu impulzu s tělesem.

**[Vlnění hladiny v57](protokoly/Vlny-v57.md)** · Implementován samostatný lineární modul SurfaceWaves pro pravoúhlou nádrž s rovnoměrnou hloubkou. Laboratoř ověřuje osm pokusů mimo Unreal. Další krok je [sestavení Údolí](Start-UE5-v57.md) a potom porovnání dotazu na výšku s vykreslenou hladinou v testovací nádrži UE5. Před napojením dopadů částic rozdělit svislý impulz mezi vlnu a podložku, zachovat objem a nezdvojovat energii. Zpětný vliv plováku, GPU a oceán zůstávají otevřené.

**[Laboratoř kapalin v56](protokoly/Makro-v56.md)** · Ověřen převod 507 snímků z částic do Blenderu, připraveny referenční záběry a porovnání kaustiky. U nezávislého FLIP se mění objem sítě už před výtokem. Před kalibrací ověřit klidovou nádobu a oddělit objem částic od rekonstrukce. Prioritou zůstává [sestavení Údolí v UE5](Start-UE5-v55.md).

**[Kapky v55](protokoly/Kapky-v55.md)** · Povrchové napětí spojuje blízké kapky a přilnavost mění jejich stopu na vodorovné podložce. Prošlo 170 testů mimo Unreal. Nejbližší krok je [ověřit sestavení Údolí a přenos parametrů v UE5](Start-UE5-v55.md). U kapek potom sjednotit tlumení v čase, ověřit ustálení a kalibrovat kontaktní úhel na změřeném profilu.

**[Viskozita v54](protokoly/Viskozita-v54.md)** · Volitelný výpočet v částicích používá μ/ρ a přenáší tečnou hybnost na pohyblivé stěny. Ověřeno 165 testy mimo Unreal. Výtok otvorem vyžaduje kontrolu rozlišení a porovnání s fyzickým měřením. První prioritou je [sestavení Údolí v UE5](Start-UE5-v54.md) a kontrola předání materiálu z assetu. Potom změřit čas částicového kroku ve scéně s nádobou.

**[Materiály kapalin v53](protokoly/Materialy-v53.md)** · Jádro používá hustotu materiálu pro síly, hmotnost a přenos hybnosti. V jedné oblasti je jedna kapalina. Samostatná sada má 159 úspěšných testů. Další krok je [ověření Údolí ve Windows s UE5](Start-UE5-v53.md) včetně materiálového assetu, přetlaku u dna, uložení a obnovy. Prototyp zatím nepočítá fyzikální viskozitu ani interakci různých kapalin.

**[Závěr zkoušek vztlaku v52](protokoly/Tempo-v52.md)** · Sérii měření pevně vedeného bloku uzavíráme. Čtyřikrát pomalejší pohyb zvýšil rozdíl mezi opačnými pohyby po návratu z 0,565 na 1,326 N. Zůstává 50 % příspěvku stěn laboratorního bloku a regresní sada 36 průběhů. Přesnost při neutrálním vztlaku zůstává otevřená. Další milník je [první spuštění Údolí v UE5 na Windows](Start-UE5-v52.md) s kontrolou sestavení, automatického testu a obnovy stavu.

**[Vychýlení a návrat bloku v51](protokoly/Vychyleni-v51.md)** · E05 porovnává šest pohybů a nehybnou kontrolu ze čtyř stavů vody. Při 2,5 mm zůstává mezi opačnými pohyby po pěti sekundách průměrný rozdíl 0,565 N. Spodní stěna přispívá 0,523 N. V dalším pokusu zachovat výchylku 2,5 mm a porovnat dobu jedné cesty 0,15, 0,30 a 0,60 s. Pro každou dobu použít nehybnou kontrolu ve stejném čase a znovu rozložit síly po pěti sekundách držení.

**[Vliv přípravy vody na vztlak v50](protokoly/Priprava-v50.md)** · E05 porovnává dvanáct běhů se stálým příspěvkem od naplnění. Při 60 % kleslo kolísání z 3,880 na 0,003 N, ale rozdíl příjezdů činil 3,931 N. Při odstupu 3,8 mm bylo přesnější nastavení 50 %, při 4,8 mm vyšlo lépe 60 %. Výchozí hodnotu 50 % ponecháváme. V dalším pokusu ze shodných kopií stavu vychýlit blok o 0,5, 1 a 2,5 mm na obě strany, vrátit ho a síly porovnat s nehybnou kontrolou při stejném čase držení.

**[Kalibrace příspěvku stěn v49](protokoly/Kalibrace-v49.md)** · E05 porovnává 40, 50 a 60 % po dobu 100 ms. Při 50 % byla průměrná absolutní odchylka nejmenší (1,975 N), ale rozdíl mezi příjezdy zůstal 3,949 N. Všechny počáteční stavy vznikly při 50 %. Dalším krokem je zopakovat každou variantu s vlastním nastavením už při plnění, příjezdu a držení bloku. Zachovat gravitaci, odpuzování dvojic i stejné měření po dobu 100 ms.

**[Stěny bloku a hustota vody v48](protokoly/Steny-v48.md)** · E05 porovnává čtyři stavy při zachovaných kolizích. Po vypnutí příspěvku stěn bloku k výpočtu hustoty klesla při běžné gravitaci a zapnutém odpuzování dvojic průměrná síla vody z 18,589 na 8,304 N. Klidový vztlak by byl 19,865 N. Příspěvek stěn proto ponecháváme zapnutý. Dále sledovat prvních 100 ms při 40, 50 a 60 % příspěvku stěn a porovnat sílu, její kolísání a citlivost na příjezd.

**[Vliv odpuzování dvojic částic v47](protokoly/Dvojice-v47.md)** · E05 porovnává čtyři stavy v46 s odpuzováním i bez něj. Vypnutí odpuzování na jediný krok zmenšilo rozdíl mezi příjezdy při běžné gravitaci o 6,7 až 7,1 %. Průměrná absolutní odchylka od klidového vztlaku ale vzrostla z 1,975 na 2,304 N. Výchozí nastavení ponecháváme. Dále ověřit, jak se změní reakce spodní stěny po vypnutí příspěvku bloku k výpočtu hustoty při zachované kolizi.

**[Síly na ponořený blok v46](protokoly/Gravitace-v46.md)** · E05 měří jeden krok s pevně drženým blokem a nulovými počátečními rychlostmi vody. Po příjezdu zdola působila voda na blok slaběji směrem vzhůru. Při odstupu 4,8 mm byl rozdíl impulsů 8,184 mN·s s gravitací a 6,736 mN·s bez ní. Při odstupu 3,8 mm jsme naměřili 8,276 a 7,111 mN·s. Největší rozdíl je v přímém kontaktu vody se spodní stěnou. Dále zopakovat stejný krok s vypnutým odpuzováním blízkých dvojic částic a sledovat, jak se změní spodní kontakt.

**[Vliv počáteční rychlosti vody v45](protokoly/Rychlosti-v45.md)** · E05 porovnává čtyři dvojice se stejnými polohami částic. Samotná rychlost vody při uvolnění bloku nevysvětluje rozdíl mezi příjezdy shora a zdola. Po deseti sekundách se jejich konečné polohy i po zásahu lišily o 3,144 mm při odstupu 4,8 mm a o 3,445 mm při odstupu 3,8 mm. Dalším krokem je po vynulování rychlostí udržet blok jeden krok pevně a rozložit síly na obě stěny v pokusu s gravitací vody a bez ní.

**[Vliv směru příjezdu v44](protokoly/Prijezd-v44.md)** · E05 porovnává šest dvojic po příjezdu shora a zdola. Při odstupu částic 3,8 mm se blok bez dalšího vychýlení po příjezdu shora za deset sekund zvedl o 0,306 mm. Po příjezdu zdola o 3,125 mm klesl. Konečné polohy se lišily o 3,431 mm. Výchozí nastavení jádra se nezměnilo. Další krok je v kopii každého kontrolního stavu těsně před uvolněním vynulovat rychlosti částic a při zachování jejich poloh sledovat rozdíl v prvních impulsech a následném pohybu.

**[Návrat do stejné hloubky v43](protokoly/Navrat-v43.md)** · E05 porovnává dvě opačná vychýlení a kontrolu bez pohybu po společném příjezdu shora. Po vychýlení nahoru a návratu vystoupal blok za deset sekund o 0,535 mm. Po vychýlení dolů a návratu o 0,166 mm klesl. Obojí platí pro odstup částic 3,8 mm. Výchozí fyzika zůstává stejná. Další krok je zopakovat stejnou trojici po společném příjezdu zdola a porovnat rozdíly proti kontrole s v43.

**[Tři hmotnosti pod vodou v42](protokoly/Hmotnost-v42.md)** · E05 porovnává bloky o hmotnosti 1,694 kg, 2,025 kg a 2,356 kg ze stejných čtyř výchozích stavů vody. Při odstupu 3,8 mm lehký blok po příjezdu shora vystoupal za deset sekund o 8,13 mm. Po příjezdu zdola skončil o 0,24 mm pod výchozí polohou. Předchozí pohyb tedy ovlivnil i směr výsledného posunu. Výchozí fyzika zůstává stejná. Dalším krokem je ze stejného stavu vody porovnat tři stejně dlouhé přípravy neutrálního bloku. Jednou zůstane na místě, jednou se zvedne o 2,5 mm a vrátí a jednou klesne o 2,5 mm a vrátí se. Po pěti sekundách držení porovnat první impulsy a posuny po uvolnění.

**[Deset sekund pod hladinou v41](protokoly/Klesani-v41.md)** · E05 prodlužuje měření v hlubší nádrži ze dvou na deset sekund. Po deseti sekundách byl blok o 5,62 až 7,95 mm níž než při uvolnění. Nad dnem zůstalo 39,55 až 41,88 mm vody. Při kontaktním odstupu 3,8 mm se kolem času 4,8 s protnuly křivky polohy po příjezdu shora a zdola. Výchozí fyzika zůstává stejná. Další krok je porovnat při stejné historii vody tři hmotnosti bloku. Vedle 2,356 kg vyzkoušet neutrální vztlak při 2,025 kg a lehčí blok o hmotnosti 1,694 kg. Změřit první impulsy, posuny a síly na obě stěny po dobu úplného ponoření.

**[Vliv hloubky nádrže v40](protokoly/Hloubka-v40.md)** · E05 porovnává mezery 17,5 a 47,5 mm při stejném ponoření. V hlubší nádrži blok klesl ve všech čtyřech bězích o 3,72 až 6,95 mm. Před uvolněním zůstal rozdíl mezi příjezdy větší než 4 N. Výchozí fyzika zůstává stejná. Další krok je prodloužit volný pohyb v hlubší nádrži na 10 s. Ověřit shodu prvních dvou sekund s v40, pak po sekundách porovnat posun, rychlost, síly zdola a shora a proudění pod blokem.

**[Dosah od počátku v39](protokoly/OdPocatku-v39.md)** · E05 porovnává dosahy 9 a 8 mm od naplnění až po uvolnění. Kratší dosah zvětšil závislost konečné polohy na předchozí dráze. Výchozí nastavení zůstává stejné. Dalším krokem je zopakovat oba příjezdy při stejném ponoření s podlahou o 30 mm níž. Zachovat rozteč, dosah 9 mm, kontaktní odstupy, vodní sloupec nad blokem i relativní dráhu. Porovnat sílu zdola a shora, rychlost proudění, rozestupy a posun po uvolnění.

**[Dosah odpuzování v38](protokoly/Dosah-v38.md)** · E05 porovnává dosahy 9 a 8 mm po zastavení vody. Průměrná absolutní odchylka síly od klidového vztlaku v posledních 0,2 s klesla ze 4,39 na 3,63 N. Výchozí nastavení zůstává stejné. Dalším krokem je použít kratší dosah už od inicializace a porovnat oba příjezdy, pět sekund držení a následné uvolnění s v36. Sledujeme sílu, rychlost proudění, nejmenší rozestupy a pohyb volného bloku.

**[Jednorázové zastavení vody v37](protokoly/Restart-v37.md)** · E05 odděluje polohy a počáteční rychlosti částic. Rozdíl sil přes 4 N přetrval i při nulových počátečních rychlostech. Další krok je porovnat dosah odpuzování 9 a 8 mm ze stejných čtyř stavů, sledovat první impulsy na spodní straně bloku a ověřit, že se částice neshlukují.

**[Pět sekund nad dnem v36](protokoly/Vydrz-v36.md)** · E05 porovnává pětisekundovou výdrž ve výšce 17,5 mm po příjezdu z obou směrů a následné dvě sekundy volného pohybu. Další kontrola má při stejných polohách částic oddělit vliv zbytkových rychlostí od vlivu jejich rozmístění. Porovnat původní stav s kopií, ve které při držení bloku vynulujeme rychlosti vody.

**[Mezera pod ponořeným blokem v35](protokoly/Mezera-v35.md)** · E05 měří 28 zastávek a dvě uvolnění uzavřeného bloku o hmotnosti 2,356 kg. Přebytek síly přetrvává i bez přítoku. Další krok je pětisekundová výdrž při mezeře 17,5 mm po příjezdu z obou směrů a následné uvolnění. Sledovat současně sílu na obou stěnách, korekce kontaktu, rychlosti a rozložení částic.

**[Zaplavování bez postrčení v34](protokoly/Zaplaveni-v34.md)** · E05 prodlužuje obě plnění na 20 s a ověřuje průtok přes okraj, ponořený objem a statickou mez při stejné dávce bez přítoku. V poslední sekundě působí na plášť navíc 6,10 až 6,38 N oproti klidovému odhadu. Další krok je dynamická kontrola s pevnou hmotností bez přítoku. Změřit sílu při různých mezerách pod dnem a oddělit impulsy od stěn, dna a korekcí poloh.

**[Vrstvy pod dnem v33](protokoly/Vrstvy-v33.md)** · E05 měří rozložení částic, kontakt a sílu ve 192 zastávkách a dvou prodloužených pokusech. Při rozteči 10 mm a odstupu 3,8 mm přiteklo při plnění dalších 173 ml bez postrčení. V poslední sekundě nádoba dále klesala. Další krok je prodloužit oba běhy s roztečí 10 mm a přidat kontrolu při stejné hmotnosti bez přítoku. Rozlišit účinek kontaktu, dodatečné hmotnosti a případné reakce pomocného dorazu. Výchozí poloměr kontaktu zůstává 0,48 rozteče.

**[Odpuzování částic v32](protokoly/Odpuzovani-v32.md)** · E05 umožňuje odděleně nastavit dosah a sílu párového odpuzování. Ve 40 pokusech kratší dosah omezil závislost vztlaku na předchozím pohybu, ale při plnění od začátku se přetížená nádoba sama nepotopila. Původní nastavení zůstává výchozí. Další krok je proměřit reakci v mezeře pod dnem po zlomcích rozteče, oddělit vliv poloměru kontaktu a příspěvku stěny k hustotě a zopakovat plnění bez rázu při jemnější rozteči.

**[Směr pohybu a vztlak v31](protokoly/Cyklus-v31.md)** · E05 ve 42 pokusech potvrzuje, že předchozí pohyb ovlivňuje reakci vody i po zastavení. Rozdíl přetrval i při vynulování rychlostí částic a při postrčení nádoby bez změny náplně. Při 756 ml a silném postrčení do nádoby vteklo dalších 273,375 ml vody a nádoba přesto po 2,4 s zůstala 27,22 mm nad podlahou. Další krok je za shodných počátečních poloh izolovat odpuzování blízkých částic, měřit reakci dna a boků zvlášť a sledovat hustotu, průtok, shlukování a úniky vody.

**[Vztlak a voda pod dnem v30](protokoly/Tlak-v30.md)** · E05 rozlišuje reakci od hustoty a přímého kontaktu. V 30 zkouškách předepsaného ponoru má nejmenší průměrnou absolutní chybu síly poloviční příspěvek vnější stěny. V šesti zkouškách mezery o výšce jedné rozteče lépe odhaduje objem původní varianta. Při plnění se ve všech devíti bězích nádoba stále drží nad hladinou. Další krok je proměřit rozdíl síly při spouštění a zvedání, prodloužit ustálení a pozorovat průtok přes okraj. Zbývá dotyk se zaplaveným pevným dnem, fyzické měření a integrace s Chaosem.

**[Potápění a volný pohyb v29](protokoly/Volnost-v29.md)** · E05 měří rezervu nosnosti, přítok přes okraj a dotyk se dnem při postupném plnění. Samostatná 3D zkouška uvolňuje všech šest stupňů volnosti. Zahrnuje oporu dna a stěn, dopad s náplní, plování a dosednutí na rošt. Při pomalém přidávání vody částicová nádoba plave i při překročení statické meze o 115 g. Další krok je měřit svislou sílu při vynuceném ponoru, porovnat ji s Archimédovým zákonem a ověřit vliv rozteče a polohy částic vůči dnu nádoby. Po úpravě zopakovat 32 pokusů, ověřit odtok z mezery nad pevným dnem a porovnat s fyzickým měřením. Následuje propojení s Chaosem a měření výkonu v UE.

**[Náplň v28](protokoly/Napln-v28.md)** · E05 simuluje vodu uvnitř plovoucí nádoby i kolem ní, sleduje původ částic, výměnu vody, těžiště a ponoření okraje. Těleso se pohybuje svisle a otáčí kolem jedné osy. U pláště 1 600 g s náplní 432 ml zůstalo po 2 s uvnitř při rozteči 15 mm celkem 27 ml okolní vody, při 10 mm už 615 ml. Další krok je měřit pomalé zaplavování bez rázu při dopadu a porovnat náplně kolem 425 ml při více roztečích. Dále ověřit kontakt se dnem, fyzické měření a integraci s Chaosem.

**[Plování v27](protokoly/Plovani-v27.md)** · E05 už spojuje svislý pohyb a otáčení nádoby kolem jedné osy. Prázdná nádoba reaguje na náraz do hladiny i následné vlnění. Ověřili jsme sedm průběhů plování a devět průběhů odtoku na pevné ose. U jemné rozteče po vylévání stále zbývá 63,5 až 74,75 ml nad geometrickou mezí. Dalším krokem je plování s částečnou náplní, pohyb vody v nádobě a přepad přes okraj do okolní vody. Ověřit současně rovnovážný ponor, objem vody a reakci při přesunu náplně. Zůstává srovnání s fyzickým měřením, uvolnění ostatních os a napojení na Chaos.

**[Odtok v26](protokoly/Odtok-v26.md)** · V E05 už částicová voda působí zpět na nádobu otáčející se kolem pevné osy. V prohlížeči lze zadat náklon, pustit úchop a znovu jej zachytit. Při 45° klesl ve srovnatelném pokusu rozdíl proti mezi klidné hladiny ze 120 na 75 ml. Doplnit pomalý i rychlý náklon při shodném časovém kroku, změřit začátek přepadu a zbývající objem po ustálení. Následně srovnat s fyzickým pokusem a propojit posun a rotaci tělesa. Integraci s Chaosem i výkon na cílovém hardwaru zbývá ověřit.

**[Náklon v25](protokoly/Naklon-v25.md)** · E05 má v samostatném jádře naklánění otevřené nádoby kolem jedné osy, lokální příspěvek pohyblivých stěn k hustotě, měření impulzu a analytickou mez klidné hladiny. Výpočet celé nádrže z částic využívá předepsanou dráhu. Při rozteči 10 mm vychází po vytažení svislé nádoby 1 268 ml uvnitř a 94 ml nad otvorem. Odhad zátěže 1 362 g je stále nad mezí pro 1,3 l vody. Další krok je rozlišit vliv kontaktního poloměru, výpočtu tlaku u horního okraje a času na odtok přebytku v náklonu. Vyhodnocovat současně sílu na stěnách, objem pod okrajem a vodu nad otvorem. Vazba na volnou rotaci, skutečné měření a ověření v Chaosu zůstávají otevřené.

**[Ponor v24](protokoly/Ponor-v24.md)** · V samostatném jádře E05 je ověřené postupné plnění svislé nádoby přes okraj, vytlačování okolní vody, vztlak, síla ruky, volný svislý pohyb a vylití po převodu do 3D. V samostatném pokusu s celou nádrží z částic vychází při rozteči 10 mm uvnitř o 116 ml víc, než dovoluje geometrie. Další krok je zpřesnit hustotu u pohyblivých stěn a při stejném ponoru ověřit množství vody i průběh síly. Napojení na Chaos, naklánění při plnění a ověření proti skutečnému pokusu zůstávají otevřené.

**[Přenos v23](protokoly/Prenos-v23.md)** · E05 má ověřený převod mezi plošnou vodou a 3D částicemi v obou směrech. Při odběru a dopadu se kontroluje objem a hybnost. Ve žlabu je ověřena nová volba pro hustotu u stěn. Otevřený zůstává průběžný tok přes pohyblivý okraj nádoby, vytlačování vody, vztlak a vazba na pohyb tělesa. Další zkouška má měnit rychlost ponoření a sledovat plnění i sílu v úchopu. V UE bude potřeba ověřit napojení na Chaos a čas výpočtu.

**[Částice v22](protokoly/Castice-v22.md)** · V E05 už běží samostatná 3D simulace v C++ a přelévání přes WebAssembly. V Blenderu a prohlížeči lze porovnat tři výpočty potoka. Nejbližší pokus má ověřit rychlost vlny a energetické ztráty v jednoduchém žlabu. Naváže obousměrná výměna objemu a hybnosti mezi 2D a 3D, reakce pohyblivého tělesa na vodu a měření výkonu v UE. Při přenosu je nutné započítat i vodu mezi oblastmi, aby se žádná část neztratila ani nezapočítala dvakrát.

**[Potok v21](protokoly/Potok-v21.md)** · Zkouška E05 porovnává hladinu samostatného jádra a prostorovou simulaci Blenderu. K dispozici je [přenos scény pro UE](../Lab/Blender/IMPORT.md). Živý výpočet v enginu a přenos vody mezi prostorovou a plošnou simulací zůstávají otevřené. Herní profily v plánu jsou příklady využití univerzálního doplňku.

**[Stav v20](protokoly/Laborator-v20.md)** · K dispozici je [návod k prvnímu spuštění](../START.md), zdrojový projekt UE, dva runtime moduly, základ dotazu pro Blueprinty a ověřené samostatné výpočty. Splnění etap vyžadujících editor, zabalenou hru nebo měření na cílovém hardwaru zůstává otevřené. Protokol rozlišuje samostatné experimenty E07–E11 od integrace s Údolím.


**Vydání plánu 1 · 14. prosince 2026** · [Technický návrh 1.0](FluidJenda.md) · [Schémata v PDF](FluidJenda.pdf) · [Rozcestník](../README.md)

**První hratelný výsledek je Údolí v E04.** Hráč otevře stavidlo a podle stavu dvou cest se rozhodne, zda projet brodem, zvolit objížďku, nebo počkat. Po načtení uložené hry musí dostat stejné doporučení ze stejných důvodů. Každý přesun vody musí být dohledatelný.

**Stav při sepsání.** V [revizi efdc7a4](https://github.com/JendaNDT/FluidJenda/tree/efdc7a4ea93e28cfb8b1513e04c8434efc2ef258) je návrh a jednorozměrný příklad. V Pythonu byly ověřeny dvě metody na rovném kanálu. Aktuální stav uvádějí zaškrtávací políčka, [protokol E01](protokoly/E01.md) a [výsledky E02–E04](protokoly/E02-E04.md). Nezaškrtnuté položky mohou být rozpracované. Prahy průjezdnosti slouží pouze pro herní testy.

**Začátek vývoje je v [E01](#e01).** První změna se obejde bez vozidla, částic, GPU a placených doplňků. Výpočet bude možné spustit i na počítači bez Unreal Engine.

[Architektura](#architektura) · [Krok simulace](#krok) · [Průjezdnost](#trasy) · [Přejímací testy](#testy) · [Měření A/B](#mereni) · [Odevzdání a rizika](#overeni) · [Opakování pokusu](#pokus)

## Mapa vývoje

Čísla etap navazují na [kapitoly 39–41](FluidJenda.md#k39). Sloupec „Potřebuje“ uvádí technické závislosti. Práci na dalších větvích lze zahájit, jakmile jsou jejich vstupy ověřené.

| Etapa | Potřebuje | Výsledek, který lze předvést |
|---|---|---|
| [E01 · Základ](#e01) | Volba nástrojů | Stejná měrka v C++, editoru a sestavené hře |
| [E02 · Referenční voda](#e02) | E01 | Průrva v 1D a stejný kanál ve dvou směrech v 2D |
| [E03 · Reliéf a bilance](#e03) | E02 | Klidné jezero, vysychání a společný výpočet odběrů |
| [E04 · Hratelné Údolí](#e04) | E03 | Hráz, volba trasy, dva profily vozidel a obnova hry |
| [E05 · Zobrazení](#e05) | E04 | Hladina, zvuk a diagnostika odvozené z fyziky |
| [E06 · Výkon](#e06) | E04, pro celý snímek E05 | Změřené rozhodnutí o metodě, rozlišení a GPU |
| [E07 · Počasí a odvodnění](#e07) | E03–E04 | Podjezd při bouřce a zrychleném čase |
| [E08 · Měkký terén](#e08) | E07 | Dvě oddělené koleje, jejich opora a kapacita |
| [E09 · Vozidlo](#e09) | E05–E08 | Jízda čtyřmi koly, brod a změna stopy |
| [E10 · Zima](#e10) | E08, pro jízdu E09 | Sníh, stlačení, led a obleva |
| [E11 · Sedimenty](#e11) | E03, E04, E07 | Volitelná eroze s vlastní bilancí zeminy |
| [E12 · Velký svět](#e12) | E04, E06, pro město E07 | Dlaždice, vzdálené povodí a pilot v Plzni |
| [E13 · Vydání](#e13) | E01–E06 a etapy vybraného profilu | Ověřený balíček pro další projekt a postup návratu |

**Rozsah jednotlivých ukázek**

- **Hráz a brod** vyžadují E01–E04 pro rozhodování a E05 pro vizuální ukázku. E06 určí, na kterém stroji a s jakým nastavením je lze plynule hrát.
- **Grand Tour Pilsen** přidá E07, E12 a zkoušky P1–P4. Do pilotu stačí silniční úseky a vrstvy mostu. Fyzicky řízené auto lze doplnit z E09.
- **Rallye** využije E01–E09 a R1–R6. Pro zimní trať doplnit E10, pro dlouhou streamovanou trať E12.
- **Strategie** využije E01–E07, stavební úpravy z E04 a povodí z E12. E11 zařadit jen pro dlouhodobé změny koryta. Vydání každého profilu uzavře E13.

<a id="architektura"></a>

## Struktura projektu a odpovědnosti

Založit samostatný testovací projekt. V něm udržovat **jedinou kopii zdrojů jádra**. Unreal Build Tool je sestaví jako součást pluginu. Samostatný CMake cíl sestaví tytéž výpočetní soubory bez registrace modulu, hlaviček UE a grafických závislostí.

```text
CMakeLists.txt
FluidJendaLab.uproject
Config/                         výchozí mapa a profily laboratoře
Content/Maps/                   Udoli a další testovací mapy
Source/                         hostitelský projekt, cíle Game a Editor
Plugins/FluidJenda/
  FluidJenda.uplugin
  Source/
    FluidJendaCore/             Public, Private, registrace modulu a Build.cs
    FluidJendaRuntime/          napojení na svět UE, převody a Blueprinty
Tests/
  Core/                         testovací program pro CTest
  Scenarios/                    verzované vstupy a očekávané odečty
  Reference/                    referenční výpočty a malé tabulky výsledků
docs/                           návrh, plán, návod a protokoly
```

| Část | Vznik | Vlastní data a hranice |
|---|---|---|
| `FluidJendaCore` | E01 | Metrická mřížka, čas, otevřené hrany, zdroje, přenosy a bilance. Žádné typy herních objektů v přenositelných výpočtech. |
| `FluidJendaRuntime` | E01 | Jedna instance simulace pro každý svět UE. Převody souřadnic, řazení vstupů, dotazy, ukládání a události. |
| Laboratoř a hostitelská hra | E01 | Obsah mapy, profily vozidel, výběr trasy a uživatelské rozhraní. Konkrétní herní pravidla zůstávají mimo jádro. |
| `FluidJendaRender` | E05 | Zobrazení potvrzeného stavu. Výpočetní průchody na GPU přidat až podle E06. |
| `FluidJendaSoil` | E08 | Detail půdy, zhutnění a sníh. Vodu přijímá a vrací přes společnou bilanci. |
| `FluidJendaVehicles` | E09 | Volitelné rozhraní pro Chaos Vehicles. Převádí kontakty a síly, zachová použitelnost pluginu bez vozidel. |
| `FluidJendaEditor` | E12–E13 | Import, řezy, validace a šablony. Běhové moduly nikdy nenačítají editor. |

### Veřejná rozhraní

Jména vycházejí z [kapitoly 28](FluidJenda.md#k28). V E01 určit typy, jednotky a chybové stavy prvního dotazu. Další funkce doplňovat s příslušnou etapou.

| Od etapy | Rozhraní | Smlouva s volajícím |
|---|---|---|
| E01 | `SampleWater` | Poloha a vrstva → platnost, hloubka, výška hladiny, vektor rychlosti, čas a číslo kroku. Rozlišit vodu, sucho, zastaralý vzorek a bod mimo model. |
| E03 | `ReadWaterBudget` | Oblast a interval → počáteční a konečné zásoby, vnější vstupy a výstupy, přenosy přes hranici oblasti, odchylka a nejhorší místo. |
| E04 | `SetGateOpening` | Identita stavidla, hodnota 0–1, čas a pořadí → potvrzená událost nebo důvod odmítnutí. |
| E04 | `ApplyTerrainEdit` | Geometrie, čas a výchozí revize → nová revize a vytlačený objem, případně odmítnutí celé změny. |
| E04 | `OnFloodStateChanged` | Hra z potvrzených vzorků vyhodnotí změnu stavu s údaji o trase, profilu, místě, čase a důvodu. |
| E05 | `FluidMaterial`, `FluidInteraction` | Jeden materiál na oblast. Přenos pouze mezi shodnými materiály. Evidovat objem, hmotnost i hybnost. |
| E05 | `UFluidJendaMaterial`, `SampleWater` | Vytvořit materiál před inicializací. U platného vzorku vrátit také ID, hustotu a hydrostatický přetlak u dna. |
| E08–E09 | `SampleGround`, `SubmitWheelPatch` | Vrátit oporu, vlhkost, materiál a únosnost. Přijmout časovaný kontakt kola s dráhou, tlakem a smykem pro další krok. |

**Jednotky a přesnost.** Jádro používá metry, sekundy a kilogramy, referenční výpočet CPU typ `double`. Převody cm ↔ m soustředit do Runtime. Pro každou vrstvu a dlaždici evidovat společnou výškovou referenci a lokální počátek. Před interpolací ověřit, že vzorky patří do stejné propojené oblasti. Samotná blízkost bodů neumožňuje přenos přes zeď ani z mostu do řeky.

### Materiály kapalin a další vývoj

1. **Viskozita jedné kapaliny**. Ve v54 jsou hotové smykové působení, kontrola útlumu, reakce stěn a čtyři laboratorní scény. Zbývá profil rychlosti mezi deskami, oddělené ověření časového kroku a rozestupu částic při výtoku, měření na cílovém PC a porovnání se skutečnou kapalinou. Na zkoušky kapek ve v55 navázat měřením kontaktního úhlu na známém materiálu.
2. **Voda a olej**. Začít v malé 3D oblasti. Odděleně sledovat hmotnost fází, společný tlak, přenos hybnosti a mezifázové napětí. Ověřit ustálení lehčího oleje nahoře, promíchání pohybem nádoby a opětovné oddělení. U tělesa sčítat vztlak podle objemu vytlačeného v každé fázi.
3. **Voda a med**. Zavést hmotnostní zlomek rozpuštěné složky, transport proudem, difuzi a závislost hustoty i viskozity na koncentraci a teplotě. Kontrolovat hmotnost obou složek a meze koncentrace. Objem roztoku nemusí odpovídat součtu původních objemů.
4. **Přenosy a uložení**. Před povolením výměny směsí změnit datový formát a ověřit obnovu složení, hmotnosti a hybnosti po uložení i přechodu mezi 3D oblastí a mřížkou. Zachovat načtení starého Údolí jako čisté vody.

<a id="krok"></a>

## Jeden krok simulace

1. **Připravit vstupy.** Zpracovat události platné na začátku kroku ve stabilním pořadí podle času, pořadového čísla a ID. Propojené oblasti čtou stejný potvrzený stav. Uchovat i poslední vyřízenou událost.
2. **Omezit čas.** Pro 2D začít s mezí `Δt ≤ 0,4 / (ax/Δx + ay/Δy)` podle [kapitoly 10](FluidJenda.md#k10). Krok dále omezí konec úseku, příští událost a interval zdrojů. Při nulovém jmenovateli vynechat pouze omezení vlnou. Po přidání vody znovu prověřit stabilitu. Neodsimulovaný čas převést do dalšího snímku.
3. **Spočítat návrhy přenosů.** Zrekonstruovat stavy na hranách a tlakové opravy. Na každé hraně spočítat právě jeden tok objemu. U stavidla vyhradit průřez pro konkrétní režim. U zdrojů integrovat průběh přes skutečnou délku kroku.
4. **Omezit souběžné odběry.** Pro požadavky stejné priority sečíst odchozí objemy jednoho zdroje. Při kladné poptávce násobit všechny faktorem `min(1, dostupný objem / poptávka)`. Poté obdobně omezit příjem podle volné kapacity cíle. Zbytek zůstává u zdroje. V T16–T17 ho v témže kroku znovu nenabízet. U povrchových toků zachovat odpovídající přenos hybnosti a rovnováhu tlaku. Tlak v klidném jezeře se nekrátí jako odběr do vpusti.
5. **Sestavit nový stav.** Přijatý objem odepsat a připsat stejným číslem. Oddělit vnější toky od převodů mezi povrchem, půdou, potrubím, sněhem, nádržemi a odloženými oblastmi. Zahrnout i vodu na cestě. Počítat tření a kontrolovat každou buňku, hranu a dlaždici.
6. **Potvrdit, nebo vrátit.** Záporná hloubka vyvolá záznam chyby, návrat celého kroku včetně vstupů a omezený počet opakování s kratším krokem. Při neplatném čísle nebo vyčerpání pokusů běh zastavit. Žádné tiché dorovnání zásoby. Teprve potvrzený stav zpřístupnit dotazům, grafice a ukládání.

**Bilance v m³** = konečná zásoba − počáteční zásoba − vnější přítoky + vnější odtoky. Přes hranici sledované podoblasti se počítá i tok k sousedům. Za celý svět se tyto páry vyruší. Evidovat samostatně opravy, největší lokální chybu a případný časový skluz.

**Uložení** probíhá mezi potvrzenými kroky. Uložit verzi formátu a fyziky, otisk mapy, nastavení metody, čas, krok, rozpracované události, stav stavidel, zásoby, toky, změny terénu a stav prodlev tras. Připojit data aktivních rozšíření. Zapisovat do dočasného souboru, zkusit načíst a až potom nahradit předchozí verzi. Nekompatibilní mapu odmítnout bez přepsání funkčního uložení.

## První milník – funkční Údolí

<a id="e01"></a>

### E01 · Laboratoř, jádro a známá hladina

**Vstup** · [Mapa a měřítko](FluidJenda.md#k05), [moduly](FluidJenda.md#k27) a [jednotky](FluidJenda.md#k29). Vývojář může ověřit výpočetní část samostatně. Integrace s UE vyžaduje instalaci vybrané verze.

- [ ] **E01.1** Zapsat do návodu dostupný překladač, CMake, OS a přesnou stabilní opravu UE 5.x pro první sestavení. Rozlišit vývojovou a cílovou platformu. Připravit pravidla pro generované adresáře UE, sestavení a binární mapy. Nevkládat soubory enginu.
- [x] **E01.2** Založit přenositelné jádro, CMake a CTest. Zavést scénář `KnownLevel`, metrické souřadnice, typ výsledku `SampleWater` a převody. Zkontrolovat také 36 km/h → 10 m/s → 1 000 cm/s a 250 l/s po dobu 40 s → 10 m³.
- [ ] **E01.3** Vytvořit hostitelský projekt, plugin a pouze moduly Core a Runtime. Připojit jádro bez kopírování souborů. Vystavit první dotaz pro Blueprint a testovat vznik i zánik světa.
- [ ] **E01.4** Vytvořit `Udoli` o rozměru 128 × 64 m, s buňkou 0,5 m a sítí 256 × 128. Vyznačit nádrž, hráz, koryto, brod a louku. Přidat měrky A, B, C a přepínatelný pohled na mřížku. Zatím použít konstantní hladinu.
- [ ] **E01.5** Z čistého stažení sestavit výpočetní testy, editor a samostatnou hru. Zapsat skutečné příkazy a verze včetně řešení pro stroj bez UE.

**Převzetí** · Dno 310,70 m a hladina 311,00 m dají hloubku 0,30 m. Dno 311,10 m vrací platné sucho. Bod mimo síť vrací neplatný vzorek a starý vzorek je rozpoznatelný. Doložit tabulkou ze všech tří prostředí. Pokud je dostupné pouze C++, označit ověření UE jako neprovedené a etapu ponechat otevřenou.

<a id="e02"></a>

### E02 · Referenční proudění a doba příchodu

**Vstup** · E01 a [reprodukovatelný pokus](#pokus). Začít s rovným dnem bez tření.

- [x] **E02.1** Převést referenční výpočet do `Tests/Reference`. Uložit vstupy i podrobné výsledky s verzí prostředí. Implementovat v C++ variantu A z [kapitoly 38](FluidJenda.md#k38) se stejnou orientací toku, okraji, limitem 0,45 a přesným koncem v 2 s.
- [x] **E02.2** Spustit T05 a T05a pro 160, 320, 640 a 1 280 buněk. Oddělit chybu přepisu Python → C++ od chyby metody vůči analytickému řešení. Zaznamenat i maximum místní chyby, minimální hloubku, počet kroků a objem.
- [x] **E02.3** Doplnit druhou složku průtoku, zrcadlové boční stěny a měření průtoku řezem. Vytvořit kanál s identickými příčnými řádky. Použít stejnou časovou posloupnost pro 1D i 2D včetně omezení přísnější 2D mezí. Otočit scénu o 90° a prohodit příslušné složky.
- [x] **E02.4** Přidat odděleně volitelnou variantu B pro 1D. Udržet stejná data výstupu a zálohu A. Změřit chybu i počet průchodů přes hrany. Rozšíření B na nerovné dno odložit do E03.

**Převzetí** · T05 splní původní kritéria, T05a reprodukuje [tabulku obou metod](#mereni). Na společném kroku ověřit shodu každého příčného řádku s 1D a nulový příčný tok. Výchozí požadavek pro CPU ve dvojité přesnosti je rozdíl hloubky do 0,001 mm a příčného průtoku na jednotku šířky do 10⁻⁶ m²/s. Uložit porovnání obou orientací. Chybějící průchod prahem je selhání testu.

<a id="e03"></a>

### E03 · Reliéf, zdroje, sucho a stabilita

**Vstup** · Referenční A z E02. Výsledek této etapy určí, kterou metodou lze bezpečně simulovat Údolí.

- [x] **E03.1** Zavést pole `z, h, qx, qy`, plochu a drsnost. Doplnit hydrostatickou rekonstrukci nad vyšším dnem a odpovídající tlakové opravy podle [kapitol 8–11](FluidJenda.md#k08). Otestovat výškový schod ve stojatém jezeře.
- [ ] **E03.2** Implementovat [krok simulace](#krok) včetně suchého startu, Manningova odporu, stěn, předepsaného přítoku, odtoku do dané hladiny a vzdutí. Prověřit práh vyhodnocení rychlosti při 0,01 / 0,1 / 1 mm. Pod prahem zachovat objem.
- [ ] **E03.3** Doplnit společné omezení odběrů, přehled zásob a izolované zdroje pro déšť a hydrogram. Pro T19 zavést kopii úplného stavu v paměti. Při chybě uložit poslední dobrý a první vadný krok včetně návrhů přenosů.
- [ ] **E03.4** Pro pokusnou 2D variantu B rekonstruovat hladinu s ohledem na reliéf, kontrolovat nezápornost a CFL v obou stupních. Pokud selže klid, bilance nebo vysychání, ponechat B v laboratoři. S A lze pokračovat po splnění vlastních podmínek.

**Převzetí** · T01–T04, T06 a T16–T19 projdou pro každou metodu nabízenou v Údolí. Po úpravě toku zopakovat T05 a T05a. Ověřit pořadí zpracování vpřed i vzad a přechod přes vrchol hydrogramu uvnitř časového kroku.

<a id="e04"></a>

### E04 · Stavby, volba trasy a obnova hry

**Vstup** · E03, jedna průběžně ověřovaná síť a mapa z E01. [Hráz a změny terénu](FluidJenda.md#k12) budou prvním zásahem hráče do výpočtu.

- [ ] **E04.1** Uložit výšku koruny a otevřenou šířku na hrany. Rozlišit běžný tok, přeliv, spodní výpust, propustek a postupnou průrvu. Vyřešit zpětné vzdutí. Zakázat dvojí započítání stejného průřezu.
- [ ] **E04.2** Při zvýšení nebo snížení dna zachovat objem. Při zablokování plochy najít dosažitelné příjemce. Pokud kapacita nestačí, ponechat celý původní stav včetně kolize. Přidat zkoušku s 2 m³ vody na 4 m² při zvednutí dna o 0,20 m.
- [ ] **E04.3** Připravit dvě trasy, dva profily a uložený průjezd podle [pravidel níže](#trasy). Přidat ovládání výpusti, spuštění průrvy, pauzu, krokování, obnovení scénáře a výpis měrek a bilance.
- [x] **E04.4** Doplnit trvalé uložení a načtení. Přerušit otevírání i rozšiřování průrvy. Zkontrolovat první krok po návratu a dalších 60 s vůči nepřerušenému běhu.
- [x] **E04.5** Zaznamenat tři samostatné průběhy se stejným počátečním objemem. Uzavřená hráz ponechá cestu suchou. Výpust přenese vodu pod korunou. Průrva změní čas příchodu a maxima u B a C. Uložit geometrii, časový průběh ovládání, objem a referenční odečty.

**Stav mimo UE** · [Protokol Údolí a tři scénáře](protokoly/E04.md) dokládá trvalou obnovu. [Porovnání tří sítí](protokoly/E04-site.md) zaznamenává průtoky, zaplavení, rozdíly v rozhodování a náklady výpočtu. E04.1 až E04.3 mají funkční zkoušku. Přesun vody mimo přímé sousedy je otestován v jádře. Zbývají obecné průřezy, napojení kolize a ověření záznamů obou tras v sestavené hře.

**Převzetí** · T07, T09, T13, T19 a fyzikální část T20. V alespoň jednom řízeném běhu se pro nízký profil doporučení změní z brodu na objížďku a zpět. Po obnovení se shodují pořadí, důvody a časy změn do jednoho fyzikálního kroku. Doložit v sestavené hře bez volitelných efektů. Tím je připravena první hratelná ukázka.

<a id="trasy"></a>

### Jak ověřit průjezdnost před přidáním auta

**Měrky** A v nádrži, B v brodu a C na louce vysvětlují situaci. Rozhodnutí vychází z celé cesty. Uložit časy, polohu obou stop kol, příčné řezy a směr jízdy. Při přehrávání číst data v okamžiku průjezdu každým bodem. Před jízdou může hra zobrazit aktuální stav trasy s časem měření. Předpověď vyžaduje samostatný běh nad kopií stavu.

| Řízený vstup bez proudu | Povinná reakce |
|---|---|
| U B 12 cm, v pravé stopě 23 cm. Zkušební hranice profilů jsou 20 a 30 cm. | Nízký profil zvolí dostupnou objížďku, vysoký brod. Uvést pravou stopu jako místo omezení. |
| Obě trasy přesáhly mez. | Nabídnout čekání a uvést omezující místa. |
| Na trase chybí data nebo vypršela jejich platnost. | Dotčenou trasu označit jako neznámou. Bez ověření ji nenabízet jako volnou. |
| U nízkého profilu hladina kolísá mezi 19 a 21 cm. | Zavřít při dosažení 20 cm. Otevřít až po 2 s souvisle pod 17 cm. Prodlevu uložit a při přerušení podmínky vynulovat. |

Pro referenční i zkoušený průběh aplikovat stejná pravidla. Sečíst zvlášť dobu chybného povolení, dobu chybného zákazu, dobu bez dat a počet změn. Pro tabulkové vstupy musí být rozhodnutí přesná. Pro dynamickou scénu nejprve porovnat s jemnější sítí, znovu ji zjemnit a zkontrolovat, zda se referenční časy ustálily. Nevyřešenou citlivost přiznat ve výsledku.

**Výsledek první série** · Po otevření na 20 s se na sítích 1 m, 50 cm a 25 cm nízký vůz dočká obnovení brodu v 50,1, 46,8 a 44,9 s. Při shodném přítoku zůstává mezi posledními dvěma sítěmi rozdíl 1,8 s.

**[Výřez brodu na 12,5 cm](protokoly/E04-brod.md)** · Po oříznutí mapy zůstaly při stejném rozlišení časy i prodlevy shodné. Zjemnění z 25 na 12,5 cm posunulo otevření pro nízký vůz z 44,9 na 44,4 s a pro vysoký z 40,1 na 40,3 s. Minuta simulace ve výřezu stála 8,2krát více výpočetního času. Přesnost pro hru zůstává otevřená.

**[Vliv dna](protokoly/E04-dno.md)** · Po zjemnění výpočtu vody na původním dně se nízkému vozu otevřel brod ve 44,7 s, po zjemnění dna ve 44,4 s. Výsledek potvrdil i pevný krok 4 ms. Při sjednocení dna, časového kroku a ploch přítoku i měření zbývá mezi sítěmi rozdíl otevření 0,2 s.

**[Automatické průjezdy E04.3](protokoly/E04-prujezdy.md)** · Dva profily a tři varianty brodu při 601 odjezdech v každém ze dvou režimů časového kroku daly 7 212 jízd. Výběr sítě změnil výsledek u dvou odjezdů nízkého a osmi odjezdů vysokého vozu.

**[Předpověď na 12 sekund](protokoly/E04-predpoved.md)** · Laboratoř před odjezdem vyhodnotí B i C na kopii scény. Změna času, hráze či terénu výhled zruší. V kontrolním výřezu se všech 7 212 předpovědí shodlo se zaznamenanými jízdami po stejné síti. V celém Údolí se už při odjezdu v okamžiku otevření výpusti liší výsledky mezi sítěmi 1 m, 50 cm a 25 cm.

**[Spolehlivost volby trasy](protokoly/E04-spolehlivost.md)** · V celém Údolí proběhlo 21 636 jízd na třech sítích. U výpusti a průrvy se volba lišila ve 144 z 2 404 porovnání. U zavřené hráze se všech 1 202 voleb shodovalo. Laboratoř označuje nejisté intervaly pro obě trasy a oba profily.

**[Celé Údolí na 12,5 cm](protokoly/E04-udoli-125.md)** · Z 24 sporných odjezdů se síť 12,5 cm v 19 případech shodla s 25 cm a v pěti s 50 cm. Mezi 25 a 12,5 cm se celkem změnilo 33 voleb trasy z 2 404 odjezdů s vlnou. Z toho 22 připadá na objížďku po průrvě u nízkého vozu.

**[Hloubky pod koly na objížďce](protokoly/E04-objizdka.md)** · Při odečtu na stejné ploše 25 × 25 cm zbývá 17 z 22 neshod. Interpolace mezi středy buněk vede k 26 neshodám. Zachovat stávající pravidlo jízdy.

**[Vliv dna na celé Údolí](protokoly/E04-dno-udoli.md)** · Na vodní síti 12,5 cm posunulo převzetí dna pod hrází z 25 cm první průjezd při měření stejné plochy z 59,3 na 59,8 s. Vůči původní vodní síti 25 cm zůstalo všech 17 neshod a přibylo pět dalších.

**[Šíření vlny k objížďce](protokoly/E04-sireni-vlny.md)** · Při stejném přítoku, hybnosti, dně a časových krocích zbývá 13 z 22 neshod. První úspěšný odjezd i pokles pod 20 cm v pravé stopě nastávají na jemné síti o 1,3 s později.

**[Ústup vlny v 92 profilech](protokoly/E04-profily.md)** · V 61,1 s má síť 12,5 cm u objížďky v pravé stopě o 7,80 mm vody víc, v ose koryta o 9,81 mm méně a v metrovém úseku o 24,14 litru méně. Velká odchylka zásoby se objevila hned v prvním metru za hrází.

**[Posun vstupu o 4 m](protokoly/E04-posun-vstupu.md)** · V 61,1 s se největší rozdíl hloubky přesunul s hranicí. Na novém vstupu je +219,42 mm a o metr dál +3,99 mm. První průjezd na jemné síti se posunul z 58,9 na 59,0 s. Zůstalo 13 neshod se sítí 25 cm a jedna přibyla.

**[Přítok z pomocných buněk](protokoly/E04-pomocne-bunky.md)** · V 61,1 s klesl rozdíl mezi sítěmi na vstupu z 219,42 na 3,04 mm. Čistý přítok se změnil o −0,46 %. Při měření po centimetru klesl počet neshod ze 14 na 9. Při odjezdu v 58,4 s záleží na intervalu odečtu pod koly.

**[Obousměrné propojení sítí](protokoly/E04-spojeni-siti.md)** · Na 25 cm se rozdělené Údolí při všech 721 odečtech přesně shodovalo s celkem. Po zjemnění od 4 m za hrází na 12,5 cm zůstala zachovaná bilance. První úspěšný odjezd se posunul z 57,6 na 59,0 s. Liší se 14 z 61 jízd.

**[Poloha jemné sítě](protokoly/E04-poloha-site.md)** · Posun rozhraní ze 4 na 48 m za hrází snížil počet buněk o 33,7 % a dobu výpočtu o 37,7 %. Bilance zůstala zachovaná. Nízký vůz projel poprvé při odjezdu v 57,8 s místo 59,0 s.

**[Reference se stejným dnem v celé mapě](protokoly/E04-reference.md)** · Na souvislé síti 12,5 cm vůz poprvé projel při odjezdu v 59,5 s. Zjemnění od 4 m za hrází se s referencí shodlo u 56 z 61 jízd a zjemnění od 48 m u 44. V časech 59,0–59,4 s obě varianty umožnily průjezd předčasně.

**[Zjemnění okolí hráze](protokoly/E04-okoli-hraze.md)** · Při zjemnění od 4 m před hrází se první průjezd posunul z 59,0 na 59,1 s. Shoda s referencí se zvýšila z 56 na 57 jízd z 61 při prodloužení výpočtu o 7,7 %. Zbývají čtyři předčasně povolené průjezdy v 59,1 až 59,4 s.

**[Společný krok 2,5 ms](protokoly/E04-pevny-krok.md)** · Všechny tři sítě přijaly 28 800 kroků bez zkrácení. U žádného odjezdu se rozhodnutí nezměnilo. Čtyři neshody v 59,1–59,4 s přetrvaly. Dalším krokem je první sestavení a ověření měrek a obnovy v UE.

**Časová tolerance** se odvodí od přípustné chyby polohy a rychlosti. Například při 36 km/h a toleranci 1 m je celkem k dispozici 100 ms na chybu modelu, stáří vzorku i reakci hry. Před přijetím herního profilu zapsat jeho vlastní mez. Pokud ji měření nesplní, změnit rozlišení, metodu nebo odběr vzorků a scénu přeměřit.

## Od zobrazení k jízdě

<a id="e05"></a>

### E05 · Hladina, zvuk a diagnostika

- [ ] **E05.1** Z potvrzené mřížky E04 odvodit zaplavené plochy, normály hladiny a směr proudu. U zdí oříznout geometrii a vzorkování. Na mostě oddělit povrch vozovky a koryto.
- [ ] **E05.2** Napojit pěnu, zvuk a lokální efekty na průtok a relativní rychlost. Kapkám a pěně nepřidělovat další zásobu. U pádu vody s dobou letu evidovat zásobu na cestě v jádře.
- [ ] **E05.3** Doplnit měřicí pohled s výškou dna, hladinou, proudem, stářím vzorku, průtokem přes řez a rozdílem grafiky vůči fyzice. Zaznamenat stejnou kameru ve dne, v noci a při vypnutých efektech.

**Převzetí** · T14 a dokončení T20. Záznamy měrek a rozhodnutí tras se při změně grafické kvality shodují při totožných fyzikálních krocích. Voda ani interpolace nepřekročí uzavřenou zeď. Přiložit snímky včetně pohledu bez efektů.

<a id="e06"></a>

### E06 · Volba metody a výpočetní platformy

- [ ] **E06.1** Pro první cílovou hru zapsat minimální počítač, operační systém, rozlišení, grafické rozhraní, očekávané FPS, rozsah aktivní oblasti a přípustné stáří vzorků. Výchozí cíle z [kapitoly 32](FluidJenda.md#k32) jsou 60 FPS, do 2 ms pro vodu na GPU a do 1 ms na související práci CPU. Samostatně vymezit čas pro fyziku běžící výhradně na CPU.
- [ ] **E06.2** V C++ porovnat A a B při shodné síti i při podobné přesnosti. Zahrnout B se 640 a A s 1 280 buňkami v kanálu. V Údolí a zvětšených scénách změřit 256 × 128, 512 × 512 a 1 024 × 1 024 buněk. Zapsat fyzický rozměr, velikost buňky a počet vnitřních kroků.
- [ ] **E06.3** Po zahřátí třikrát přehrát 120 s bez vody, s fyzikou a s kompletním vzhledem. Zaznamenat medián, 95. a 99. percentil, nejhorší snímek, maximální paměť, čas strávený čekáním a poměr simulovaného a skutečného času.
- [ ] **E06.4** Pokud CPU splní čas, přesnost a odezvu, zachovat jej. Jinak nejprve změřit menší aktivní oblast. Při prokázaném omezení výpočtem buněk zkusit GPU přes Render Dependency Graph. Oddělit výpočet hran a aktualizaci buněk. Asynchronně vracet měrky a součty včetně času. Celá síť nemá putovat ke každému kolu.

**Převzetí** · Uložit srovnávací tabulku a zdůvodnit volbu pro každý profil. Každá nasazená varianta zopakuje fyzikální testy a zkoušku tras. Při GPU navíc porovnat T15. Vždy ponechat referenční CPU a jediného vlastníka zásoby na oblast. Pokud cíle nevyjdou, zveřejnit největší ověřený rozsah a odložit rozšíření oblasti.

<a id="e07"></a>

### E07 · Déšť, půda, kanalizace a rychlý čas

- [ ] **E07.1** Z časového průběhu deště odvodit vodu podle odkryté plochy a překrytí bouřkou. Střecha, mostovka a povrch pod nimi nesmějí přijmout stejnou srážku dvakrát. Doplnit omezený vsak a výpar.
- [ ] **E07.2** Přidat jednu vpusť, šachtu, potrubí, výusť, čerpadlo a volitelnou zpětnou klapku. Vyzkoušet plnou šachtu a vzdutí od řeky. Zaznamenat, zda odtok omezila vpusť, navazující síť, nebo dolní hladina.
- [ ] **E07.3** Vytvořit podjezd 600 m². Při zrychlení času zachovat zlomové body zdrojů, maxima a dobu nad prahem. Při skluzu snížit urychlení. Porovnat stejnou bouřku na suché a téměř plné půdě.

**Převzetí** · T03, T12, T16–T19 a T22. Po zaplnění sítě se žádná voda neztratí. Změna rychlosti hry zachová zaznamenanou špičku i dobu zaplavení. Výstupem je uložený scénář městského podjezdu s přehledem všech zásob.

<a id="e08"></a>

### E08 · Měkký povrch a oddělené koleje

- [ ] **E08.1** Připravit zátěžovou desku a suchý i mokrý vzorek stejné půdy. Změřit tlak, zaboření a návrat po odlehčení. Rozlišit pružnou deformaci, zhutnění a vytlačenou zeminu. Zaboření omezit pevným podložím.
- [ ] **E08.2** V okolí kontaktu zkusit podrobnost 2–5 cm. Zapsat dráhu mezi kontakty, valy a trvalý profil. Geometrii, oporu a kapacitu pro vodu aktualizovat ze stejné revize.
- [ ] **E08.3** Pro nespojené prohlubně evidovat samostatnou zásobu, vztah objem–hladina a výšku propojení. Při návratu detailu obnovit i rozdělení vody. Zkusit spojení obou kolejí kanálkem.

**Převzetí** · T11 a T21 včetně uložení a obnovy. Pro tentýž profil ověřit výšku opory v levé stopě, středu i pravé stopě. Po přepnutí podrobnosti se nesmí naplnit původně suchá kolej.

<a id="e09"></a>

### E09 · Chaos Vehicles a skutečný průjezd

- [ ] **E09.1** Ověřit rozhraní a jednotky vybrané verze UE na jednom voze. Pro každé kolo zaznamenat kontakt, zatížení, plochu, smyk, materiál, oporu a stáří vzorku. Při ztrátě kontaktu nevytvářet stopu ani záběr.
- [ ] **E09.2** Srovnat jízdu na suchu, v bahně a v brodu. Oddělit přilnavost, odpor vytlačování, vztlak a odpor vůči relativní rychlosti. Každou sílu počítat právě jednou. Na stojícím tělese ověřit, že vytlačení 0,5 m³ ve zkušební nádrži s plochou 10 m² zvedne hladinu o 5 cm.
- [ ] **E09.3** Přehrát [R1–R6](FluidJenda.md#k24) se stejnou počáteční stopou, pneumatikami a ovládáním. Měřit čas, brzdnou dráhu, prokluz, profil kolejí a boční odchylku při změně směru proudu. Ověřit čtvrtý průjezd po uložení třetího.
- [ ] **E09.4** Porovnat výsledek jízdy s předpovědí profilů E04. V samostatných jízdách odvodit vliv podélného a příčného proudu a ověřit jej na dalších průjezdech. Nenastavovat jednu mez aquaplaningu pro všechny vozy.

**Převzetí** · T10, T13, T14 a protokol R1–R6. Změna směru proudu obrátí směr bočního účinku. Obnovená stopa odpovídá nepřerušené jízdě v předem zapsaných tolerancích. U neověřených materiálů označit parametry jako herní odhad.

## Rozšíření a vydání

<a id="e10"></a>

### E10 · Zimní povrch

- [ ] **E10.1** Evidovat výšku sněhu, hustotu, vodní ekvivalent a podíl ledu. Omezit tání dostupnou zásobou. Rozlišit teplotní meze pro začátek a konec přechodu.
- [ ] **E10.2** Propojit stlačení, odhrnutí do valů, změnu opory a přilnavost s povrchem E08–E09. Přehrát stejnou oblevu bez průjezdu a po průjezdu.

**Převzetí** · Vrstva 0,20 m při 150 kg/m³ i stlačená vrstva 0,10 m při 300 kg/m³ dají po úplném roztání bez ztrát 30 l/m². Zahrnout vodu ve valech. Doložit odlišnou odezvu vozu na čerstvém sněhu a ledu a správnou obnovu během tání.

<a id="e11"></a>

### E11 · Volitelná eroze a nánosy

- [ ] **E11.1** Sledovat jednu minerální složku v kg ve dně, v proudu a za hranicí. Odtržení omezit dostupnou zeminou a pevným podložím. Při vyschnutí zachovat sediment. Změny dna provádět přes pravidla E04.
- [ ] **E11.2** Změřit po 600 s měkký a zpevněný břeh při dvou délkách kroku. Porovnat hmotnost, průřez a maximální změnu dna. S vypnutou erozí přehrát referenční scénu E03.

**Převzetí** · Doložit nezávislé bilance vody a zeminy. Před měřením stanovit toleranci změny profilu při půlení kroku. Pokud výsledek není stabilní, profil vydat bez eroze a uložit problematickou scénu jako regresní test.

<a id="e12"></a>

### E12 · Dlaždice, povodí a Anglické nábřeží

- [ ] **E12.1** Začít dvěma stejně jemnými dlaždicemi se shodným časem. Po T08 zavést hrubou oblast a detailní okno. Na hranici porovnávat integrál toku přes všechny jemné hrany a podkroky. Vlastnictví zásoby převádět v jednom potvrzeném okamžiku.
- [ ] **E12.2** Oddělit fyziku povodí od World Partition. V dálce udržet nádrže, čas dotoku, přehrady a izolované prohlubně. Vyzkoušet rychlý přesun kamery, návrat vozu, špičku paměti, uložení během změny a dobu do prvního platného vzorku.
- [ ] **E12.3** Pro každou mapovou vrstvu evidovat původ, revizi, oprávnění k použití, jednotky, výškový systém, transformaci a úpravy. Ověřit alespoň tři nekolineární body a známé výšky. Oddělit mostovku, pilíře, koryto, zeď, chodník, pruhy a svody.
- [ ] **E12.4** Po syntetickém T20 zpracovat pouze pilot Wilsonův most – Anglické nábřeží – Radbuza. Přehrát [P1–P4](FluidJenda.md#k22) a zvlášť změnit výšku koruny o ±5 cm. Zaznamenat místo a čas přelití, uzavřený pruh a citlivost na odhad výšky.
- [ ] **E12.5** Pro strategii propojit hrubé povodí s nádrží a změnou využití půdy. Náhled stavby spouštět na kopii stavu. Zopakovat T22 při zrychleném čase i mimo dohled kamery.

**Převzetí** · T08, T09, T15 podle cílových platforem, T20–T22 podle profilu. Při běžném stavu teče řeka pod suchým mostem. Zeď do překročení koruny nepropouští. Voda se po přesunu detailu nezdvojí ani nezmizí. Rozšíření na město podmínit protokolem pilotu a maximálními paměťovými nároky.

<a id="e13"></a>

### E13 · Přenos do další hry a vydání

- [ ] **E13.1** Připravit české popisy parametrů, validaci importu, měřicí panel, řez, obnovu scénáře a šablony nádrže, Údolí, podjezdu a měkké cesty podle dostupných modulů.
- [ ] **E13.2** Zavést verzi formátu a převod podporovaných starších uložení na kopii. Ověřit odmítnutí poškozeného souboru, neshody mapy a nepodporované verze. Vyzkoušet návrat k minulému balíčku s původním uložením.
- [ ] **E13.3** Do čistého projektu nainstalovat pouze vodu. Do druhého přidat dostupná rozšíření. Ověřit shodnou bouřku při shodné mapě, materiálech a vypnutých dodatečných vlivech. Sestavit samostatnou hru bez editorových závislostí.
- [ ] **E13.4** Připravit balíček pro zvolenou verzi UE, seznam modulů a licencí, příklady, postup instalace a aktualizace, kompatibilitu uložených dat, měření a známá omezení.

**Převzetí** · Čistá instalace podle návodu, průchod všemi testy zvoleného profilu a odzkoušený návrat. Uvést konkrétní revizi, UE, operační systémy, hardware a podporované rozměry. Neověřenou kombinaci neuvádět mezi podporovanými.

<a id="testy"></a>

## Přejímací testy podle etap

T01–T15 zachovávají zadání z [kapitol 35 a 36](FluidJenda.md#k35). T05a rozšiřuje T05. T16–T22 doplňují sedm nových scénářů. Sloupec etap určuje, kdy test zavést nebo rozšířit. Při dalších změnách příslušného výpočtu ho opakovat.

| Test | Etapy | Scéna a výsledek potřebný k převzetí |
|---|---|---|
| T01 · Klid | E03 | 600 s nad nerovným dnem. V trvale mokré části změna hladiny pod 1 mm a rychlost pod 0,001 m/s. |
| T02 · Bilance | E03 | Uzavřená vlna po 600 s. V každém kroku nezáporná hloubka a odchylka nejvýše 0,01 % počáteční zásoby. |
| T03 · Déšť | E03, E07 | Bez odtoku a dalších ztrát 24 mm/h × 15 min na 2 000 m² přidá 12 m³ ± 0,012 m³. |
| T04 · Příval | E03 | Za 30 s lineárně z 0 na 4 m³/s, poté za 30 s na nulu. Objem 120 m³ ± 0,12 m³ i při kroku nedělícím 30 s. |
| T05 · Průrva | E02, E06 | Průměrná absolutní chyba hloubky v kanálu po 2 s klesá na každé jemnější síti. Při 640 buňkách je pod 5 mm. |
| T05a · Měrka | E02, E06 | Ve vzdálenosti 4 m měřit první dosažení 2, 10 a 20 cm včetně znaménka odchylky od Rittera. Ověřit shodu přepisu podle [tabulky](#mereni). |
| T06 · Suchý břeh | E03 | Deset cyklů naplnění a vypuštění. Žádné neplatné číslo, záporná hloubka nebo nevysvětlená ztráta. |
| T07 · Hráz | E04 | Zavřít, otevřít a zavřít. Před otevřením žádný průsak. Úbytek odpovídá příjmu a vodě na cestě. |
| T08 · Dlaždice | E12 | Přenesený objem proti souvislé mapě stejného rozlišení do 0,1 %. Bez stojaté čáry na švu. |
| T09 · Uložení | E04, E12 | Uložit během otevírání hráze, pokračovat 60 s. Rozdíl zásoby do 0,01 % vůči souvislému běhu, žádná opakovaná událost. |
| T10 · Kola | E09 | Zvednuté kolo nezanechá stopu. Zbylá kola reagují jednotlivě na svůj podklad. |
| T11 · Kapacita | E08 | Dvě uzavřené pravoúhlé koleje, každá 10 × 0,25 × 0,08 m. Celkem 400 l s odchylkou do 2 %. |
| T12 · Podjezd | E07 | Přítok 90 l/s a odvody 60, 30, 0 l/s. Po 300 s zbývá postupně 9, 18, 27 m³ s odchylkou do 0,1 %. |
| T13 · Čas | E04, E09 | Stejné fyzikální kroky při 30, 60 a 120 FPS. Rozdíl času příchodu nejvýše jeden krok. |
| T14 · Grafika | E05, E09 | Bez pěny, odrazů a částic se nezmění výšky na měrkách ani rozhodnutí o průjezdu. |
| T15 · Platformy | E06, E12, E13 | Srovnat CPU a GPU, pak Windows a macOS. Navržený rozdíl maximální hloubky na mokrých měrkách do 2 cm. Čelo hodnotit samostatně. Nedostupnou dvojici označit jako neověřenou. |
| T16 · Souběh | E03, E07 | Z 10 l při požadavcích 8/6/6 l stejné priority dostanou příjemci 4/3/3 l ve všech šesti pořadích. |
| T17 · Kapacita cíle | E03, E07 | Stejné požadavky. První příjemce pojme pouze 2 l. Po omezení u zdroje a pak u cíle dostanou 2/3/3 l. Zbylé 2 l zůstávají u zdroje. |
| T18 · Suchý start | E03, E07 | Déšť 24 mm/h po 12 s na uzavřené suché ploše 2 000 m². Zachovat 0,16 m³, tedy 0,08 mm, i pod prahem pro rychlost. |
| T19 · Událost | E03, E04, E07 | Zdroj 1 m³/s od 0,37 do 0,83 s bez ztrát, uložení v 0,50 s. Po 1 s přírůstek 0,46 m³ i po obnově a při jiném FPS. |
| T20 · Zeď | E04, E05, E12 | Pod korunou zdi zůstane suchá strana suchá i méně než půl buňky od hrany. Otočit zeď o 45°. Ověřit tok, dotaz i grafiku. |
| T21 · Izolované koleje | E08, E12 | T11 se stejnou výškou dna. Po obnově 150/0 l a 6/0 cm. Spojit u dna kanálkem se zanedbatelným objemem. Po ustálení 75/75 l a 3/3 cm. |
| T22 · Špička | E07, E12 | Prázdný podjezd, odvod 60 l/s podle dostupnosti. Porovnat přítok 90 l/s po 300 s s 180 l/s po prvních 150 s a nulou ve zbytku. V obou případech zůstane 9 m³. Maxima 9 a 18 m³, čas nad 12 m³ je 0 a 150 s. |

**Práce s tolerancemi.** Při nulovém referenčním objemu použít v malé scéně původní absolutní mez 0,001 m³. Pro izolované výpočty T16–T19 navrhujeme přísnější mez 10⁻⁶ m³ na jednotlivý převod či přírůstek. U T20 nepřipustit žádný přenos přes zavřenou hranu. Pro T21 po ustálení navrhujeme ±0,1 l na kolej, bez přenosu do oddělené suché koleje. Pro T22 použít objemovou mez T12 a čas do jednoho fyzikálního kroku. Jakékoli neplatné číslo test zastaví. Při změně meze uvést důvod a výsledek podle obou mezí.

<a id="mereni"></a>

## Co ukázalo srovnání A a B

Vodorovný kanál má délku 80 m, šířku 1 m a počáteční objem 40 m³. Vlevo je hloubka 1 m, vpravo sucho. V čase nula zmizí přepážka v místě x = 0. Měrka je v x = 4 m. Hloubku interpolovat lineárně mezi středy buněk a první vzestupné dosažení prahu mezi sousedními časy. Pro počáteční hloubku H a práh d dává [Ritterovo řešení](FluidJenda.md#k37) čas `t = x / [√(gH) · (2 − 3√(d/H))]` pro x > 0 a 0 < d < 4H/9.

- **A** používá Rusanovův tok a explicitní Eulerův krok přesně podle kapitoly 38.
- **B** používá stejný tok s lineární rekonstrukcí hloubky a rychlosti MUSCL, omezovačem minmod a dvoustupňovým SSPRK2. V obou stupních hlídá mez CFL 0,45 a začíná s rezervou 2 %. Změnilo se prostorové i časové schéma.

Následují naměřené hodnoty z Pythonu 3.12.14 a NumPy 2.3.5. Průměr je absolutní chyba hloubky po 2 s přes celý kanál. Záporná chyba času značí předčasné dosažení prahu. Průchody počítají všechna vyhodnocení toků přes síť včetně opakování.

| Buňky | Metoda | Průměr | Δt při 2 cm | Δt při 10 cm | Δt při 20 cm | Průchody |
|---|---|---|---|---|---|---|
| 160 | A | 8,719 mm | +96 ms | −22 ms | −364 ms | 37 |
| 160 | B | 4,012 mm | +165 ms | −18 ms | −201 ms | 96 |
| 320 | A | 6,036 mm | +155 ms | −28 ms | −288 ms | 79 |
| 320 | B | 2,092 mm | +147 ms | −68 ms | −106 ms | 194 |
| 640 | A | 3,908 mm | +148 ms | −49 ms | −187 ms | 167 |
| 640 | B | 1,046 mm | +93 ms | −32 ms | −53 ms | 400 |
| 1 280 | A | 2,405 mm | +114 ms | −43 ms | −115 ms | 355 |
| 1 280 | B | 0,526 mm | +39 ms | −16 ms | −27 ms | 855 |

**Kontrola přepisu E02.** Vycházet z nezaokrouhleného CSV z [přílohy](#pokus). Pro stejné 1D schéma v C++ ve dvojité přesnosti navrhujeme odchylku průměru do 0,001 mm a časů T05a do 1 ms vůči příslušnému běhu Pythonu. Vedle toho uvést skutečnou odchylku od analytického řešení. Počet průchodů je diagnostický údaj. Není měřením doby běhu.

**Rozhodnutí pro Údolí.** Na 640 buňkách ve chvíli 1,80 s vychází přesně 18,50 cm, pro A 20,54 cm a pro B 19,08 cm. A splní T05, přitom by při hranici 20 cm trasu zavřela předčasně. B chybu uzavření snížila ze 187 na 53 ms. Na síti s buňkou 0,5 m však B dosáhla prvních 2 cm o 165 ms později než přesné řešení, A jen o 96 ms. Pro výběr proto použít i T05a, výsledky v Údolí a skutečné náklady z E06. Z 1D pokusu nelze vyvodit stabilitu na svahu nebo výkon UE.

<a id="overeni"></a>

## Jak etapu ověřit a odevzdat

### Spouštění testů

Samostatné testy z E01.2 lze spustit z kořene repozitáře těmito příkazy.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release
ctest --test-dir build/core -C Release --output-on-failure
```

- **Každá změna jádra** spustí v automatizaci sestavení, jednotkové a malé referenční testy. Chybný výsledek má vrátit nenulový kód, popis prvního rozdílu a soubor s reprodukcí.
- **Každá změna integrace** spustí na stroji s odpovídající verzí UE testy Automation Test Framework pod skupinou `FluidJenda`. Ověřit i otevření mapy a běh samostatně sestavené hry z čistého stažení. Uložit skutečné příkazy a protokoly. Zelený výsledek CTest nedokládá sestavitelnost v UE.
- **Před dokončením etapy** zopakovat dotčené starší scénáře, dlouhé běhy a podle profilu jízdy nebo měření výkonu. Těžká měření provádět na označeném cílovém hardwaru bez jiné souběžné zátěže.

### Jak evidovat postup

1. Každý úkol má v seznamu stabilní číslo. Pro jednu změnu uvést číslo úkolu, předpoklady, počáteční stav, záměr a očekávaný výsledek. Při opravě nejprve uložit nejmenší scénu, která chybu ukáže.
2. Pro každý scénář uchovat verzi vstupu, rozměry a jednotky, výchozí stav, časované události, nastavení metody, měrky, očekávané hodnoty a tolerance. Závislost na náhodě vyžaduje uložený počáteční stav generátoru.
3. Do protokolu `docs/protokoly/E??.md` uložit revizi kódu, nástroje, OS, hardware, konfiguraci sestavení, příkazy a výsledky. U každé zkoušky uvést očekávání, skutečnost, odchylku, mez a stav **prošlo / selhalo / neprovedeno / mimo profil** s důvodem. Rozsáhlé záznamy připojit odkazem.
4. Odškrtnout dokončený úkol a připojit odkaz na důkaz. Etapa je hotová, až projdou povinné zkoušky daného profilu. Při selhání zachovat poslední ověřenou variantu a zaznamenat příčinu, dopad a další měření. Před změnou tolerance zachovat původní protokol.

### Co může změnit pořadí prací

| Signál | Rozhodnutí a ověření |
|---|---|
| Verze UE nebo přístup k cílové platformě chybí | Pokračovat na přenositelném jádru a scénářích. Otevřený bod ověřit na stroji s UE před převzetím integrace. |
| Celkový objem sedí, lokální měrky nesouhlasí | Zmenšit problém na jedinou hranu, dlaždici nebo odběr. Zkontrolovat změnu místní zásoby a čas příchodu. |
| Vyšší řád poruší klid, vytvoří zápornou hloubku nebo zhorší rozhodnutí | Vrátit profil na A. B ponechat v oddělených testech do vyřešení konkrétní scény. |
| Vzorek přijde ke kolu pozdě | Změřit celé zpoždění. Zkusit menší oblast na CPU a nově posoudit T10, T13 a průjezd. |
| Chybí výška, možnost dalšího užití dat nebo stabilní převod | Zachovat syntetický řez. Nevydávat neověřenou vrstvu jako skutečný podklad. |
| Uložení nelze převést nebo se změní chování po aktualizaci UE | Obnovit poslední funkční kombinaci pluginu, enginu a původního souboru. Migraci zopakovat odděleně na kopii. |

Do prvního vydání neplánovat síťovou synchronizaci, plnou podzemní hydrologii ani objemovou 3D simulaci celé řeky. Nové jevy zařadit až s konkrétním herním scénářem, očekávaným výsledkem a měřením nákladů.

<a id="pokus"></a>

## Příloha · Opakování T05 a T05a před vznikem pluginu

Níže je úplný referenční pokus pro E02. Kód uložit jako `porovnani.py`. V prostředí s Pythonem 3 a NumPy vypsat souhrn a časové řady. CSV používá desetinnou tečku. Příloha pracuje pouze s vodorovným kanálem.

```sh
python3 porovnani.py > vysledky.csv
python3 porovnani.py --prubeh > prubeh.csv
```

<details>
<summary>Zdrojový kód pokusu v Pythonu pro obě metody</summary>

```python
#!/usr/bin/env python3
"""FluidJenda, návrh 1.0, revize efdc7a4. Nezávislé srovnání v 1D.

Python 3 + NumPy. Příkaz „python3 porovnani.py“ vypíše souhrn ve formátu CSV.
Volba „--prubeh“ vypíše časové řady v bodě x = 4 m. Desetinná tečka, SI
s výjimkou sloupců označených mm nebo ms. Bez souborových a síťových vstupů.

Pokus podle kapitol 35, 37 a 38 dokumentu docs/FluidJenda.md z projektu
https://github.com/JendaNDT/FluidJenda/tree/efdc7a4ea93e28cfb8b1513e04c8434efc2ef258
Vodorovné dno, jednotková šířka, výchozí hloubka vlevo 1 m, vpravo sucho.
Varianta B je experiment výhradně pro tento kanál. Nepoužívat bez úprav
na proměnném dně ani jako rozhodovací pomůcku při skutečné povodni.
"""
import argparse
import csv
import sys
import numpy as np

G, END, GAUGE, CFL = 9.81, 2.0, 4.0, 0.45
C = np.sqrt(G)  # c = sqrt(g*h0), h0 = 1 m
GRIDS = (160, 320, 640, 1280)
THRESHOLDS = (0.02, 0.10, 0.20)


def ritter(x, t):
    """Analytická hloubka, x měřeno od původní přepážky."""
    if t == 0:
        return np.where(np.asarray(x) < 0, 1.0, 0.0)
    return np.clip((2*C - np.asarray(x)/t)/(3*C), 0.0, 1.0)**2


def arrival(depth):
    """Čas dosažení prahu v bodě GAUGE > 0, pro 0 < depth < 4/9 m."""
    if not 0 < depth < 4/9:
        raise ValueError("Práh mimo obor řešení.")
    return GAUGE / (C*(2 - 3*np.sqrt(depth)))


def check(h, q):
    if not (np.isfinite(h).all() and np.isfinite(q).all() and h.min() >= 0):
        raise ArithmeticError("Záporná hloubka nebo neplatný stav.")


def velocity(h, q):
    return np.divide(q, h, out=np.zeros_like(q), where=h > 1e-10)


def base(h, q, dx, remaining):
    """Varianta A. Stejné pořadí operací jako v kapitole 38."""
    u = velocity(h, q)
    a = np.abs(u) + np.sqrt(G*h)
    dt = min(remaining, CFL*dx/a.max())
    s = np.maximum(a[1:], a[:-1])

    def flux(f, w):
        return (f[1:]+f[:-1]-s*np.diff(w))/2

    fh = np.r_[0., flux(q, h), 0.]
    p = G*h*h/2
    fq = np.r_[p[0], flux(q*u+p, q), p[-1]]
    return h - dt/dx*np.diff(fh), q - dt/dx*np.diff(fq), dt, 1


def half_slope(w):
    """Polovina omezeného přírůstku minmod od středu buňky k hraně."""
    d = np.diff(w)
    left, right = d[:-1], d[1:]
    same = np.sign(left) == np.sign(right)
    delta = np.where(same, np.sign(left)*np.minimum(abs(left), abs(right)), 0.)
    return np.r_[0., 0.5*delta, 0.]


def muscl_flux(h, q):
    """Rekonstrukce h a u s minmodem, na každé hraně jeden Rusanovův tok."""
    u = velocity(h, q)
    dh, du = half_slope(h), half_slope(u)
    hl, hr = (h+dh)[:-1], (h-dh)[1:]
    ul, ur = (u+du)[:-1], (u-du)[1:]
    ql, qr = hl*ul, hr*ur
    check(hl, ql)
    check(hr, qr)
    a = np.maximum(abs(ul)+np.sqrt(G*hl), abs(ur)+np.sqrt(G*hr))
    max_speed = max(a.max(), (abs(u)+np.sqrt(G*h)).max())
    fh = np.r_[0., (ql+qr-a*(hr-hl))/2, 0.]
    fl, fr = ql*ul+G*hl*hl/2, qr*ur+G*hr*hr/2
    fq = np.r_[G*h[0]**2/2, (fl+fr-a*(qr-ql))/2, G*h[-1]**2/2]
    return np.diff(fh), np.diff(fq), max_speed


def candidate(h, q, dx, remaining):
    """Varianta B. Dvoustupňová metoda SSPRK2 s kontrolou CFL v obou stupních."""
    f, r, a = muscl_flux(h, q)
    # Dvouprocentní rezerva omezuje počet opakování druhého stupně.
    dt = min(remaining, 0.98*CFL*dx/a)
    for attempt in range(1, 13):
        v, w = h-dt/dx*f, q-dt/dx*r
        check(v, w)
        f2, r2, a2 = muscl_flux(v, w)
        if dt*a2/dx <= CFL*(1+1e-12):
            v2, w2 = v-dt/dx*f2, w-dt/dx*r2
            check(v2, w2)
            return (h+v2)/2, (q+w2)/2, dt, 1+attempt
        # Malá rezerva omezuje počet opakování. První tok je neměnný.
        dt = 0.99*CFL*dx/a2
    raise ArithmeticError("Nepodařilo se dodržet CFL ve druhém stupni.")


def run(n, method, end=END):
    dx = 80/n
    x = (np.arange(n)+0.5)*dx - 40
    h = np.where(x < 0, 1., 0.)
    q = np.zeros(n)
    t, calls, worst_balance = 0., 0, 0.
    gauge = [(0., 0., 0.)]
    step = {"A": base, "B": candidate}[method]
    while t < end:
        h, q, dt, evaluations = step(h, q, dx, end-t)
        check(h, q)
        if not (dt > 0 and t+dt > t):
            raise ArithmeticError("Neplatný časový krok.")
        t += dt
        calls += evaluations
        worst_balance = max(worst_balance, abs(dx*h.sum()-40))
        # Měrka zůstává na stejném místě ve všech sítích. Zde není žádná zeď.
        gauge.append((t, np.interp(GAUGE, x, h), np.interp(GAUGE, x, q)))
    return x, h, np.array(gauge), calls, worst_balance


def crossing(gauge, depth):
    """První rostoucí průchod s lineární interpolací mezi časovými kroky."""
    t, h, _ = gauge.T
    hits = np.flatnonzero((h[:-1] < depth) & (h[1:] >= depth))
    if not len(hits):
        raise ArithmeticError("Do konce pokusu práh nenastal.")
    i = hits[0]
    return t[i] + (depth-h[i])*(t[i+1]-t[i])/(h[i+1]-h[i])


def summary(n, method):
    x, h, gauge, calls, balance = run(n, method)
    err = abs(h-ritter(x, END))
    depth, flow = gauge[-1, 1:]
    row = dict(varianta=method, bunky=n, dx_m=80/n, kroky=len(gauge)-1,
               vyhodnoceni_toku=calls, mae_mm=1000*err.mean(), max_mm=1000*err.max(),
               odchylka_objemu_konec_m3=abs((80/n)*h.sum()-40),
               max_odchylka_objemu_m3=balance,
               h_4m_2s_mm=1000*depth, u_4m_2s_m_per_s=flow/depth,
               h_4m_1_8s_mm=1000*np.interp(1.8, gauge[:, 0], gauge[:, 1]))
    for d in THRESHOLDS:
        mm = int(round(1000*d))
        t = crossing(gauge, d)
        row[f"t_{mm}mm_s"] = t
        row[f"ritter_{mm}mm_s"] = arrival(d)
        row[f"chyba_{mm}mm_ms"] = 1000*(t-arrival(d))
    return row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--prubeh", action="store_true", help="Časy kroků a údaje měrky.")
    args = parser.parse_args()
    out = csv.writer(sys.stdout, lineterminator="\n")
    if args.prubeh:
        out.writerow(["varianta", "bunky", "t_s", "h_m", "q_m2_s", "ritter_m"])
        for n in GRIDS:
            for m in "AB":
                for t, h, q in run(n, m)[2]:
                    out.writerow([m, n, t, h, q, ritter(GAUGE, t)])
    else:
        rows = [summary(n, m) for n in GRIDS for m in "AB"]
        out.writerow(rows[0].keys())
        out.writerows(r.values() for r in rows)


if __name__ == "__main__":
    main()
```

</details>

[Zpět na mapu vývoje](#mapa-vývoje) · [První úkol](#e01) · [Technický návrh](FluidJenda.md)
