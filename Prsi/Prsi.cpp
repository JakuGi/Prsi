#include "Prsi.h"

#ifdef _WIN32
#define CISTIACI_PRIKAZ "cls"
#else
#define CISTIACI_PRIKAZ "clear"
#endif

const char *NAZVY_FARIEB[POCET_FARIEB] = { "Srdce", "Zelene", "Gule", "Zalud" };
const char *NAZVY_HODNOT[POCET_HODNOT] = { "7", "8", "9", "10", "Dolnik", "Hornik", "Kral", "Eso" };

Karta balicek[POCET_KARIET];
int   pocetBalicek;

Karta odhodene[POCET_KARIET];
int   pocetOdhodenych;

Karta ruka[MAX_HRACOV][POCET_KARIET];
int   pocetVRuke[MAX_HRACOV];

char  mena[MAX_HRACOV][DLZKA_MENA];
int   jePocitac[MAX_HRACOV];
int   pocetHracov;

int   dobera;       // kolko kariet visi kvoli sedmam
int   eso;          // 1 = dalsi hrac stoji
int   aktFarba;

Statistika stat[MAX_STAT];
int pocetStat = 0;


void vymaz_obrazovku(void)
{
    system(CISTIACI_PRIKAZ);
}

void pockaj_enter(void)
{
    char riadok[100];
    printf("\nStlac Enter...");
    if (fgets(riadok, sizeof(riadok), stdin) == NULL) {
        uloz_statistiky();
        exit(0);
    }
}

// pauza 1 sekunda, aby hrac stihol precitat tah pocitaca
void pockaj_sekundu(void)
{
    fflush(stdout);
#ifdef _WIN32
    Sleep(1000);
#else
    sleep(1);
#endif
}

int nacitaj_cislo(const char *vyzva, int min, int max)
{
    char riadok[100];
    int cislo;

    while (1) {
        printf("%s", vyzva);
        if (fgets(riadok, sizeof(riadok), stdin) == NULL) {
            uloz_statistiky();
            exit(0);
        }
        if (sscanf(riadok, "%d", &cislo) == 1 && cislo >= min && cislo <= max) {
            return cislo;
        }
        printf("Zly vstup, zadaj cislo od %d do %d.\n", min, max);
    }
}

void nacitaj_text(const char *vyzva, char *kam, int velkost)
{
    char riadok[100];
    int i;

    while (1) {
        printf("%s", vyzva);
        if (fgets(riadok, sizeof(riadok), stdin) == NULL) {
            uloz_statistiky();
            exit(0);
        }
        riadok[strcspn(riadok, "\r\n")] = '\0';
        // medzery nahradime podciarkovnikom
        for (i = 0; riadok[i] != '\0'; i++) {
            if (riadok[i] == ' ') {
                riadok[i] = '_';
            }
        }
        if (strlen(riadok) > 0 && (int)strlen(riadok) < velkost) {
            strcpy(kam, riadok);
            return;
        }
        printf("Meno nesmie byt prazdne ani dlhsie ako %d znakov.\n", velkost - 1);
    }
}


void nazov_karty(Karta k, char *vystup)
{
    sprintf(vystup, "%s %s", NAZVY_FARIEB[k.farba], NAZVY_HODNOT[k.hodnota]);
}

// vrati index textu v poli nazvov, alebo -1 ked tam nie je
int najdi_index(const char *pole[], int pocet, const char *text)
{
    int i;

    for (i = 0; i < pocet; i++) {
        if (strcmp(pole[i], text) == 0) {
            return i;
        }
    }
    return -1;
}

