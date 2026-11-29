# Popis kódu – Prší (úloha 8)

Tento dokument nepopisuje, *čo hra robí*, ale **čo robí ktorá časť kódu a prečo je napísaná práve takto**. Čísla riadkov v zátvorkách sú podľa aktuálneho `Prsi.cpp` (po každej úprave kódu sa trochu posunú, preto vždy uvádzam aj názov funkcie).

---

## 1. Súbory a štýl kódu

| Súbor | Úloha |
|---|---|
| `Prsi\CMakeLists.txt` | hlavný CMake: `project("Prsi" LANGUAGES CXX)`, pridá podpriečinok `Prsi` |
| `Prsi\Prsi\CMakeLists.txt` | `add_executable(Prsi "Prsi.cpp" "Prsi.h")`, štandard C++20 a kopírovanie `balicek.txt` k `Prsi.exe` |
| `Prsi\Prsi\Prsi.h` | konštanty, štruktúry, deklarácie (prototypy) funkcií |
| `Prsi\Prsi\Prsi.cpp` | všetka logika |
| `Prsi\Prsi\balicek.txt` | **vstupné dáta: všetkých 32 kariet balíčka** (načítavajú sa pri štarte každej hry) |
| `statistiky.txt` | výstupné dáta (vzniká sám pri prvej hre) |

**Prečo `.cpp`, ale kód vyzerá ako C?** Súbor sa kompiluje C++ kompilátorom (tak je nastavený projekt), ale používa sa len to, čo pozná aj čisté C: `printf`/`fgets`/`sscanf`/`fopen`, polia, `struct`, globálne premenné, obyčajné funkcie. Nie je tu žiadna trieda, `std::`, `iostream`, `string`, `vector`, ani preťažené funkcie. Jediný rozdiel oproti „čistému C“ je v `Prsi.h`: `struct Karta { ... };` bez `typedef`, lebo v C++ sa dá používať názov štruktúry priamo (`Karta k;`).

**Prečo sú v kóde `<stdio.h>` a nie `<cstdio>`?** Sú to rovnaké veci; `.h` verzie sú štýl jazyka C, čo sedí k zadaniu „C bez C++ nadstavby“.

---

## 2. `Prsi.h`

### Začiatok súboru
* `#pragma once` – súbor sa v jednej kompilácii vloží najviac raz.
* `#define _CRT_SECURE_NO_WARNINGS` **musí byť pred všetkými `#include`**. MSVC inak pri `sscanf`, `fopen`, `strcpy`, `sprintf` hlási varovanie C4996 („unsafe“) a navrhuje `_s` verzie, ktoré sú len pre Microsoft. Makro varovania vypne.
* `#include <stdio.h> <stdlib.h> <string.h> <time.h>` – `printf/fgets/fopen`, `rand/srand/system/exit`, `strlen/strcpy/strcmp/strcspn`, `time`.
* Blok `#ifdef _WIN32 ... #include <windows.h> ... #else #include <unistd.h>` – potrebné len pre pauzu (`Sleep` vo Windows, `sleep` v Linuxe). Pred `windows.h` sú dve makrá:
  * `WIN32_LEAN_AND_MEAN` – nenačítava sa zbytočne celé WinAPI,
  * `NOMINMAX` – `windows.h` inak definuje makrá `min` a `max`, ktoré by rozbili parametre `int min, int max` vo funkcii `nacitaj_cislo`.

### Konštanty (`#define`)
| Konštanta | Hodnota | Použitie |
|---|---|---|
| `POCET_FARIEB` | 4 | farby, veľkosť poľa názvov, rozsah výberu farby |
| `POCET_HODNOT` | 8 | 7, 8, 9, 10, Dolník, Horník, Kráľ, Eso |
| `POCET_KARIET` | 32 | veľkosť balíčka, odhadzovacej hromady a ruky |
| `MAX_HRACOV` | 5 | maximum hráčov |
| `DLZKA_MENA` | 30 | veľkosť poľa na meno (29 znakov + `'\0'`) |
| `MAX_STAT` | 100 | koľko hráčov sa zmestí do štatistík |
| `SUBOR_STAT` | `"statistiky.txt"` | názov súboru so štatistikami |
| `SUBOR_BALICEK` | `"balicek.txt"` | názov súboru s kartami balíčka |

