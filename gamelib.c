#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include "gamelib.h"

#define NUMERO_LIVELLI 6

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

static const char *nomi_livelli[7] = {
    "Atrio giallo",
    "Magazzino",
    "Tubature",
    "Piscine",
    "Parcheggio",
    "Uffici",
    "Fuggi fuggi"
};

static int numero_giocatori = 0;
static struct Giocatore *giocatori[4] = {NULL};
static enum Difficolta difficolta;
static struct Livello *primo_livello = NULL;
static int gioco_impostato = 0; //0 se il gioco non è stato impostato, 1 se il gioco è stato impostato (lo imposta chiudi_mappa())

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


static void svuota_buffer(void);
static void libera_giocatori(void);
static void libera_lista(struct Livello **testa);
static int numero_casuale(int min, int max);
static int tira_dado(int facce);
static int evento(int percentuale);
static int limita(int valore, int min, int max);
static int leggi_intero(const char *messaggio, int min, int max);
static int genera_muri(struct Livello *livello, enum Difficolta difficolta);
static struct Cella *trova_cella_libera(struct Livello *livello, int escludi_partenza);
static int genera_mappa(struct Livello **testa, enum Difficolta difficolta);
static struct Cella *piazza_cella(struct Livello *livello, enum Tipo_cella tipo, int escludi_partenza);
static enum Tipo_entita genera_entita(enum Difficolta difficolta);
static enum Tipo_oggetto genera_oggetto(void);
static int popola_livello_con_entita_e_oggetti(struct Livello *livello, enum Difficolta difficolta, int e_primo_livello);
static void stampa_mappa(void);
static struct Livello *crea_livello_casuale(enum Difficolta difficolta, int e_primo_livello, int e_ultimo_livello);
static void menu_game_master(void);
static void inserisci_livello(void);
static void cancella_livello(void);
static int rimuovi_cella_tipo(struct Livello *livello, enum Tipo_cella tipo);