// nacita balicek zo suboru, vrati 1 ked je vsetko v poriadku
int nacitaj_balicek(void)
{
    FILE *subor = fopen(SUBOR_BALICEK, "r");
    char textFarba[20];
    char textHodnota[20];
    int pouzita[POCET_FARIEB][POCET_HODNOT] = { 0 };
    int farba, hodnota;

    pocetBalicek = 0;
    if (subor == NULL) {
        printf("Nepodarilo sa otvorit subor %s!\n", SUBOR_BALICEK);
        return 0;
    }

    while (pocetBalicek < POCET_KARIET &&
           fscanf(subor, "%19s %19s", textFarba, textHodnota) == 2) {
        farba = najdi_index(NAZVY_FARIEB, POCET_FARIEB, textFarba);
        hodnota = najdi_index(NAZVY_HODNOT, POCET_HODNOT, textHodnota);

        if (farba < 0 || hodnota < 0) {
            printf("Zla karta v subore %s: %s %s\n", SUBOR_BALICEK, textFarba, textHodnota);
            fclose(subor);
            return 0;
        }
        if (pouzita[farba][hodnota]) {
            printf("Karta sa v subore opakuje: %s %s\n", textFarba, textHodnota);
            fclose(subor);
            return 0;
        }
        pouzita[farba][hodnota] = 1;

        balicek[pocetBalicek].farba = farba;
        balicek[pocetBalicek].hodnota = hodnota;
        pocetBalicek++;
    }

    // v subore nesmie byt viac kariet nez 32
    if (pocetBalicek == POCET_KARIET && fscanf(subor, "%19s %19s", textFarba, textHodnota) == 2) {
        printf("V subore %s je viac ako %d kariet.\n", SUBOR_BALICEK, POCET_KARIET);
        fclose(subor);
        return 0;
    }
    fclose(subor);

    if (pocetBalicek != POCET_KARIET) {
        printf("V subore %s je %d kariet, ma ich byt %d.\n", SUBOR_BALICEK, pocetBalicek, POCET_KARIET);
        return 0;
    }
    return 1;
}

void zamiesaj_balicek(void)
{
    int i, j;
    Karta pomocna;

    for (i = pocetBalicek - 1; i > 0; i--) {
        j = rand() % (i + 1);
        pomocna = balicek[i];
        balicek[i] = balicek[j];
        balicek[j] = pomocna;
    }
}

// vrati 1 ked hrac kartu dostal, 0 ked uz ziadna nie je
int vezmi_kartu(int hrac)
{
    int i;
    Karta vrch;

    // ked sa minul balicek, doplnime ho z odhodenych kariet (bez miesania)
    if (pocetBalicek == 0 && pocetOdhodenych > 1) {
        vrch = odhodene[pocetOdhodenych - 1];
        for (i = 0; i < pocetOdhodenych - 1; i++) {
            balicek[i] = odhodene[pocetOdhodenych - 2 - i];
        }
        pocetBalicek = pocetOdhodenych - 1;
        odhodene[0] = vrch;
        pocetOdhodenych = 1;
        printf("(Balicek sa minul, doplnam ho z odhodenych kariet.)\n");
    }

    if (pocetBalicek == 0) {
        return 0;
    }

    pocetBalicek--;
    ruka[hrac][pocetVRuke[hrac]] = balicek[pocetBalicek];
    pocetVRuke[hrac]++;
    return 1;
}

int moze_zahrat(Karta k)
{
    Karta vrch = odhodene[pocetOdhodenych - 1];

    if (dobera > 0) {
        return k.hodnota == SEDEM;
    }
    if (eso) {
        return k.hodnota == ESO;
    }
    if (k.hodnota == HORNIK) {
        return 1;
    }
    if (k.farba == aktFarba) {
        return 1;
    }
    // na horniku sa hodnota nepocita, iba farba
    if (vrch.hodnota != HORNIK && k.hodnota == vrch.hodnota) {
        return 1;
    }
    return 0;
}