Ruka má veľkosť `POCET_KARIET` (32) a nie napr. 10, pretože hráč môže po sedmičkách nazbierať veľa kariet; 32 je horná hranica (kariet v hre nie je viac), takže pole sa nikdy nepretečie.

### Špeciálne karty
```c
#define SEDEM   0
#define HORNIK  5
#define ESO     7
```
Hodnota karty je **index do poľa `NAZVY_HODNOT`**: `{"7","8","9","10","Dolnik","Hornik","Kral","Eso"}` → 7 má index 0, Horník 5, Eso 7. Vďaka tomu sa v kóde nepíšu „magické čísla“ (`k.hodnota == 5`), ale `k.hodnota == HORNIK`.

### Štruktúry
* `Karta { int farba; int hodnota; }` – farba 0–3 je index do `NAZVY_FARIEB`, hodnota 0–7 index do `NAZVY_HODNOT`. Karta je teda dvojica čísel a text sa pridáva až pri výpise (`nazov_karty`).
* `Statistika { char meno[DLZKA_MENA]; int vyhry; int hry; }` – jeden riadok štatistík.

### Prototypy
Funkcie sa volajú skôr, než sú v `Prsi.cpp` definované (napr. `pockaj_enter` volá `uloz_statistiky`, ktorá je definovaná neskôr), preto musia byť deklarované v hlavičke. `(void)` v zozname parametrov znamená „žiadne parametre“ (štýl C).

---

## 3. Globálne premenné (`Prsi.cpp`, r. 9–30)

Stav hry je v **globálnych premenných**, nie v štruktúre odovzdávanej do funkcií. Je to zámerne jednoduché: takmer každá funkcia (`moze_zahrat`, `zahraj_kartu`, `trest`…) potrebuje vidieť balíček, ruky a pravidlové príznaky, a posúvať to všetko cez parametre by sa čítalo horšie. Cena: funkcie nie sú nezávislé a pri novej hre treba stav ručne vynulovať (robí to `hra`).

| Premenná | Čo drží |
|---|---|
| `NAZVY_FARIEB`, `NAZVY_HODNOT` | texty farieb a hodnôt (polia ukazovateľov na reťazce) |
| `balicek[]`, `pocetBalicek` | dobieracie karty; **vrch balíčka je koniec poľa** (`pocetBalicek - 1`), takže „potiahnutie“ karty je len `pocetBalicek--` – bez posúvania prvkov |
| `odhodene[]`, `pocetOdhodenych` | odhadzovacia hromada, vrch je rovnako na konci |
| `ruka[hráč][karta]`, `pocetVRuke[hráč]` | 2D pole: riadok = hráč, v riadku sú jeho karty; počet platných kariet je zvlášť |
| `mena[hráč][…]`, `jePocitac[hráč]` | mená a príznak 1 = počítač / 0 = človek |
| `pocetHracov` | koľko hráčov práve hrá |
| `dobera` | koľko kariet „visí“ kvôli sedmičkám (0, 2, 4, 6, …) |
| `eso` | 1 = predchádzajúci zahral eso, ďalší musí zahrať eso alebo stojí |
| `aktFarba` | farba, ktorá sa **práve hrá** (môže sa líšiť od farby vrchnej karty po Horníkovi) |
| `stat[]`, `pocetStat` | štatistiky načítané zo súboru |

Hráč má jednotný index 0…`pocetHracov-1`; v single-playeri je človek vždy index 0 a počítače 1…N. Preto stačí všade jedno číslo (`hrac`) a typ hráča sa rozlišuje len cez `jePocitac[hrac]`.

---

## 4. Pomocné funkcie pre vstup/výstup (r. 33–101)

### `vymaz_obrazovku` (r. 33)
`system("cls")` vo Windows, `system("clear")` inak. Reťazec sa vyberá makrom `CISTIACI_PRIKAZ` v `#ifdef _WIN32`, aby sa to dalo preložiť aj na Linuxe. Používa sa len v multiplayeri.

