
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include "gamelib.h"

struct Parametri_di_difficolta{
    int probabilita_pilastro_muro;
    int probabilita_entita;
    int probabilita_sorridente;
    int probabilita_segugio;
    int probabilita_festaiolo;
    int probabilita_oggetto;
    int ronzio_min;
    int ronzio_max;
    int sanita_latte;
};

static int numero_giocatori = 0;
static struct Giocatore *giocatori[4] = {NULL};
static enum Difficolta difficolta;
static struct Livello *primo_Livello =NULL;
static int gioco_impostato = 0; //0 se il gioco non è stato impostato, 1 se il gioco è stato impostato

static const struct Parametri_di_difficolta parametri[3] = {
    {30, 10, 50, 30, 20, 30, 0, 1, 40},     /* Visitatore */
    {60, 20, 40, 35, 25, 20, 1, 1, 30},    /* Smarrito */
    {90, 30, 30, 40, 30, 10, 1, 2, 20}    /* Incubo */
};

static const int probabilita_oggetti[4] = {
    40, //latte_di_mandorla
    25,//torcia
    15,//walkie_talkie
    20//mappa_stropicciata
};


static void libera_giocatori(void);
static void libera_lista(struct Livello **testa);
static int numero_casuale(int min, int max);
static int tira_dado(int facce);
static int evento(int percentuale);
static int limita(int valore, int min, int max);
static int leggi_intero(const char *messaggio, int min, int max);
static int genera_muri(struct Livello *livello, enum Difficolta difficolta);
static struct Cella *trova_cella_libera(struct Livello *livello, int primo_livello);
static int genera_mappa(struct Livello **testa, enum Difficolta difficolta, int primo_livello);


void imposta_gioco(void) {

    libera_giocatori();
    libera_lista(&primo_Livello);
    gioco_impostato = 0;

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

    /* CONFIGURAZIONE GIOCATORI */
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

        /* RIEPILOGO GIOCATORE */
        printf("\nGiocatore %d configurato!\n", i + 1);
        printf("Nome: %s\n", giocatori[i]->nome);
        printf("Resistenza: %d\n", giocatori[i]->resistenza);
        printf("Fortuna: %d\n", giocatori[i]->fortuna);
    }

    /* SCELTA DIFFICOLTA */
    int scelta_difficolta = leggi_intero(
        "\nInserisci la difficolta (1[Visitatore]-2[Smarrito]-3[Incubo]): ",
        1, 3
    );

    if (scelta_difficolta == -1) {
        printf("Lettura interrotta.\n");
        libera_giocatori();
        return;
    }

    difficolta = (enum Difficolta)(scelta_difficolta - 1);

    printf("Difficolta selezionata: %d\n", scelta_difficolta);

    gioco_impostato = 1;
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

//Creazione funzione crea_livello
static struct Livello *crea_livello(enum Tipo_livello tipo){
    struct Livello *nuovo_livello =malloc(sizeof(*nuovo_livello));
    if(nuovo_livello == NULL){
        printf("Errore nell'allocazione di memoria per il nuovo livello.\n");
        return NULL;
    }
    nuovo_livello->tipo = tipo;
    nuovo_livello->sopra = NULL;
    nuovo_livello->sotto = NULL;
    
    for(int i = 0 ; i<RIGHE; i++){
        for(int j = 0; j<COLONNE; j++){
            nuovo_livello->griglia[i][j].tipo = corridoio;
            nuovo_livello->griglia[i][j].entita = nessuna_entita;
            nuovo_livello->griglia[i][j].oggetto = nessun_oggetto;
        }
    }
    return nuovo_livello;
}



static int inserisci_livello(struct Livello **testa,
                             struct Livello *nuovo_livello,
                             int posizione) {

    // Controllo che i parametri ricevuti siano validi
    if (testa == NULL || nuovo_livello == NULL || posizione < 0) {
        printf("Errore: parametri non validi.\n");
        return 0;
    }

    // CASO 1: la lista è vuota
    if (*testa == NULL) {
        // In una lista vuota è possibile inserire solo in posizione 0
        if (posizione != 0) {
            return 0;
        }
        // Il nuovo livello diventa la testa della lista
        *testa = nuovo_livello;
        return 1;
    }

    // CASO 2: inserimento in testa (posizione 0)
    if (posizione == 0) {
        nuovo_livello->sotto = *testa;
        (*testa)->sopra = nuovo_livello;
        *testa = nuovo_livello;

        return 1;
    }

    // CASO 3: inserimento in mezzo oppure in coda

    // Creo un puntatore temporaneo che parte dalla testa
    // senza modificare il puntatore originale della lista
    struct Livello *precedente = *testa;

    for (int i = 0; i < posizione - 1; i++) {

        // Se non esiste un nodo successivo, la posizione non è valida
        if (precedente->sotto == NULL) {
            return 0;
        }
        precedente = precedente->sotto;
    }

    struct Livello *successivo = precedente->sotto;
    nuovo_livello->sopra = precedente;
    nuovo_livello->sotto = successivo;
    precedente->sotto = nuovo_livello;

    /* Se esiste un nodo successivo, aggiorno anche il suo collegamento
     all'indietro*/
    if (successivo != NULL) {
        successivo->sopra = nuovo_livello;
    }
    return 1;
}