void zobraz_stol(int hrac)
{
    int i;
    char text[50];

    printf("==================== PRSI ====================\n");
    nazov_karty(odhodene[pocetOdhodenych - 1], text);
    printf("Vrchna karta: %s\n", text);
    printf("Hra sa farba: %s\n", NAZVY_FARIEB[aktFarba]);

    if (dobera > 0) {
        printf("POZOR: musis zobrat %d karty, ak nezahras sedmu!\n", dobera);
    }
    if (eso) {
        printf("POZOR: stojis, ak nezahras eso!\n");
    }

    printf("Kariet v balicku: %d\n", pocetBalicek);
    printf("Superi:\n");
    for (i = 0; i < pocetHracov; i++) {
        if (i != hrac) {
            printf("  %s - %d kariet\n", mena[i], pocetVRuke[i]);
        }
    }

    printf("\nTvoje karty (* = da sa zahrat):\n");
    for (i = 0; i < pocetVRuke[hrac]; i++) {
        nazov_karty(ruka[hrac][i], text);
        printf("  %2d) %s", i + 1, text);
        if (moze_zahrat(ruka[hrac][i])) {
            printf(" *");
        }
        printf("\n");
    }
    printf("\n");
}

int vyber_farby_clovek(void)
{
    int i;
    printf("Zahral si hornika, vyber farbu:\n");
    for (i = 0; i < POCET_FARIEB; i++) {
        printf("  %d) %s\n", i + 1, NAZVY_FARIEB[i]);
    }
    return nacitaj_cislo("Farba: ", 1, POCET_FARIEB) - 1;
}

void zahraj_kartu(int hrac, int index)
{
    Karta k = ruka[hrac][index];
    char text[50];
    int i;

    // vyhodime kartu z ruky
    for (i = index; i < pocetVRuke[hrac] - 1; i++) {
        ruka[hrac][i] = ruka[hrac][i + 1];
    }
    pocetVRuke[hrac]--;

    odhodene[pocetOdhodenych] = k;
    pocetOdhodenych++;

    nazov_karty(k, text);
    printf("%s zahral: %s\n", mena[hrac], text);

    aktFarba = k.farba;

    if (k.hodnota == SEDEM) {
        dobera = dobera + 2;
        printf("  -> dalsi hrac berie %d karty (alebo da sedmu).\n", dobera);
    }
    else if (k.hodnota == ESO) {
        eso = 1;
        printf("  -> dalsi hrac stoji (alebo da eso).\n");
    }
    else if (k.hodnota == HORNIK) {
        if (jePocitac[hrac]) {
            aktFarba = rand() % POCET_FARIEB;
        }
        else {
            aktFarba = vyber_farby_clovek();
        }
        printf("  -> menim farbu na: %s\n", NAZVY_FARIEB[aktFarba]);
    }
}

// hrac nema co zahrat
void trest(int hrac)
{
    int i;
    int pocet;
    char text[50];

    if (dobera > 0) {
        printf("%s nema sedmu a berie %d karty.\n", mena[hrac], dobera);
        pocet = dobera;
        dobera = 0;
    }
    else if (eso) {
        printf("%s nema eso a stoji.\n", mena[hrac]);
        eso = 0;
        pocet = 0;
    }
    else {
        printf("%s nema co zahrat a berie jednu kartu.\n", mena[hrac]);
        pocet = 1;
    }

    for (i = 0; i < pocet; i++) {
        if (vezmi_kartu(hrac)) {
            if (!jePocitac[hrac]) {
                nazov_karty(ruka[hrac][pocetVRuke[hrac] - 1], text);
                printf("  dobral si: %s\n", text);
            }
        }
        else {
            printf("  uz nie su ziadne karty na dobratie.\n");
        }
    }
}