### `pockaj_enter` (r. 38)
Vypíše „Stlac Enter…“ a prečíta riadok `fgets`. Návratová hodnota sa **kontroluje na `NULL`**: `fgets` vráti `NULL`, keď skončí vstup (Ctrl+Z / Ctrl+D, alebo keď je vstup presmerovaný zo súboru). Bez tejto kontroly by sa program pri konci vstupu točil v nekonečnom cykle. Pri `NULL` sa uložia štatistiky a program sa ukončí (`exit(0)`).

### `pockaj_sekundu` (r. 49) – pauza po ťahu počítača
```c
fflush(stdout);
Sleep(1000);   // Windows, hodnota v milisekundách
sleep(1);      // Linux, hodnota v sekundách
```
* `fflush(stdout)` je tu **dôležitý**: výstup do konzoly býva bufferovaný a text by sa mohol zobraziť až *po* pauze. Flush vynúti, že ťah počítača je na obrazovke skôr, než sa začne čakať.
* Windows a Linux používajú rôzne funkcie s rôznymi jednotkami (ms vs. s), preto je to v `#ifdef`.
* Volá sa v `hra` **iba po ťahu počítača** (r. 474). Počítač existuje len v single-playeri, takže v multiplayeri sa pauza nikdy nevykoná. Po ťahu človeka sa nečaká (hráč je zvyknutý, že po jeho vstupe sa hneď pokračuje).

### `nacitaj_cislo` (r. 59)
Načíta celé číslo v rozsahu `min`–`max` a opakuje sa, kým nie je vstup správny.
* **Prečo `fgets` + `sscanf` a nie `scanf("%d")`?** `scanf` ponechá v bufferu znak nového riadku (a pri zadaní písmena ostane znak v bufferu navždy a cyklus sa zasekne). `fgets` načíta vždy celý riadok, takže nič nezostane „visieť“ a písmená aj prázdny riadok sa dajú ošetriť bez čistenia bufferu.
* `sscanf(...) == 1` – vráti počet úspešne načítaných položiek; ak sa číslo nenačíta (napr. „abc“), nie je rovné 1 a premenná `cislo` sa vôbec nepoužije. Podmienka s `&&` sa vyhodnocuje zľava, takže `cislo` sa porovnáva až keď je načítané.
* Pri `NULL` z `fgets` (koniec vstupu) opäť uloží a skončí.

### `nacitaj_text` (r. 77) – prezývka
* `riadok[strcspn(riadok, "\r\n")] = '\0';` – `strcspn` vráti pozíciu prvého znaku `\r` alebo `\n`; na to miesto sa zapíše `'\0'` a tým sa zahodí koniec riadku (funguje aj pre Windows `\r\n`, aj pre riadok bez `\n`).
* Medzery sa menia na `_`: štatistiky sa čítajú pomocou `fscanf("%s")`, ktorý číta len po prvú medzeru – meno „Jan Novak“ by sa v súbore rozdelilo na dve položky a súbor by sa pokazil.
* Podmienka `strlen > 0 && strlen < velkost` – meno nesmie byť prázdne a musí sa zmestiť aj s ukončovacím `'\0'`. Ak nesplní, vypíše chybu a pýta sa znova.
* Obmedzenie: `riadok` má 100 znakov, takže pri extrémne dlhom vstupe by `fgets` načítal len začiatok a zvyšok by sa načítal pri ďalšej otázke. Pri bežnom použití nehrozí.

---

## 5. Karty a balíček (r. 104–237)

### `nazov_karty` (r. 104)
`sprintf(vystup, "%s %s", NAZVY_FARIEB[k.farba], NAZVY_HODNOT[k.hodnota])` poskladá text typu `Srdce Eso` do poľa, ktoré mu dá volajúci. Volajúci majú `char text[50]` – najdlhší text (`Zelene Hornik`) má 13 znakov, takže rezerva je dostatočná.