static int elimina_livello(struct Livello **testa, int posizione) {
    if (testa == NULL || *testa == NULL || posizione < 0) {
        return 0;
    }

    // 1. Raggiungimento del nodo da eliminare
    struct Livello *corrente = *testa;

    for (int i = 0; i < posizione; i++) {
        if (corrente->sotto == NULL) {
            return 0;
        }
        corrente = corrente->sotto;
    }

    // 2 . Caso: eliminazione della testa
    if (corrente->sopra == NULL) {
        *testa = corrente->sotto;

        if (*testa != NULL) {
            (*testa)->sopra = NULL;
        }
    }
    // 3. Caso: eliminazione in mezzo o in coda
    else {
        // se corrente->sotto è NULL, allora corrente->sopra->sotto diventa NULL, quindi l'ultimo nodo della lista
        corrente->sopra->sotto = corrente->sotto; 

        if (corrente->sotto != NULL) {
            // es se qui avevo tre nodi A->B->C e voglio eliminare B, allora A->sotto = C e C->sopra = A
            corrente->sotto->sopra = corrente->sopra; 
        }
    }
    free(corrente);

    return 1;
}


static void libera_lista(struct Livello **testa){
    if(testa == NULL || *testa == NULL) {
        return;
    }
    struct Livello *corrente = *testa;
    while(corrente != NULL){
        struct Livello *successivo = corrente->sotto;
        free(corrente);
        corrente = successivo;
    }
    *testa = NULL;
}

static int conta_livelli(struct Livello *testa) {
    int count = 0;
    struct Livello *corrente = testa;

    while (corrente != NULL) {
        count++;
        corrente = corrente->sotto;
    }

    return count;
}

static int genera_muri(struct Livello *livello, enum Difficolta difficolta){
    //verifico che il livello non sia null e che la difficolta sia valida quindi un int compreso tra 0 e 2
    if(livello == NULL || difficolta < visitatore || difficolta > incubo){
        return 0;
    }

    for(int i = 0; i < RIGHE; i++){
        for(int j = 0; j < COLONNE; j++){

            if((i % 2) != 0 && (j % 2) != 0){

                int risultato = evento(parametri[difficolta].probabilita_pilastro_muro);

                if(risultato == -1){
                    return 0;
                }

                if(risultato == 1){
                    livello->griglia[i][j].tipo = muro;
                }
            }
        }
    }

    return 1;
}

static struct Cella *trova_cella_libera(struct Livello *livello, int primo_livello){
    if(livello == NULL){
        return NULL;
    }

    int celle_libere = 0;

    /* Prima scansione: conto le celle disponibili */
    for(int i = 0; i < RIGHE; i++){
        for(int j = 0; j < COLONNE; j++){

            if(primo_livello && i == 0 && j == 0){
                continue;
            }

            if(livello->griglia[i][j].tipo == corridoio &&
               livello->griglia[i][j].entita == nessuna_entita &&
               livello->griglia[i][j].oggetto == nessun_oggetto){
                celle_libere++;
            }
        }
    }

    if(celle_libere == 0){
        return NULL;
    }

    /* Scelgo casualmente una cella tra quelle disponibili */
    int scelta = numero_casuale(0, celle_libere - 1);

    for(int i = 0; i < RIGHE; i++){
        for(int j = 0; j < COLONNE; j++){

            if(primo_livello && i == 0 && j == 0){
                continue;
            }

            if(livello->griglia[i][j].tipo == corridoio &&
               livello->griglia[i][j].entita == nessuna_entita &&
               livello->griglia[i][j].oggetto == nessun_oggetto){

                if(scelta == 0){
                    return &livello->griglia[i][j];
                }

                scelta--;
            }
        }
    }

    return NULL;
}


static int genera_mappa(struct Livello **testa, enum Difficolta difficolta, int primo_livello){
    if(testa == NULL || difficolta < visitatore || difficolta > incubo){
        return -1;
    }

    libera_lista(&testa);
    
    for(int i = 0;i<=6; i++){
        struct livello *nuovo_livello = crea_livello(i);
        if(nuovo_livello == NULL){
            
            libera_lista(testa);
            return -1;  
        }
        inserisci_livello(testa, nuovo_livello, i);

    }
    
struct Livello *corrente = *testa;

while(corrente != NULL){

    if(!genera_muri(corrente, difficolta)){
        libera_lista(testa);
        return -1;
    }

    corrente = corrente->sotto;
}
}