void tah_clovek(int hrac)
{
    int i;
    int mozne = 0;
    int cislo;

    zobraz_stol(hrac);

    for (i = 0; i < pocetVRuke[hrac]; i++) {
        if (moze_zahrat(ruka[hrac][i])) {
            mozne++;
        }
    }

    if (mozne == 0) {
        trest(hrac);
        return;
    }

    while (1) {
        cislo = nacitaj_cislo("Cislo karty, ktoru zahras: ", 1, pocetVRuke[hrac]);
        if (moze_zahrat(ruka[hrac][cislo - 1])) {
            break;
        }
        printf("Tuto kartu teraz zahrat nejde!\n");
    }
    zahraj_kartu(hrac, cislo - 1);
}

// pocitac zahra nahodnu kartu z tych, ktore moze
void tah_pocitac(int hrac)
{
    int mozne[POCET_KARIET];
    int pocetMoznych = 0;
    int i;
    int vyber;

    for (i = 0; i < pocetVRuke[hrac]; i++) {
        if (moze_zahrat(ruka[hrac][i])) {
            mozne[pocetMoznych] = i;
            pocetMoznych++;
        }
    }

    if (pocetMoznych == 0) {
        trest(hrac);
        return;
    }

    vyber = mozne[rand() % pocetMoznych];
    zahraj_kartu(hrac, vyber);
    printf("  (%s ma este %d kariet)\n", mena[hrac], pocetVRuke[hrac]);
}

// jedenHrac = 1 je single-player, 0 je multi-player
void hra(int jedenHrac)
{
    int i, j;
    int naRade;
    int vitaz = -1;
    char text[100];

    // balicek sa nacita zo suboru, ked sa nepodari, hra sa nezacne
    if (!nacitaj_balicek()) {
        return;
    }

    // hraci
    if (jedenHrac) {
        nacitaj_text("Zadaj svoju prezyvku: ", mena[0], DLZKA_MENA);
        jePocitac[0] = 0;
        i = nacitaj_cislo("Pocet superov (1-4): ", 1, 4);
        pocetHracov = i + 1;
        for (j = 1; j < pocetHracov; j++) {
            sprintf(mena[j], "Pocitac_%d", j);
            jePocitac[j] = 1;
        }
    }
    else {
        pocetHracov = nacitaj_cislo("Pocet hracov (2-5): ", 2, 5);
        for (j = 0; j < pocetHracov; j++) {
            sprintf(text, "Prezyvka hraca %d: ", j + 1);
            nacitaj_text(text, mena[j], DLZKA_MENA);
            jePocitac[j] = 0;
        }
    }

    // miesanie a rozdanie
    zamiesaj_balicek();
    pocetOdhodenych = 0;
    for (j = 0; j < pocetHracov; j++) {
        pocetVRuke[j] = 0;
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < pocetHracov; j++) {
            vezmi_kartu(j);
        }
    }

    // prva karta na stol
    pocetBalicek--;
    odhodene[0] = balicek[pocetBalicek];
    pocetOdhodenych = 1;
    aktFarba = odhodene[0].farba;
    dobera = 0;
    eso = 0;

    // hlavny cyklus hry
    naRade = 0;
    while (vitaz < 0) {

        if (jePocitac[naRade]) {
            printf("\n--- Tah: %s ---\n", mena[naRade]);
            tah_pocitac(naRade);
            pockaj_sekundu();
        }
        else {
            if (!jedenHrac) {
                // obrazovka iba s menom, aby ostatni nevideli karty
                vymaz_obrazovku();
                printf("\n\n      Na rade je: %s\n\n", mena[naRade]);
                printf("      (ostatni hraci sa nemaju pozerat na obrazovku)\n");
                pockaj_enter();
                vymaz_obrazovku();
            }
            else {
                printf("\n--- Tvoj tah, %s ---\n", mena[naRade]);
            }
            tah_clovek(naRade);

            if (!jedenHrac) {
                pockaj_enter();
            }
        }

        if (pocetVRuke[naRade] == 0) {
            vitaz = naRade;
        }
        else {
            naRade = (naRade + 1) % pocetHracov;
        }
    }

    if (!jedenHrac) {
        vymaz_obrazovku();
    }
    printf("\n*****************************************\n");
    printf("   VYHRAL: %s\n", mena[vitaz]);
    printf("*****************************************\n");

    zapis_vysledok_hry(vitaz);
}