### `najdi_index` (r. 110)
Pomocná funkcia: prejde pole textov (`NAZVY_FARIEB` alebo `NAZVY_HODNOT`) a pomocou `strcmp` vráti pozíciu, na ktorej je hľadaný text, alebo **-1**, ak tam nie je. Pozícia v poli je presne hodnota, ktorú karta ukladá (`farba`, `hodnota`), takže slúži ako „preklad textu zo súboru na číslo“.

### `nacitaj_balicek` (r. 123) – balíček sa nevytvára v kóde, ale číta zo súboru
Zadanie hovorí, že vstupné dáta sa majú predávať cez textové súbory, preto sa karty nevytvárajú cyklami, ale načítajú sa zo súboru `balicek.txt`. Jeho formát je **jedna karta na riadok: `farba hodnota`**, napr.
```
Srdce 7
Srdce 8
...
Zalud Eso
```
(32 riadkov; názvy musia presne zodpovedať `NAZVY_FARIEB` a `NAZVY_HODNOT`, vrátane veľkosti písmen.) Dôležité je, že poradie v súbore nie je dôležité – balíček sa potom aj tak zamieša.

Čo funkcia robí krok za krokom:
1. `fopen(..., "r")`; ak súbor neexistuje (`NULL`), vypíše chybu a vráti 0.
2. Cyklus `while (pocetBalicek < POCET_KARIET && fscanf(subor, "%19s %19s", ...) == 2)` číta dvojice slov. Podmienka `pocetBalicek < POCET_KARIET` je poistka pred pretečením poľa `balicek`; `%19s` obmedzuje slovo na 19 znakov (buffer má 20 – pre koncový `'\0'`); `== 2` znamená, že sa podarilo načítať obe slová, takže cyklus skončí aj pri konci súboru.
3. Každé slovo sa prevedie na číslo cez `najdi_index`. Ak je výsledok -1 (preklep, napr. „Osmicka“), vypíše sa presne, ktorá karta je zlá, súbor sa zatvorí a funkcia vráti 0.
4. **Kontrola duplicít** – pomocné 2D pole `pouzita[farba][hodnota]` (inicializované nulami cez `= { 0 }`). Ak je pole pre danú kartu už 1, karta sa opakuje → chyba. Vďaka kontrole 32 *rôznych* platných kariet vždy znamená, že balíček je úplný a každá karta tam je práve raz (súbor so 32 kartami, v ktorom sa napr. jedna opakuje, by inak spôsobil, že v hre chýba nejaká karta).
5. Platná karta sa zapíše do `balicek[pocetBalicek]` a `pocetBalicek` sa zvýši.
6. Po cykle sa ešte skúsi prečítať ďalšiu dvojicu; ak sa to podarí a už je načítaných 32 kariet, v súbore je **viac** kariet, než sa čakalo → chyba.
7. Nakoniec sa skontroluje, že `pocetBalicek == POCET_KARIET`, inak sa vypíše, koľko kariet v súbore je (napr. 30), a vráti sa 0.

Ak funkcia vráti 0, `hra` sa ukončí hneď na začiatku (bez pýtania mien) a program sa vráti do menu – hra sa so zlým balíčkom nezačne. Kontrola je tu preto, že chybný súbor (preklep, chýbajúci alebo opakujúci sa riadok) by inak ticho pokazil hru – napríklad by v nej chýbala karta alebo by bola dvakrát.

**Kde sa súbor hľadá?** `fopen("balicek.txt")` hľadá v *pracovnom priečinku* programu (rovnako ako `statistiky.txt`). Vo Visual Studiu je to priečinok s `Prsi.exe` (`out\build\...\Prsi`). Aby tam súbor bol, `Prsi\Prsi\CMakeLists.txt` obsahuje
```cmake
configure_file(balicek.txt ${CMAKE_CURRENT_BINARY_DIR}/balicek.txt COPYONLY)
```
Pri konfigurácii CMake skopíruje `balicek.txt` zo zdrojov k výslednému `.exe`; `COPYONLY` znamená kopírovanie bez dosadzovania premenných. `configure_file` sleduje zmeny zdrojového súboru, takže po úprave `balicek.txt` stačí znova spustiť CMake (Project → Configure / uložiť `CMakeLists.txt`).

