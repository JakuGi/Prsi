#pragma once

#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// kvoli pauze (Sleep / sleep)
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

#define POCET_FARIEB  4
#define POCET_HODNOT  8
#define POCET_KARIET  32
#define MAX_HRACOV    5
#define DLZKA_MENA    30
#define MAX_STAT      100
#define SUBOR_STAT    "statistiky.txt"
#define SUBOR_BALICEK "balicek.txt"

// cisla specialnych kariet
#define SEDEM   0
#define HORNIK  5
#define ESO     7

struct Karta {
    int farba;
    int hodnota;
};

struct Statistika {
    char meno[DLZKA_MENA];
    int vyhry;
    int hry;
};

void vymaz_obrazovku(void);
void pockaj_enter(void);
void pockaj_sekundu(void);
int  nacitaj_cislo(const char *vyzva, int min, int max);
void nacitaj_text(const char *vyzva, char *kam, int velkost);

void nazov_karty(Karta k, char *vystup);
int  najdi_index(const char *pole[], int pocet, const char *text);
int  nacitaj_balicek(void);
void zamiesaj_balicek(void);
int  vezmi_kartu(int hrac);
int  moze_zahrat(Karta k);

void zobraz_stol(int hrac);
int  vyber_farby_clovek(void);
void zahraj_kartu(int hrac, int index);
void trest(int hrac);
void tah_clovek(int hrac);
void tah_pocitac(int hrac);
void hra(int jedenHrac);

void nacitaj_statistiky(void);
void uloz_statistiky(void);
int  najdi_hraca(const char *meno);
void zobraz_statistiky(void);
void zapis_vysledok_hry(int vitaz);