void nacitaj_statistiky(void)
{
    FILE *subor = fopen(SUBOR_STAT, "r");

    pocetStat = 0;
    if (subor == NULL) {
        return;
    }
    while (pocetStat < MAX_STAT &&
           fscanf(subor, "%29s %d %d",
                  stat[pocetStat].meno,
                  &stat[pocetStat].vyhry,
                  &stat[pocetStat].hry) == 3) {
        pocetStat++;
    }
    fclose(subor);
}

void uloz_statistiky(void)
{
    int i;
    FILE *subor = fopen(SUBOR_STAT, "w");

    if (subor == NULL) {
        printf("Nepodarilo sa ulozit statistiky!\n");
        return;
    }
    for (i = 0; i < pocetStat; i++) {
        fprintf(subor, "%s %d %d\n", stat[i].meno, stat[i].vyhry, stat[i].hry);
    }
    fclose(subor);
}

// vrati index hraca, ked tam nie je, tak ho prida
int najdi_hraca(const char *meno)
{
    int i;

    for (i = 0; i < pocetStat; i++) {
        if (strcmp(stat[i].meno, meno) == 0) {
            return i;
        }
    }
    if (pocetStat >= MAX_STAT) {
        return -1;
    }
    strcpy(stat[pocetStat].meno, meno);
    stat[pocetStat].vyhry = 0;
    stat[pocetStat].hry = 0;
    pocetStat++;
    return pocetStat - 1;
}

// pocitace sa do statistik nezapisuju
void zapis_vysledok_hry(int vitaz)
{
    int i, index;

    for (i = 0; i < pocetHracov; i++) {
        if (jePocitac[i]) {
            continue;
        }
        index = najdi_hraca(mena[i]);
        if (index < 0) {
            continue;
        }
        stat[index].hry++;
        if (i == vitaz) {
            stat[index].vyhry++;
        }
    }
    uloz_statistiky();
}

void zobraz_statistiky(void)
{
    int i, j;
    int pocet;
    Statistika pomocna;

    // zoradenie podla poctu vyhier
    for (i = 0; i < pocetStat - 1; i++) {
        for (j = 0; j < pocetStat - 1 - i; j++) {
            if (stat[j].vyhry < stat[j + 1].vyhry) {
                pomocna = stat[j];
                stat[j] = stat[j + 1];
                stat[j + 1] = pomocna;
            }
        }
    }

    printf("\n========== TOP 10 HRACOV ==========\n");
    if (pocetStat == 0) {
        printf("Zatial nikto nehral.\n");
        return;
    }
    printf("%-4s %-20s %-8s %s\n", "#", "Meno", "Vyhry", "Odohrane hry");
    pocet = pocetStat;
    if (pocet > 10) {
        pocet = 10;
    }
    for (i = 0; i < pocet; i++) {
        printf("%-4d %-20s %-8d %d\n", i + 1, stat[i].meno, stat[i].vyhry, stat[i].hry);
    }
}


int main(void)
{
    int volba;

    srand((unsigned int)time(NULL));
    nacitaj_statistiky();

    do {
        printf("\n========== PRSI ==========\n");
        printf("1) Hra proti pocitacu (single-player)\n");
        printf("2) Hra viacerych hracov (multi-player)\n");
        printf("3) Statistiky\n");
        printf("0) Koniec\n");
        volba = nacitaj_cislo("Volba: ", 0, 3);

        if (volba == 1) {
            hra(1);
        }
        else if (volba == 2) {
            hra(0);
        }
        else if (volba == 3) {
            zobraz_statistiky();
        }
    } while (volba != 0);

    uloz_statistiky();
    printf("Dovidenia!\n");
    return 0;
}