### `zamiesaj_balicek` (r. 174) – Fisher-Yates
```c
for (i = pocetBalicek - 1; i > 0; i--) {
    j = rand() % (i + 1);        // náhodná pozícia 0..i
    prehodiť balicek[i] <-> balicek[j];
}
```
Od konca sa vyberá náhodná karta spomedzi tých, ktoré ešte nie sú „zafixované“, a prehodí sa na pozíciu `i`. Je to štandardný algoritmus, ktorý dáva **každé poradie kariet s rovnakou pravdepodobnosťou**. (Častá chyba je prehadzovať dve úplne náhodné pozície niekoľkokrát – tam to rovnomerné nie je.) `rand()` sa inicializuje raz v `main` cez `srand(time(NULL))`, inak by bola hra pri každom spustení rovnaká.

### `vezmi_kartu` (r. 188)
Daj hráčovi `hrac` jednu kartu z balíčka. Vracia 1 (podarilo sa) alebo 0 (už nie sú žiadne karty).
1. **Doplnenie balíčka:** ak je balíček prázdny a v odhadzovacej hromade sú aspoň 2 karty (`pocetOdhodenych > 1` – jedna musí ostať ako vrchná na stole):
   * uloží sa `vrch` = vrchná odhodená karta,
   * ostatné karty sa skopírujú do balíčka **v opačnom poradí** (`odhodene[pocetOdhodenych - 2 - i]`). Dôvod: karty sa z balíčka berú od konca, takže po obrátení sa ako prvá potiahne **najstaršia** odhodená karta – poradie sa zachová a nemieša sa (zadanie: „karty sa znovu nemíchajú“),
   * hromada sa zredukuje na jednu kartu (`odhodene[0] = vrch`).
2. Ak je balíček stále prázdny (všetky karty sú v rukách), funkcia vráti 0.
3. Inak sa posledná karta balíčka skopíruje do ruky hráča a zvýši sa jeho počet kariet.

### `moze_zahrat` (r. 215)
Rozhoduje, či sa karta `k` môže teraz zahrať. **Poradie podmienok je dôležité:**
1. `dobera > 0` → povolená je len sedmička (hráč „brzdí“ ťahanie). Vracia sa hneď, ostatné pravidlá sa neskúmajú – aj karta rovnakej farby je zakázaná.
2. `eso` aktívne → povolené je len eso.
3. Horník → vždy (až po predchádzajúcich dvoch, čiže Horníka nemožno dať na sedmičku ani na eso).
4. `k.farba == aktFarba` → rovnaká farba. Používa sa `aktFarba`, **nie farba vrchnej karty**, lebo po Horníkovi sa hrá zvolená farba.
5. `vrch.hodnota != HORNIK && k.hodnota == vrch.hodnota` → rovnaká hodnota, ale **nie na Horníka** (po Horníkovi sa hodnota nepočíta, len farba).

Funkcia nič nemení, iba číta globálny stav; preto sa dá volať aj na zobrazenie hviezdičiek (`zobraz_stol`).

---

## 6. Ťah hráča (r. 239–413)

### `zobraz_stol` (r. 239)
Vypíše vrchnú kartu, hranú farbu, upozornenia (`dobera > 0`, `eso`), počet kariet v balíčku, počty kariet súperov (cyklus preskočí `i == hrac`, teda seba) a ruku hráča očíslovanú od 1. Pri každej karte sa volá `moze_zahrat` a ak je zahrateľná, pridá sa ` *`. Formát `%2d` zarovná čísla (aby 9 a 10 boli pod sebou). Číslovanie pre hráča je od 1, v poli však od 0 – preto sa neskôr používa `cislo - 1`.

### `vyber_farby_clovek` (r. 276)
Vypíše 4 farby (1–4), načíta voľbu cez `nacitaj_cislo` a vráti `voľba - 1`, teda index 0–3 vhodný ako `aktFarba`.