void imposta_gioco(void) {

    libera_giocatori();
    libera_lista(&primo_livello);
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

        /* Se non c'e' il '\n' il nome era piu' lungo del buffer:
           scarto i caratteri rimasti, altrimenti finirebbero nella lettura successiva */
        if (strchr(giocatori[i]->nome, '\n') == NULL) {
            svuota_buffer();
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

    //chiamata alla funzione menu_game_master() per permettere al game master di inserire i livelli e le celle speciali
    menu_game_master();

}



void gioca(void) {

    if (!gioco_impostato) {
        printf("Il gioco non e' stato impostato: scegli prima l'opzione 1.\n");
        return;
    }

}


void termina_gioco(void) {

}


void crediti(void) {
    
}


/* SCARTA I CARATTERI RIMASTI NEL BUFFER DI INPUT FINO A FINE RIGA */
static void svuota_buffer(void) {

    int c;

    while ((c = getchar()) != '\n' && c != EOF) {
        /* legge e scarta */
    }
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

            svuota_buffer();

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


/* INSERISCE UN NODO NELLA LISTA IN POSIZIONE [0, n]
(il nome inserisci_livello e' riservato alla funzione del menu del game master) */
static int inserisci_nodo(struct Livello **testa,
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


/* ELIMINA IL NODO IN POSIZIONE [0, n-1]
(il nome cancella_livello e' riservato alla funzione del menu del game master) */
static int elimina_nodo(struct Livello **testa, int posizione) {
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

/* RESTITUISCE UNA CELLA CORRIDOIO LIBERA (senza entita' e senza oggetto) SCELTA A CASO.
Se escludi_partenza e' diverso da 0 la cella (0,0) non viene mai scelta
(serve per il primo livello, dove partono i giocatori) */
static struct Cella *trova_cella_libera(struct Livello *livello, int escludi_partenza){
    if(livello == NULL){
        return NULL;
    }

    int celle_libere = 0;

    /* Prima scansione: conto le celle disponibili */
    for(int i = 0; i < RIGHE; i++){
        for(int j = 0; j < COLONNE; j++){

            if(escludi_partenza && i == 0 && j == 0){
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

            if(escludi_partenza && i == 0 && j == 0){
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


/* CREA NUMERO_LIVELLI LIVELLI (eliminando quelli precedenti).
Restituisce 1 se tutto va bene, 0 in caso di errore */
static int genera_mappa(struct Livello **testa, enum Difficolta difficolta){
    if(testa == NULL || difficolta < visitatore || difficolta > incubo){
        return 0;
    }

    /* Elimino i livelli creati in precedenza */
    libera_lista(testa);

    /* Creo i livelli, ognuno con un tipo casuale */
    for(int i = 0; i < NUMERO_LIVELLI; i++){
        struct Livello *nuovo_livello = crea_livello((enum Tipo_livello)numero_casuale(atrio_giallo, fuggi_fuggi));

        if(nuovo_livello == NULL){
            libera_lista(testa);
            return 0;
        }

        if(!inserisci_nodo(testa, nuovo_livello, i)){
            free(nuovo_livello);
            libera_lista(testa);
            return 0;
        }
    }

    /* Genero i muri su ogni livello */
    struct Livello *corrente = *testa;

    while(corrente != NULL){

        if(!genera_muri(corrente, difficolta)){
            libera_lista(testa);
            return 0;
        }

        corrente = corrente->sotto;
    }

    
        /* Scelgo 3 livelli diversi che avranno un frammento */
    int f1 = numero_casuale(0, NUMERO_LIVELLI - 1);
    int f2;
    int f3;

    do{
        f2 = numero_casuale(0, NUMERO_LIVELLI - 1);
    } while(f2 == f1);

    do{
        f3 = numero_casuale(0, NUMERO_LIVELLI - 1);
    } while(f3 == f1 || f3 == f2);

    /* Piazzo le celle speciali, un livello alla volta */
    corrente = *testa;
    int indice = 0;

    while(corrente != NULL){
        int primo = (corrente == *testa);
        int ultimo = (corrente->sotto == NULL);

        /* varco: tutti i livelli tranne l'ultimo */
        if(!ultimo && piazza_cella(corrente, varco, primo) == NULL){
            libera_lista(testa);
            return 0;
        }

        /* scala: tutti i livelli tranne il primo */
        if(!primo && piazza_cella(corrente, scala, primo) == NULL){
            libera_lista(testa);
            return 0;
        }

        /* frammento: solo nei 3 livelli estratti */
        if((indice == f1 || indice == f2 || indice == f3) &&
           piazza_cella(corrente, frammento, primo) == NULL){
            libera_lista(testa);
            return 0;
        }

        /* uscita con il custode: solo nell'ultimo livello */
        if(ultimo){
            struct Cella *cella_uscita = piazza_cella(corrente, uscita, primo);

            if(cella_uscita == NULL){
                libera_lista(testa);
                return 0;
            }

            cella_uscita->entita = custode;
        }

        corrente = corrente->sotto;
        indice++;
    }

    corrente = *testa;
    while(corrente != NULL){
        if(!popola_livello_con_entita_e_oggetti(corrente, difficolta, corrente == *testa)){
            libera_lista(testa);
            return 0;
        }
        corrente = corrente->sotto;
    }
    return 1;
}


/* TRASFORMA UNA CELLA CORRIDOIO LIBERA, SCELTA A CASO, IN UNA CELLA DI TIPO "tipo".
Restituisce la cella, oppure NULL se non ci sono celle libere */
static struct Cella *piazza_cella(struct Livello *livello, enum Tipo_cella tipo, int escludi_partenza){
    struct Cella *cella = trova_cella_libera(livello, escludi_partenza);

    if(cella != NULL){
        cella->tipo = tipo;
    }

    return cella;
}

static enum Tipo_entita genera_entita(enum Difficolta difficolta){
    //genero un numero casuale tra 1 e 100 e lo confronto con le probabilità definite 
    //per la difficoltà selezionata.
    // In base al risultato, restituisco il tipo di entità corrispondente.
    int casuale = numero_casuale(1, 100);

    if(casuale <= parametri[difficolta].probabilita_sorridente){
        return sorridente;
    } else if(casuale <= parametri[difficolta].probabilita_sorridente + parametri[difficolta].probabilita_segugio){
        return segugio;
    } else {
        return festaiolo;
    }
}

//funzione complementare a genera_entita ma questa volta non serve passare la difficolta perche non c'e differenza di probabilita tra le difficolta
static enum Tipo_oggetto genera_oggetto(void){
    int numero_casuale_oggetto = numero_casuale(1,100);

    if(numero_casuale_oggetto <= probabilita_oggetti[0]){
        return latte_di_mandorla;
    } else if(numero_casuale_oggetto <= probabilita_oggetti[0] + probabilita_oggetti[1]){
        return torcia;
    } else if(numero_casuale_oggetto <= probabilita_oggetti[0] + probabilita_oggetti[1] + probabilita_oggetti[2]){
        return walkie_talkie;
    } else {
        return mappa_stropicciata;
    }
}

static int popola_livello_con_entita_e_oggetti(struct Livello *livello,enum Difficolta difficolta,int e_primo_livello) {
    if (livello == NULL || difficolta < visitatore || difficolta > incubo) {
        return 0;
    }

    for (int riga = 0; riga < RIGHE; riga++) {
        for (int colonna = 0; colonna < COLONNE; colonna++) {
            struct Cella *cella = &livello->griglia[riga][colonna];

            /* Nelle sole celle corridoio */
            if (cella->tipo != corridoio) {
                continue;
            }

            /* La casella iniziale resta libera */
            if (e_primo_livello &&
                riga == 0 &&
                colonna == 0) {
                continue;
            }

            /* Prima estrazione indipendente: entità */
            if (evento(parametri[difficolta].probabilita_entita) == 1) {
                cella->entita = genera_entita(difficolta);
            }

            /* Seconda estrazione indipendente: oggetto */
            if (evento(parametri[difficolta].probabilita_oggetto) == 1) {
                cella->oggetto = genera_oggetto();
            }
        }
    }

    return 1;
}

static char simbolo_cella(const struct Cella *cella){
    if(cella == NULL){
        return '?';
    }

    /* L'entita' ha la precedenza sul tipo di cella */
    if(cella->entita != nessuna_entita){
        switch(cella->entita){
            case sorridente:
                return 'R';
            case segugio:
                return 'G';
            case festaiolo:
                return 'P';
            case custode:
                return 'C';
            default:
                return '?';
        }
    }

    switch(cella->tipo){
        case corridoio:
            return '.';
        case muro:
            return '#';
        case varco:
            return 'V';
        case scala:
            return 'S';
        case frammento:
            return 'F';
        case uscita:
            return 'U';
        default:
            return '?';
    }
}

static int stampa_griglia_livello(const struct Livello *livello){
    if(livello == NULL){
        return 0;
    }

    for(int i = 0; i < RIGHE; i++){
        for(int j = 0; j < COLONNE; j++){
            printf("%c ", simbolo_cella(&livello->griglia[i][j]));
        }
        printf("\n");
    }

    return 1;
}

static void stampa_mappa(void){
    if(primo_livello == NULL){
        printf("La mappa non e' stata generata.\n");
        return;
    }

    struct Livello *corrente = primo_livello;
    int posizione = 0;

    printf("Mappa dei livelli:\n\n");

    while(corrente != NULL){
        printf("Livello %d: %s\n", posizione, nomi_livelli[corrente->tipo]);
        stampa_griglia_livello(corrente);
        printf("\n");
        corrente = corrente->sotto;
        posizione++;
    }

    printf("Legenda: . corridoio, # muro, V varco, S scala, F frammento, U uscita\n");
    printf("Entita': R sorridente, G segugio, P festaiolo, C custode (si trova sopra la cella uscita)\n");
}


static struct Livello *crea_livello_casuale(enum Difficolta difficolta, int e_primo_livello, int e_ultimo_livello){
    if(difficolta < visitatore || difficolta > incubo){
        return NULL;
    }

    struct Livello *nuovo_livello = crea_livello((enum Tipo_livello)numero_casuale(atrio_giallo, fuggi_fuggi));

    if(nuovo_livello == NULL){
        return NULL;
    }

    if(!genera_muri(nuovo_livello, difficolta)){
        free(nuovo_livello);
        return NULL;
    }

    /* Piazzo le celle speciali (se il livello va in testa, la cella (0,0) resta libera) */
    if(!e_ultimo_livello && piazza_cella(nuovo_livello, varco, e_primo_livello) == NULL){
        free(nuovo_livello);
        return NULL;
    }

    if(!e_primo_livello && piazza_cella(nuovo_livello, scala, e_primo_livello) == NULL){
        free(nuovo_livello);
        return NULL;
    }
    

    if(!popola_livello_con_entita_e_oggetti(nuovo_livello, difficolta, e_primo_livello)){
        free(nuovo_livello);
        return NULL;
    }

    return nuovo_livello;
}

static void inserisci_livello(void){
    int n = conta_livelli(primo_livello);
    struct Livello *vecchio_primo = NULL;
    struct Livello *vecchio_ultimo = NULL;

    printf("Posizioni valide: da 0 (diventa il primo livello) a %d (diventa l'ultimo).\n", n);

    int posizione = leggi_intero("In quale posizione vuoi inserire il livello? ", 0, n);

    /* Input terminato (EOF) */
    if(posizione == -1){
        printf("Lettura interrotta.\n");
        return;
    }

    if(posizione == 0){
        vecchio_primo = primo_livello;
    }

    //verifico anche che n>0 senno la pima condizione sarebbe uguale a posizione == 0 se n = 0 
    if(posizione == n && n>0){
        struct Livello *corrente = primo_livello;
        while(corrente->sotto != NULL){
            corrente=corrente->sotto;
        }
        vecchio_ultimo = corrente;
    }

    struct Livello *nuovo_livello = crea_livello_casuale(difficolta,posizione == 0,posizione == n);

    if(nuovo_livello == NULL){
        printf("Errore nella creazione del livello.\n");
        return;
    }

    if(!inserisci_nodo(&primo_livello, nuovo_livello, posizione)){
        free(nuovo_livello);
        printf("Errore nell'inserimento del livello.\n");
        return;
    }

    if(posizione == 0 && vecchio_primo != NULL){
        if(piazza_cella(vecchio_primo, scala, 0) == NULL){
            elimina_nodo(&primo_livello,posizione);
            printf("Errore: impossibile aggiungere la scala al vecchio primo livello.\n");
            return;
        }
    }

    if(posizione == n && vecchio_ultimo !=NULL){
        if(piazza_cella(vecchio_ultimo,varco,0)==NULL){
            elimina_nodo(&primo_livello,posizione);
            printf("Errore: impossibile aggiungere il varco al vecchio ultimo livello.\n");
            return;
        }
    }

    printf("Livello inserito in posizione %d.\n", posizione);
}



static int rimuovi_cella_tipo(struct Livello *livello, enum Tipo_cella tipo){
    if(livello == NULL){
        return 0;
    }

    for(int i = 0; i < RIGHE; i++){
        for(int j = 0; j < COLONNE; j++){
            if(livello->griglia[i][j].tipo == tipo){
                livello->griglia[i][j].tipo = corridoio;
                return 1;
            }
        }
    }

    return 0;
}


static void cancella_livello(void){
    int n = conta_livelli(primo_livello);

    if(n == 0){
        printf("Non ci sono livelli da cancellare.\n");
        return;
    }

    stampa_mappa();
    printf("\nPosizioni valide: da 0 (primo livello) a %d (ultimo livello).\n", n - 1);

    int posizione = leggi_intero("Quale livello vuoi cancellare? ", 0, n - 1);

    /* Input terminato (EOF) */
    if(posizione == -1){
        printf("Lettura interrotta.\n");
        return;
    }

    if(!elimina_nodo(&primo_livello, posizione)){
        printf("Errore nella cancellazione del livello.\n");
        return;
    }

    /* Se è stato eliminato il primo livello */
    if(posizione == 0 && primo_livello != NULL){
        if(!rimuovi_cella_tipo(primo_livello, scala)){
            printf("Errore: scala non trovata nel nuovo primo livello.\n");
            return;
        }
    }

    /* Se è stato eliminato l'ultimo livello */
    if(posizione == n - 1 && primo_livello != NULL){
        struct Livello *ultimo = primo_livello;

        while(ultimo->sotto != NULL){
            ultimo = ultimo->sotto;
        }

        if(!rimuovi_cella_tipo(ultimo, varco)){
            printf("Errore: varco non trovato nel nuovo ultimo livello.\n");
            return;
        }
    }

    printf("Livello in posizione %d cancellato.\n", posizione);
}

static void menu_game_master(void){
    int scelta = 0;
    int fine = 0;

    do{
        printf("\n--- MENU GAME MASTER ---\n");
        printf("1. Genera mappa casuale\n");
        printf("2. Inserisci livello\n");
        printf("3. Cancella livello\n");
        printf("4. Modifica cella\n");
        printf("5. Stampa mappa\n");
        printf("6. Stampa livello\n");
        printf("7. Chiudi mappa e torna al menu principale\n");

        scelta = leggi_intero("Scegli un'opzione: ", 1, 7);

        /* Input terminato (EOF): esco dal menu */
        if(scelta == -1){
            printf("Lettura interrotta.\n");
            return;
        }

        switch(scelta){
            case 1:
                if(genera_mappa(&primo_livello, difficolta)){
                    printf("Mappa generata con successo.\n");
                } else {
                    printf("Errore nella generazione della mappa.\n");
                }
                break;
            case 2:
                inserisci_livello();
                break;
            case 3:
                cancella_livello();
                break;
            case 4:
                printf("Funzione non ancora implementata.\n");
                break;
            case 5:
                stampa_mappa();
                break;
            case 6:
                printf("Funzione non ancora implementata.\n");
                break;
            case 7:
                /* TEMPORANEO: chiudi_mappa() controllera' i vincoli e,
                   solo se rispettati, impostera' gioco_impostato a 1 */
                fine = 1;
                break;
        }
    }while(fine == 0);
}