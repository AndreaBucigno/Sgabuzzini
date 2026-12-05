
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include "gamelib.h"


static int numero_giocatori = 0;
static struct Giocatore *giocatori[4] = {NULL};
static enum Difficolta difficolta;
static struct Livello *livelloIniziale =NULL;
static int gioco_impostato = 0; //0 se il gioco non è stato impostato, 1 se il gioco è stato impostato


static void libera_giocatori(void);
static int numero_casuale(int min, int max);
static int tira_dado(int facce);
static int evento(int percentuale);
static int limita(int valore, int min, int max);
static int leggi_intero(const char *messaggio, int min, int max);


void imposta_gioco(void) {

    libera_giocatori();

    printf("---------- IMPOSTAZIONI GIOCO ----------\n");

    /* NUMERO GIOCATORI */
    numero_giocatori = leggi_intero(
        "Inserisci il numero dei giocatori (1-4): ", 1, 4
    );

    if (numero_giocatori == -1) {
        printf("Lettura interrotta.\n");
        return;
    }

    printf("Numero di giocatori selezionato: %d\n", numero_giocatori);

    /* ALLOCAZIONE GIOCATORI */
    for (int i = 0; i < numero_giocatori; i++) {

        giocatori[i] = malloc(sizeof(*giocatori[i]));

        if (giocatori[i] == NULL) {
            printf("Errore nell'allocazione di memoria.\n");
            libera_giocatori();
            return;
        }
    }

    printf("Allocazione dei giocatori completata.\n");

    int viandante_scelto = 0;

    for (int i = 0; i < numero_giocatori; i++) {

        /* NOME */
        printf("\nInserisci il nome del giocatore numero %d: ", i + 1);

        if (fgets(giocatori[i]->nome, sizeof(giocatori[i]->nome), stdin) == NULL) {
            printf("Errore nella lettura del nome.\n");
            libera_giocatori();
            return;
        }

        giocatori[i]->nome[strcspn(giocatori[i]->nome, "\n")] = '\0';

        /* STATISTICHE INIZIALI */
        giocatori[i]->resistenza = tira_dado(20);
        giocatori[i]->fortuna = tira_dado(20);

        printf("\nStatistiche di %s:\n", giocatori[i]->nome);
        printf("Resistenza: %d\n", giocatori[i]->resistenza);
        printf("Fortuna: %d\n", giocatori[i]->fortuna);

        /* SCELTA SPECIALIZZAZIONE */
        printf("\nScegli la tua specializzazione:\n");
        printf("1. Mantieni i valori\n");
        printf("2. +3 resistenza, -3 fortuna\n");
        printf("3. -3 resistenza, +3 fortuna\n");

        if (!viandante_scelto) {
            printf("4. Viandante (+4 resistenza, -7 fortuna)\n");
        }

        int scelta = leggi_intero(
            "Scelta: ", 1, viandante_scelto ? 3 : 4
        );

        if (scelta == -1) {
            printf("Lettura interrotta.\n");
            libera_giocatori();
            return;
        }

        switch (scelta) {
            case 1:
                break;

            case 2:
                giocatori[i]->resistenza += 3;
                giocatori[i]->fortuna -= 3;
                break;

            case 3:
                giocatori[i]->resistenza -= 3;
                giocatori[i]->fortuna += 3;
                break;

            case 4:
                giocatori[i]->resistenza += 4;
                giocatori[i]->fortuna -= 7;
                snprintf(giocatori[i]->nome,
                         sizeof(giocatori[i]->nome), "Viandante");
                viandante_scelto = 1;
                break;
        }

        /* LIMITAZIONE STATISTICHE */
        giocatori[i]->resistenza = limita(giocatori[i]->resistenza, 1, 20);
        giocatori[i]->fortuna = limita(giocatori[i]->fortuna, 1, 20);

        /* INIZIALIZZAZIONE ALTRI CAMPI */
        giocatori[i]->sanita_mentale = 100;
        giocatori[i]->livello = NULL;
        giocatori[i]->riga = 0;
        giocatori[i]->colonna = 0;
        giocatori[i]->turni_torcia = 0;

        for (int j = 0; j < 3; j++) {
            giocatori[i]->zaino[j] = nessun_oggetto;
            giocatori[i]->frammenti[j] = NULL;
        }

    }

    printf("\nGiocatore %d configurato!\n", i + 1);
        printf("Nome: %s\n", giocatori[i]->nome);
        printf("Resistenza: %d\n", giocatori[i]->resistenza);
        printf("Fortuna: %d\n", giocatori[i]->fortuna);

        difficolta = leggi_intero("\nInserisci la difficolta (1[Visitatore]-2[Smarrito]-3[Incubo]): ", 1, 3);
        if(difficolta == -1){
            printf("Lettura interrotta.\n");
            libera_giocatori();
            return;
        }
        difficolta = (enum Difficolta)(difficolta - 1); // Converti in enum Difficolta
        printf("Difficolta selezionata: %d\n", difficolta+1);
}


void gioca(void) {

}


void termina_gioco(void) {

}


void crediti(void) {

}


/* LEGGE UN INTERO E VERIFICA CHE SIA NELL'INTERVALLO INDICATO
funzione di supporto per cosi che non debba riscrivere sempre lo stesso pezzo di codice */
static int leggi_intero(const char *messaggio, int min, int max) {

    char input[100];
    char *fine;
    long valore;

    while (1) {

        printf("%s", messaggio);

        if (fgets(input, sizeof(input), stdin) == NULL) {
            return -1;
        }

        /* CONTROLLA SE LA RIGA È TROPPO LUNGA */
        if (strchr(input, '\n') == NULL && !feof(stdin)) {

            int carattere;

            while ((carattere = getchar()) != '\n' && carattere != EOF) {
                /* Svuota il resto della riga. */
            }

            printf("Input troppo lungo.\n");
            continue;
        }

        errno = 0;
        valore = strtol(input, &fine, 10);

        /* IGNORA GLI SPAZI DOPO IL NUMERO */
        while (isspace((unsigned char)*fine)) {
            fine++;
        }

        if (fine == input || *fine != '\0' ||
            errno == ERANGE || valore < min || valore > max) {

            printf("Inserimento non valido. Inserisci un numero tra %d e %d.\n",
                   min, max);
            continue;
        }

        return (int)valore;
    }
}


/* GENERA UN NUMERO CASUALE TRA MIN E MAX */
static int numero_casuale(int min, int max) {

    if (min > max) {
        return -1;
    }

    return rand() % (max - min + 1) + min;
}


/* SIMULA IL LANCIO DI UN DADO */
static int tira_dado(int facce) {

    if (facce <= 0) {
        return -1;
    }

    return numero_casuale(1, facce);
}


/* GENERA UN EVENTO CON UNA DETERMINATA PROBABILITA */
static int evento(int percentuale) {

    if (percentuale < 0 || percentuale > 100) {
        return -1;
    }

    return numero_casuale(1, 100) <= percentuale ? 1 : 0;
}


/* LIMITA UN VALORE ALL'INTERVALLO [MIN, MAX] */
static int limita(int valore, int min, int max) {

    if (valore < min) {
        return min;
    } else if (valore > max) {
        return max;
    } else {
        return valore;
    }
}


/* LIBERA LA MEMORIA DEI GIOCATORI */
static void libera_giocatori(void) {

    for (int i = 0; i < 4; i++) {
        free(giocatori[i]);
        giocatori[i] = NULL;
    }

    numero_giocatori = 0;
}