### `zahraj_kartu` (r. 286) – stredobod pravidiel
1. `Karta k = ruka[hrac][index];` – **kópia karty sa urobí ako prvá**, pretože nasledujúci posun prvkov by pôvodnú pozíciu prepísal.
2. Cyklus posúva karty za `index` o jedno doľava a zníži sa `pocetVRuke` – karta z ruky zmizne bez „diery“.
3. Karta sa pridá na koniec `odhodene` (na vrch hromady).
4. Výpis „X zahral: karta“.
5. `aktFarba = k.farba;` – nastaví sa **vždy**, pre bežné karty aj sedmičku/eso. Ak ide o Horníka, prepíše sa nižšie.
6. Efekty:
   * **Sedmička:** `dobera += 2` (nie `= 2`) → sedmičky sa sčítajú; ak je na stole už 2, po ďalšej sedmičke je 4.
   * **Eso:** `eso = 1`. Ak sa na eso zahrá ďalšie eso, premenná je už 1 a ostane 1 – eso „putuje“ ďalej.
   * **Horník:** počítač farbu vyberie náhodne (`rand() % POCET_FARIEB`), človek cez `vyber_farby_clovek`. Pridaný výpis oznámi novú farbu (aby ju videli aj súperi).

Táto funkcia **nekontroluje, či je ťah legálny** – to je zodpovednosť volajúceho (`tah_clovek` / `tah_pocitac`), ktorý vopred volá `moze_zahrat`. Vďaka tomu je funkcia jednoduchá a rovnaká pre človeka aj počítač.

### `trest` (r. 326) – hráč nemá čo zahrať
Tri prípady v poradí rovnakom ako v `moze_zahrat`:
* `dobera > 0` – vypíše „berie N kariet“, počet si zapamätá v `pocet` a **hneď nuluje `dobera`**, aby ďalší hráč už nebral to isté.
* `eso` – hráč „stojí“; `eso = 0` (ďalší hráč je už v poriadku) a `pocet = 0`, takže sa nič neťahá.
* inak – ťahá sa 1 karta.

Potom cyklus `pocet`-krát volá `vezmi_kartu`. Ak to uspeje a ide o **človeka**, vypíše mu, akú kartu dostal (počítaču sa to nevypisuje – hráč nemá vidieť jeho karty). Ak už nie sú žiadne karty, vypíše sa hláška. Tá nastane, keď sú všetky karty v rukách.

Po `trest` ťah končí; vytiahnutú kartu hráč v tom istom ťahu už nehrá (zjednodušenie).

### `tah_clovek` (r. 360)
1. `zobraz_stol(hrac)` – ukáže situáciu.
2. Prejde ruku a spočíta zahrateľné karty (`mozne`). Ak je 0, zavolá sa `trest` a funkcia skončí (`return`) – hráč nemá na výber, takže sa ani nepýta.
3. Inak cyklus `while (1)` pýta číslo karty `1…pocetVRuke` a opakuje sa, kým hráč nezadá zahrateľnú kartu (`break`). Dvojitá validácia: najprv rozsah (v `nacitaj_cislo`), potom pravidlá (`moze_zahrat`).
4. `zahraj_kartu(hrac, cislo - 1)` – prevod číslovania od 1 na index od 0.

Hráč si nemôže dobrovoľne ťahať kartu, keď má zahrateľnú – drží sa to pravidla, že ak môžeš hrať, musíš.

### `tah_pocitac` (r. 390)
Do poľa `mozne[]` sa zapíšu **indexy** zahrateľných kariet (nie samotné karty), `pocetMoznych` je ich počet. Ak je 0 → `trest`. Inak `mozne[rand() % pocetMoznych]` vyberie náhodný index a zahrá sa. Prečo indexy: `zahraj_kartu` pracuje s pozíciou v ruke. Nakoniec vypíše, koľko kariet počítaču ostalo – počet kariet súpera je pri kartách verejná informácia.

---

## 7. `hra` – jedna celá hra (r. 415–512)

Parameter `jedenHrac`: 1 = single-player, 0 = multi-player.

**Načítanie balíčka (r. 422) a príprava hráčov (r. 427)**
* Úplne na začiatku `hra` sa volá `nacitaj_balicek()`. Ak vráti 0 (chýba súbor alebo je v ňom chyba), funkcia sa cez `return` hneď ukončí – hráč sa nepýta na mená a menu sa zobrazí znova s vypísanou chybou. Načítanie je zámerne **pred** pýtaním mien, aby sa nemusel nikto zbytočne zadávať údaje do hry, ktorá sa aj tak nezačne.
* Single: meno do `mena[0]`, `jePocitac[0] = 0`, počet súperov 1–4 → `pocetHracov = súperi + 1`; ostatní dostanú meno `Pocitac_N` (`sprintf`) a `jePocitac = 1`. Hráč je vždy index 0, takže **začína vždy človek**, ako zadanie vyžaduje.
* Multi: počet hráčov 2–5 a v cykle mená; `jePocitac[j] = 0` sa nastavuje pre každého explicitne, lebo globálne polia ostávajú z predchádzajúcej hry (single-player nastavil niektorým 1).

**Miešanie a rozdanie (r. 447)**
* `zamiesaj_balicek` – balíček načítaný zo súboru (v poradí, v akom je v `balicek.txt`) sa zamieša pred každou hrou; súbor sa teda nemení, mieša sa len pole v pamäti.
* `pocetOdhodenych = 0` a vynulovanie `pocetVRuke` – pozostatky z predošlej hry.
* Dve vnorené slučky `for (i<4) for (j<pocetHracov) vezmi_kartu(j)` – rozdáva sa **kolečkom po jednej karte** (nie hráčovi 4 naraz), ako v reálnej hre. Používa sa `vezmi_kartu`, takže sa nič nemusí kopírovať ručne.

**Prvá karta (r. 459)**
Odoberie sa vrchná z balíčka (`pocetBalicek--`, **bez** `vezmi_kartu`, lebo karta nejde do ruky) a dá sa na odhadzovaciu hromadu. `aktFarba` sa nastaví podľa nej a **`dobera = 0; eso = 0;`** – bez toho by sa mohli prenášať príznaky z minulej hry (globálne premenné!). Jej špeciálny efekt sa nevyvoláva – berie sa ako bežná karta.

**Hlavná slučka (r. 468)**
```c
naRade = 0; vitaz = -1;
while (vitaz < 0) { ...ťah...; kontrola výhry alebo posun na ďalšieho; }
```
`vitaz = -1` je „strážca“ – kým nikto nevyhral, má -1; po výhre sa tam uloží index víťaza a cyklus skončí.

V jednej iterácii:
* **Počítač:** výpis „--- Tah: meno ---“, `tah_pocitac`, potom **`pockaj_sekundu()`** (r. 474) – 1 s pauza, aby hráč stihol prečítať, čo počítač spravil.
* **Človek v multiplayeri:** vymaže sa obrazovka, ukáže sa len „Na rade je: meno“ a čaká sa na Enter (`pockaj_enter`), znova sa vymaže a až potom sa volá `tah_clovek`. Po jeho ťahu ďalší `pockaj_enter`, aby si hráč stihol prečítať výsledok, kým obrazovku nezmaže ďalší hráč. Vďaka tomu súperi nikdy nevidia cudziu ruku.
* **Človek v single-playeri:** len výpis „--- Tvoj tah ---“ a `tah_clovek`. Obrazovka sa nemaže, aby hráč videl v histórii, čo zahrali počítače.
* Po každom ťahu: ak má hráč 0 kariet → `vitaz = naRade`; inak `naRade = (naRade + 1) % pocetHracov` (operátor `%` zabezpečí návrat z posledného hráča na prvého). Kontrola je **pred** posunom, aby sa víťaz nestratil.

**Koniec (r. 503)**
V multiplayeri sa ešte raz vymaže obrazovka a vypíše sa banner `VYHRAL: meno`, potom `zapis_vysledok_hry(vitaz)` (zápis do štatistík a súboru).

---

## 8. Štatistiky (r. 514–619)

Súbor `statistiky.txt` má na každom riadku `meno vyhry hry`, napr. `Jakub 3 7`. Je to najjednoduchší formát čitateľný aj v poznámkovom bloku a dobre sa načíta `fscanf`.

### `nacitaj_statistiky` (r. 514)
`fopen(..., "r")`; ak vráti `NULL`, súbor ešte neexistuje (prvé spustenie) a štatistiky sú prázdne. Inak `fscanf(subor, "%29s %d %d", …) == 3` v cykle načíta riadky:
* `%29s` – **maximálne 29 znakov**, aby sa `meno[30]` s koncovým `'\0'` nepretieklo ani pri poškodenom súbore,
* podmienka `== 3` – cyklus skončí pri konci súboru alebo pri chybnom riadku,
* `pocetStat < MAX_STAT` – nepretečie pole.

### `uloz_statistiky` (r. 532)
`fopen(..., "w")` súbor **prepíše celý** a zapíše všetkých `pocetStat` záznamov. Jednoduchšie ako upravovať jeden riadok; pri 100 záznamoch je to zanedbateľné.

### `najdi_hraca` (r. 548)
Lineárne prehľadá pole podľa `strcmp` a vráti index. Ak tam hráč nie je, **pridá nový záznam** (`strcpy`, nuly) a vráti jeho index. Ak je tabuľka plná (`MAX_STAT`), vráti -1. Mená sa porovnávajú citlivo na veľkosť písmen („jakub“ a „Jakub“ sú dvaja rôzni hráči).

### `zapis_vysledok_hry` (r. 568)
Prejde všetkých hráčov hry; počítače preskočí (`continue`). Pre človeka nájde záznam (`index < 0` = tabuľka plná → preskočí), zvýši `hry` a ak je to víťaz (`i == vitaz`), aj `vyhry`. Hneď volá `uloz_statistiky`, takže sa výsledok nestratí ani keď hráč zatvorí okno bez voľby „0) Koniec“.

### `zobraz_statistiky` (r. 588)
* Poradie sa zoradí **bublinkovým radením** priamo v poli `stat` (`<` → od najviac výhier po najmenej; pri rovnosti sa poradie nemení). Bublinkové radenie je pre ≤100 záznamov dosť rýchle a je to najjednoduchší algoritmus, ktorý sa dá čítať.
* Prázdne štatistiky → „Zatial nikto nehral.“
* Vypíše sa najviac 10 záznamov (`pocet = pocetStat`, ak je viac ako 10, tak 10); formáty `%-4d`, `%-20s`, `%-8d` zarovnávajú stĺpce doľava.

Pole sa pri zobrazení zoradí aj v pamäti, takže ďalšie uloženie zapíše už zoradený súbor – to nevadí, súbor žiadne konkrétne poradie nepotrebuje.

---

## 9. `main` (r. 621)

1. `srand((unsigned int)time(NULL))` – **raz** pri štarte (nie pred každou hrou), aby sa generátor náhodných čísel nastavil podľa času. Volať `srand` opakovane v krátkom čase by dalo rovnakú postupnosť.
2. `nacitaj_statistiky()` – načítanie z minulých spustení.
3. `do { menu } while (volba != 0)` – menu sa vždy zobrazí aspoň raz; po skončení hry sa program vráti späť do menu. Voľba 1 → `hra(1)`, 2 → `hra(0)`, 3 → `zobraz_statistiky()`.
4. Po ukončení `uloz_statistiky()` (poistka, hoci sa ukladá už po každej hre) a rozlúčka.

---

## 10. Poznámky a obmedzenia

* **Globálne premenné:** funkcie sú závislé od stavu; na úkor „čistoty“ je kód kratší. Preto `hra` na začiatku nuluje všetko, čo mohla ovplyvniť predošlá hra.
* **Názov `stat`:** pole štatistík sa volá `stat`, čo je aj názov funkcie/štruktúry z `sys/stat.h`. Kód ju nezahŕňa, takže to funguje, ale ak by sa tá hlavička niekedy pridala, bolo by treba pole premenovať.
* **Texty bez diakritiky:** konzola Windows používa pri štandardnom nastavení inú znakovú sadu než zdrojový súbor (UTF-8), takže by sa mäkčene a dĺžne zobrazili zle.
* **Bonus** (žolíkové karty) nie je implementovaný.
* **Zjednodušenia:** začiatočná karta nemá efekt; vytiahnutá karta sa v tom istom ťahu nehrá; počítač hrá náhodne bez stratégie (ako žiada zadanie).
