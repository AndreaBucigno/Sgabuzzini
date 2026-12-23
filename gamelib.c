#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include <limits.h>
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
    //parametri di combattimento che decretano la forza dei mostri in base alla difficoltà
    int forza_sorridente; 
    int forza_segugio;
    int forza_festaiolo;
    int forza_custode;
    //danno per entita e difficoltà
    int danno_sorridente;
    int danno_segugio;
    int danno_festaiolo;
    int danno_custode;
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

static const char *nomi_celle[6] = {
    "Corridoio",
    "Muro",
    "Varco",
    "Scala",
    "Frammento",
    "Uscita"
};

static const char *nomi_entita[5] = {
    "Nessuna",
    "Sorridente",
    "Segugio",
    "Festaiolo",
    "Custode"
};

static const char *nomi_oggetti[5] = {
    "Nessuno",
    "Latte di mandorla",
    "Torcia",
    "Walkie-talkie",
    "Mappa stropicciata"
};

static int numero_giocatori = 0;
static struct Giocatore *giocatori[4] = {NULL};
static enum Difficolta difficolta;
static struct Livello *primo_livello = NULL;
static int gioco_impostato = 0; /* 0 se il gioco non è impostato, 1 se è impostato da chiudi_mappa() */
static int custode_sconfitto = 0; /* 1 se un giocatore ha sconfitto il custode: la partita termina subito */
static char ultimi_vincitori[3][40]; /* nomi dei vincitori delle ultime tre partite (copiati, non puntatori) */
static int numero_vincitori = 0; /* quanti dei tre posti di ultimi_vincitori sono occupati */
static int livello_piu_profondo = 0; /* livello più profondo raggiunto da un giocatore (0-based) */

static const struct Parametri_di_difficolta parametri[3] = {
    {30, 10, 50, 30, 20, 30, 0, 1, 40, 15, 17, 19, 21, 5, 8, 15, 20}, /* Visitatore */
    {60, 20, 40, 35, 25, 20, 1, 1, 30, 17, 19, 21, 23, 8, 12, 18, 25}, /* Smarrito */
    {90, 30, 30, 40, 30, 10, 1, 2, 20, 19, 21, 23, 25,10, 15, 22, 30} /* Incubo */
};

static const int probabilita_oggetti[4] = {
    40, /* Latte di mandorla */
    25, /* Torcia */
    15, /* Walkie-talkie */
    20 /* Mappa stropicciata */
};


static void svuota_buffer(void);
static void separatore(void);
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
static void menu_modifica_cella(struct Cella *cella);
static void modifica_tipo_cella(struct Cella *cella);
static void modifica_entita_cella(struct Cella *cella);
static void modifica_oggetto_cella(struct Cella *cella);
static const char *toStringTipoCella(enum Tipo_cella tipo);
static const char *toStringTipoEntita(enum Tipo_entita entita);
static const char *toStringTipoOggetto(enum Tipo_oggetto oggetto);
static void stampa_livello(struct Livello *livello,int numero_livello);
static void mescola_indici(int indici[], int numero_gicatori_attivi);
static int turno_giocatore(int indice_giocatore);
static void passa(struct Giocatore *giocatore);
static int menu_azioni(void);
static int muovi_giocatore(struct Giocatore *giocatore);  
static void muovi_entita(void);
static int sposta_entita_un_passo(struct Livello *livello,int *riga, int *colonna);
static int attraversa_varco(struct Giocatore *giocatore);
static int risali_scala(struct Giocatore *giocatore);
static int sprofonda(struct Giocatore *giocatore);
static int raccogli_oggetto(struct Giocatore *giocatore);
static int verifica_slot_zaino_liberi(struct Giocatore *giocatore);
static void mostra_zaino(struct Giocatore *giocatore);
static void stampa_legenda_zona(void);
static int registra_frammento(struct Giocatore *giocatore);
static int conta_frammenti(struct Giocatore *giocatore);
static void mostra_giocatore(struct Giocatore *giocatore);
static void mostra_zona(struct Giocatore *giocatore);
static int usa_oggetto(struct Giocatore *giocatore, int indice_oggetto);
static int combatti(struct Giocatore *giocatore);
static int utilizza_oggetto(struct Giocatore *giocatore);
static int entita_blocca(struct Giocatore *giocatore);
static void elimina_giocatore(struct Giocatore *giocatore);
static struct Cella *trova_cella_fuga(struct Livello *livello);
static void stampa_celle_speciali(struct Livello *livello);
static void registra_vincitore(const char *nome);


void imposta_gioco(void) {

    libera_giocatori();
    libera_lista(&primo_livello);
    gioco_impostato = 0;

    printf("---------- IMPOSTAZIONI GIOCO ----------\n");

    /* === NUMERO GIOCATORI === */
    numero_giocatori = leggi_intero(
        "Inserisci il numero dei giocatori (1-4): ", 1, 4
    );

    if (numero_giocatori == -1) {
        printf("Lettura interrotta.\n");
        return;
    }

    printf("Numero di giocatori selezionato: %d\n", numero_giocatori);

    /* === ALLOCAZIONE GIOCATORI === */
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

    /* === CONFIGURAZIONE GIOCATORI === */
    for (int i = 0; i < numero_giocatori; i++) {

        separatore();

        /* Nome del giocatore */
        printf("\nInserisci il nome del giocatore numero %d: ", i + 1);

        if (fgets(giocatori[i]->nome, sizeof(giocatori[i]->nome), stdin) == NULL) {
            printf("Errore nella lettura del nome.\n");
            libera_giocatori();
            return;
        }

        /* Se manca il '\n', il nome supera la capacità del buffer.
           Scarto i caratteri rimanenti per evitare che vengano letti
           come input della richiesta successiva. */
        if (strchr(giocatori[i]->nome, '\n') == NULL) {
            svuota_buffer();
        }

        giocatori[i]->nome[strcspn(giocatori[i]->nome, "\n")] = '\0';

        /* Generazione delle statistiche iniziali */
        giocatori[i]->resistenza = tira_dado(20);
        giocatori[i]->fortuna = tira_dado(20);

        printf("\nStatistiche di %s:\n", giocatori[i]->nome);
        printf("Resistenza: %d\n", giocatori[i]->resistenza);
        printf("Fortuna: %d\n", giocatori[i]->fortuna);

        /* Scelta della specializzazione */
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

        /* Limito le statistiche all'intervallo consentito */
        giocatori[i]->resistenza = limita(giocatori[i]->resistenza, 1, 20);
        giocatori[i]->fortuna = limita(giocatori[i]->fortuna, 1, 20);

        /* Inizializzazione degli altri campi del giocatore */
        giocatori[i]->sanita_mentale = 100;
        giocatori[i]->livello = NULL;
        giocatori[i]->riga = 0;
        giocatori[i]->colonna = 0;
        giocatori[i]->turni_torcia = 0;

        for (int j = 0; j < 3; j++) {
            giocatori[i]->zaino[j] = nessun_oggetto;
            giocatori[i]->frammenti[j] = NULL;
        }

        /* Riepilogo del giocatore configurato */
        printf("\nGiocatore %d configurato!\n", i + 1);
        printf("Nome: %s\n", giocatori[i]->nome);
        printf("Resistenza: %d\n", giocatori[i]->resistenza);
        printf("Fortuna: %d\n", giocatori[i]->fortuna);
    }

    separatore();

    /* === SCELTA DIFFICOLTÀ === */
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

    /* Avvio il menu Game Master per configurare i livelli e le celle speciali */
    menu_game_master();

}




/* Crea un livello del tipo indicato e inizializza la relativa griglia */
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


/* Inserisce un nodo nella lista nella posizione [0, n].
- Il nome inserisci_livello è riservato alla funzione del menu Game Master.
 */
static int inserisci_nodo(struct Livello **testa,
                          struct Livello *nuovo_livello,
                          int posizione) {

    /* Verifica che i parametri ricevuti siano validi */
    if (testa == NULL || nuovo_livello == NULL || posizione < 0) {
        printf("Errore: parametri non validi.\n");
        return 0;
    }

    /* Caso: lista vuota */
    if (*testa == NULL) {
        /* In una lista vuota è consentito solo l'inserimento in posizione 0 */
        if (posizione != 0) {
            return 0;
        }
        /* Il nuovo livello diventa la testa della lista */
        *testa = nuovo_livello;
        return 1;
    }

    /* Caso: inserimento in testa */
    if (posizione == 0) {
        nuovo_livello->sotto = *testa;
        (*testa)->sopra = nuovo_livello;
        *testa = nuovo_livello;

        return 1;
    }

    /* Caso: inserimento in mezzo o in coda */

    /* Uso un puntatore temporaneo che parte dalla testa senza modificare
- il puntatore originale della lista.
     */
    struct Livello *precedente = *testa;

    for (int i = 0; i < posizione - 1; i++) {

        /* Se non esiste un nodo successivo, la posizione non è valida */
        if (precedente->sotto == NULL) {
            return 0;
        }
        precedente = precedente->sotto;
    }

    struct Livello *successivo = precedente->sotto;
    nuovo_livello->sopra = precedente;
    nuovo_livello->sotto = successivo;
    precedente->sotto = nuovo_livello;

    /* Se esiste un nodo successivo, aggiorno anche il collegamento
     all'indietro per mantenere coerente la lista. */
    if (successivo != NULL) {
        successivo->sopra = nuovo_livello;
    }
    return 1;
}


/* Elimina il nodo nella posizione [0, n-1].
- Il nome cancella_livello è riservato alla funzione del menu Game Master.
 */
static int elimina_nodo(struct Livello **testa, int posizione) {
    if (testa == NULL || *testa == NULL || posizione < 0) {
        return 0;
    }

    /* Individua il nodo da eliminare */
    struct Livello *corrente = *testa;

    for (int i = 0; i < posizione; i++) {
        if (corrente->sotto == NULL) {
            return 0;
        }
        corrente = corrente->sotto;
    }

    /* Caso: eliminazione della testa */
    if (corrente->sopra == NULL) {
        *testa = corrente->sotto;

        if (*testa != NULL) {
            (*testa)->sopra = NULL;
        }
    }
    /* Caso: eliminazione in mezzo o in coda */
    else {
        /* Se corrente->sotto è NULL, il nodo corrente è l'ultimo della lista. */
        corrente->sopra->sotto = corrente->sotto; 

        if (corrente->sotto != NULL) {
            /* Se la lista è A->B->C e rimuovo B, collego direttamente A con C. */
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
    /* Verifica che il livello esista e che la difficoltà sia valida. */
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

/* Restituisce una cella corridoio libera, priva di entità e oggetti, scelta a caso.
- Se escludi_partenza è diverso da 0, la cella (0,0) non viene selezionata.
- Questo comportamento serve per il primo livello, dove iniziano i giocatori.
 */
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

    /* Seleziono casualmente una delle celle disponibili */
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


/* Genera NUMERO_LIVELLI livelli, eliminando quelli precedenti.
- Restituisce 1 in caso di successo, 0 in caso di errore.
 */
static int genera_mappa(struct Livello **testa, enum Difficolta difficolta){
    if(testa == NULL || difficolta < visitatore || difficolta > incubo){
        return 0;
    }

    /* Elimino gli eventuali livelli creati in precedenza */
    libera_lista(testa);

    /* Creo i livelli assegnando a ciascuno un tipo casuale */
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

    /* Genero i muri di ogni livello */
    struct Livello *corrente = *testa;

    while(corrente != NULL){

        if(!genera_muri(corrente, difficolta)){
            libera_lista(testa);
            return 0;
        }

        corrente = corrente->sotto;
    }

    
        /* Seleziono tre livelli distinti che conterranno un frammento */
    int f1 = numero_casuale(0, NUMERO_LIVELLI - 1);
    int f2;
    int f3;

    do{
        f2 = numero_casuale(0, NUMERO_LIVELLI - 1);
    } while(f2 == f1);

    do{
        f3 = numero_casuale(0, NUMERO_LIVELLI - 1);
    } while(f3 == f1 || f3 == f2);

    /* Dispongo le celle speciali, procedendo un livello alla volta */
    corrente = *testa;
    int indice = 0;

    while(corrente != NULL){
        int primo = (corrente == *testa);
        int ultimo = (corrente->sotto == NULL);

        /* Il varco è presente in tutti i livelli tranne l'ultimo */
        if(!ultimo && piazza_cella(corrente, varco, primo) == NULL){
            libera_lista(testa);
            return 0;
        }

        /* La scala è presente in tutti i livelli tranne il primo */
        if(!primo && piazza_cella(corrente, scala, primo) == NULL){
            libera_lista(testa);
            return 0;
        }

        /* Il frammento è presente soltanto nei tre livelli selezionati */
        if((indice == f1 || indice == f2 || indice == f3) &&
           piazza_cella(corrente, frammento, primo) == NULL){
            libera_lista(testa);
            return 0;
        }

        /* L'uscita e il custode sono presenti soltanto nell'ultimo livello */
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


/* Trasforma una cella corridoio libera, scelta casualmente, nel tipo indicato.
- Restituisce un puntatore alla cella oppure NULL se non ci sono celle libere.
 */
static struct Cella *piazza_cella(struct Livello *livello, enum Tipo_cella tipo, int escludi_partenza){
    struct Cella *cella = trova_cella_libera(livello, escludi_partenza);

    if(cella != NULL){
        cella->tipo = tipo;
    }

    return cella;
}

static enum Tipo_entita genera_entita(enum Difficolta difficolta){
    /* Genero un numero casuale tra 1 e 100 e lo confronto con le probabilità
- previste per la difficoltà selezionata. In base al risultato,
- restituisco il tipo di entità corrispondente.
     */
    int casuale = numero_casuale(1, 100);

    if(casuale <= parametri[difficolta].probabilita_sorridente){
        return sorridente;
    } else if(casuale <= parametri[difficolta].probabilita_sorridente + parametri[difficolta].probabilita_segugio){
        return segugio;
    } else {
        return festaiolo;
    }
}

/* Genera un oggetto casuale. Le probabilità non dipendono dalla difficoltà. */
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

            /* Popolo soltanto le celle di tipo corridoio */
            if (cella->tipo != corridoio) {
                continue;
            }

            /* Mantengo libera la cella iniziale */
            if (e_primo_livello &&
                riga == 0 &&
                colonna == 0) {
                continue;
            }

            /* Prima estrazione indipendente: generazione dell'entità */
            if (evento(parametri[difficolta].probabilita_entita) == 1) {
                cella->entita = genera_entita(difficolta);
            }

            /* Seconda estrazione indipendente: generazione dell'oggetto */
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

    /* Il simbolo dell'entità ha precedenza su quello del tipo di cella */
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

    /* Dispongo le celle speciali; se il livello è il primo, mantengo libera la cella (0,0). */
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

    /* Interruzione dell'input (EOF) */
    if(posizione == -1){
        printf("Lettura interrotta.\n");
        return;
    }

    if(posizione == 0){
        vecchio_primo = primo_livello;
    }

    /* Verifico n > 0 per distinguere l'inserimento in coda da quello in testa nella lista vuota. */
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

    /* Interruzione dell'input (EOF) */
    if(posizione == -1){
        printf("Lettura interrotta.\n");
        return;
    }

    if(!elimina_nodo(&primo_livello, posizione)){
        printf("Errore nella cancellazione del livello.\n");
        return;
    }

    /* Caso: eliminazione del primo livello */
    if(posizione == 0 && primo_livello != NULL){
        if(!rimuovi_cella_tipo(primo_livello, scala)){
            printf("Errore: scala non trovata nel nuovo primo livello.\n");
            return;
        }
    }

    /* Caso: eliminazione dell'ultimo livello */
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


/* Gestisce il menu delle modifiche disponibili per la cella selezionata */
static void menu_modifica_cella(struct Cella *cella){
    int scelta = 0;
    int fine = 0;

    if(cella == NULL){
        printf("Errore: cella non valida.\n");
        return;
    }

    do{
        separatore();
        printf("\n╔══════════════════════════════════╗\n");
        printf("║             MENU                 ║\n");
        printf("╠══════════════════════════════════╣\n");
        printf("║  • [1] Modifica tipo della cella ║\n");
        printf("║  • [2] Modifica entità           ║\n");
        printf("║  • [3] Modifica oggetto          ║\n");
        printf("║  • [4] Torna indietro            ║\n");
        printf("╚══════════════════════════════════╝\n");

        printf("\nTipo attuale: %d | Entità attuale: %d | Oggetto attuale: %d\n",
               cella->tipo, cella->entita, cella->oggetto);

        scelta = leggi_intero("Scegli un'opzione: ", 1, 4);

        if(scelta == -1){
            printf("Lettura interrotta.\n");
            return;
        }

        separatore();

        switch(scelta){
            case 1:
                modifica_tipo_cella(cella);
                break;

            case 2:
                modifica_entita_cella(cella);
                break;

            case 3:
                modifica_oggetto_cella(cella);
                break;

            case 4:
                fine = 1;
                break;
        }

    }while(fine == 0);
}

static void stampa_livello(struct Livello *livello,int numero_livello){
    if(livello == NULL){
        printf("Livello non valido.\n");
        return;
    }

    printf("\nLivello: %d\n\n", numero_livello + 1);

    printf("   ");

    for(int j = 0; j < COLONNE; j++){
        printf("%d  ", j);
    }
    printf("\n\n");

    for(int i = 0; i < RIGHE; i++){
        printf("%d  ", i);

        for(int j = 0; j < COLONNE; j++){
            printf("[%c]", simbolo_cella(&livello->griglia[i][j]));
        }
        printf("\n\n");
    }
}

/* Seleziona il livello e le coordinate della cella da modificare.
- Passa il puntatore alla cella selezionata al menu di modifica.
 */
static void modifica_cella(void){
    int n = conta_livelli(primo_livello);

    if(n == 0){
        printf("Non ci sono livelli da modificare.\n");
        return;
    }

    stampa_mappa();

    int livello = leggi_intero(
        "Inserisci il livello da modificare: ", 0, n - 1
    );

    if(livello == -1){
        printf("Lettura interrotta.\n");
        return;
    }

    struct Livello *corrente = primo_livello;

    for(int i = 0; i < livello; i++){
        corrente = corrente->sotto;
    }

    stampa_livello(corrente, livello);

    int riga = leggi_intero("Inserisci la riga: ", 0, RIGHE - 1);

    if(riga == -1){
        printf("Lettura interrotta.\n");
        return;
    }

    int colonna = leggi_intero("Inserisci la colonna: ", 0, COLONNE - 1);

    if(colonna == -1){
        printf("Lettura interrotta.\n");
        return;
    }

    struct Cella *cella = &corrente->griglia[riga][colonna];

    menu_modifica_cella(cella);
}


/* Modifica il tipo della cella selezionata */

static void modifica_tipo_cella(struct Cella *cella){
    if(cella == NULL){return;}

    printf("\n╔══════════════════════════════════════╗\n");
    printf("║          MODIFICA TIPO CELLA         ║\n");
    printf("╠══════════════════════════════════════╣\n");
    printf("║ Tipo attuale: %-24s║\n", toStringTipoCella(cella->tipo));
    printf("╠══════════════════════════════════════╣\n");
    printf("║  [0] Corridoio                       ║\n");
    printf("║  [1] Muro                            ║\n");
    printf("║  [2] Varco                           ║\n");
    printf("║  [3] Scala                           ║\n");
    printf("║  [4] Frammento                       ║\n");
    printf("║  [5] Uscita                          ║\n");
    printf("╚══════════════════════════════════════╝\n");

    int scelta = leggi_intero("Seleziona il nuovo tipo: ", 0, 5);

    if(scelta == -1){
        printf("Lettura interrotta.\n");
        return;
    }

    cella->tipo = (enum Tipo_cella)scelta;
}


static const char *toStringTipoCella(enum Tipo_cella tipo){
    switch(tipo){
        case corridoio: return "Corridoio";
        case muro: return "Muro";
        case varco: return "Varco";
        case scala: return "Scala";
        case frammento: return "Frammento";
        case uscita: return "Uscita";
        default: return "Sconosciuto";
    }
}



static const char *toStringTipoEntita(enum Tipo_entita entita){
    switch(entita){
        case nessuna_entita: return "Nessuna";
        case sorridente: return "Sorridente";
        case segugio: return "Segugio";
        case festaiolo: return "Festaiolo";
        case custode: return "Custode";
        default: return "Sconosciuta";
    }
}

static const char *toStringTipoOggetto(enum Tipo_oggetto oggetto){
    switch(oggetto){
        case nessun_oggetto: return "Nessuno";
        case latte_di_mandorla: return "Latte di mandorla";
        case torcia: return "Torcia";
        case walkie_talkie: return "Walkie-talkie";
        case mappa_stropicciata: return "Mappa stropicciata";
        default: return "Sconosciuto";
    }
}


static void modifica_entita_cella(struct Cella *cella){
    if(cella == NULL){
        return;
    }

    printf("\n╔══════════════════════════════════════╗\n");
    printf("║          MODIFICA ENTITÀ             ║\n");
    printf("╠══════════════════════════════════════╣\n");
    printf("║ Entità attuale: %-21s║\n", toStringTipoEntita(cella->entita));
    printf("╠══════════════════════════════════════╣\n");
    printf("║  [0] Nessuna entità                  ║\n");
    printf("║  [1] Sorridente                      ║\n");
    printf("║  [2] Segugio                         ║\n");
    printf("║  [3] Festaiolo                       ║\n");
    printf("║  [4] Custode                         ║\n");
    printf("╚══════════════════════════════════════╝\n");

    int scelta = leggi_intero("Seleziona la nuova entità: ", 0, 4);

    if(scelta == -1){
        printf("Lettura interrotta.\n");
        return;
    }

    cella->entita = (enum Tipo_entita)scelta;
}


static void modifica_oggetto_cella(struct Cella *cella){
    if(cella == NULL){
        return;
    }

    printf("\n╔══════════════════════════════════════╗\n");
    printf("║          MODIFICA OGGETTO            ║\n");
    printf("╠══════════════════════════════════════╣\n");
    printf("║ Oggetto attuale: %-20s║\n", toStringTipoOggetto(cella->oggetto));
    printf("╠══════════════════════════════════════╣\n");
    printf("║  [0] Nessun oggetto                  ║\n");
    printf("║  [1] Latte di mandorla               ║\n");
    printf("║  [2] Torcia                          ║\n");
    printf("║  [3] Walkie-talkie                   ║\n");
    printf("║  [4] Mappa stropicciata              ║\n");
    printf("╚══════════════════════════════════════╝\n");

    int scelta = leggi_intero("Seleziona il nuovo oggetto: ", 0, 4);

    if(scelta == -1){
        printf("Lettura interrotta.\n");
        return;
    }

    cella->oggetto = (enum Tipo_oggetto)scelta;
}



static int chiudi_mappa(void){

    struct Livello *corrente = primo_livello;
    struct Livello *tmp = NULL;

    int mappa_valida = 1;

    // Controllo che ci siano almeno 6 livelli.
    int numero_livelli = conta_livelli(corrente);

    if(numero_livelli < 6){
        printf("Vincolo violato: la mappa deve contenere almeno 6 livelli.\n");
        mappa_valida = 0;
    }

    // Se non ci sono livelli, non posso effettuare gli altri controlli.
    if(corrente == NULL){
        printf("Vincolo violato: la mappa non contiene livelli.\n");
        return 0;
    }

    int indice_livello = 0;
    int contatore_frammenti = 0;
    int numero_uscite = 0;
    int numero_custodi = 0;

    // Controllo la cella iniziale del primo livello.
    if(corrente->griglia[0][0].tipo != corridoio ||
       corrente->griglia[0][0].entita != nessuna_entita){

        printf("Vincolo violato: la cella [0][0] del primo livello,");
        printf("deve essere un corridoio senza entita'.\n");

        mappa_valida = 0;
    }

    while(corrente != NULL){

        int numero_varchi = 0;
        int numero_scale = 0;
        int numero_frammenti = 0;

        // Scorro tutte le celle del livello corrente.
        for(int i = 0; i < RIGHE; i++){
            for(int j = 0; j < COLONNE; j++){

                if(corrente->griglia[i][j].tipo == uscita){
                    numero_uscite++;
                    tmp = corrente;
                }

                if(corrente->griglia[i][j].entita == custode){
                    numero_custodi++;

                    if(corrente->griglia[i][j].tipo != uscita){
                        printf("Vincolo violato: il custode deve essere posizionato su una cella di uscita (livello %d, cella [%d][%d]).\n",indice_livello, i, j);
                        mappa_valida = 0;
                    }
                }

                if(corrente->griglia[i][j].tipo == frammento){
                    numero_frammenti++;
                    contatore_frammenti++;
                }

                if(corrente->griglia[i][j].tipo == varco){
                    numero_varchi++;
                }

                if(corrente->griglia[i][j].tipo == scala){
                    numero_scale++;
                }

                // Controllo la posizione dei muri.
                if(corrente->griglia[i][j].tipo == muro &&
                   (i % 2 == 0 || j % 2 == 0)){

                    printf("Vincolo violato: muro in posizione non consentita (livello %d, cella [%d][%d]).\n", indice_livello, i, j);
                    mappa_valida = 0;
                }

                // Controllo che i muri non contengano entita' o oggetti.
                if(corrente->griglia[i][j].tipo == muro &&
                   (corrente->griglia[i][j].entita != nessuna_entita ||
                    corrente->griglia[i][j].oggetto != nessun_oggetto)){

                    printf("Vincolo violato: il muro non puo' contenere "
                           "entita' o oggetti (livello %d, cella [%d][%d]).\n",
                           indice_livello, i, j);

                    mappa_valida = 0;
                }
            }
        }

        // Ogni livello puo' contenere al massimo un frammento.
        if(numero_frammenti > 1){
            printf("Vincolo violato: il livello %d contiene piu' di un frammento.\n",indice_livello);
            mappa_valida = 0;
        }

        // Controllo le scale.
        if(indice_livello == 0){

            if(numero_scale != 0){
                printf("Vincolo violato: il primo livello non deve contenere scale.\n");
                mappa_valida = 0;
            }

        } else {

            if(numero_scale != 1){
                printf("Vincolo violato: il livello %d deve contenere esattamente una scala (ne contiene %d).\n",indice_livello, numero_scale);

                mappa_valida = 0;
            }
        }

        // Controllo i varchi.
        if(indice_livello == numero_livelli - 1){

            if(numero_varchi != 0){
                printf("Vincolo violato: l'ultimo livello non deve contenere varchi.\n");
                mappa_valida = 0;
            }

        } else {

            if(numero_varchi != 1){
                printf("Vincolo violato: il livello %d deve contenere esattamente un varco (ne contiene %d).\n",indice_livello, numero_varchi);
                mappa_valida = 0;
            }
        }

        corrente = corrente->sotto;
        indice_livello++;
    }

    // Controllo il numero totale di frammenti.
    if(contatore_frammenti != 3){
        printf("Vincolo violato: la mappa deve contenere esattamente 3 frammenti (ne contiene %d).\n",contatore_frammenti);
        mappa_valida = 0;
    }

    // Controllo che ci sia un'unica uscita.
    if(numero_uscite != 1){
        printf("Vincolo violato: la mappa deve contenere esattamente una uscita (ne contiene %d).\n",numero_uscite);
        mappa_valida = 0;
    }

    // Controllo che l'uscita sia nell'ultimo livello.
    if(tmp != NULL && tmp->sotto != NULL){
        printf("Vincolo violato: l'uscita deve essere posizionata nell'ultimo livello.\n");
        mappa_valida = 0;
    }

    // Controllo che ci sia un unico custode.
    if(numero_custodi != 1){
        printf("Vincolo violato: la mappa deve contenere esattamente un custode (ne contiene %d).\n",numero_custodi);
        mappa_valida = 0;
    }

    return mappa_valida;
}


static void menu_game_master(void){
    int scelta = 0;
    int fine = 0;

    do{
        separatore();
        printf("\n╔══════════════════════════════════════════╗\n");
        printf("║            MENU GAME MASTER              ║\n");
        printf("╠══════════════════════════════════════════╣\n");
        printf("║  [1] Genera mappa casuale                ║\n");
        printf("║  [2] Inserisci livello                   ║\n");
        printf("║  [3] Cancella livello                    ║\n");
        printf("║  [4] Modifica cella                      ║\n");
        printf("║  [5] Stampa mappa                        ║\n");
        printf("║  [6] Stampa livello                      ║\n");
        printf("║  [7] Chiudi mappa e torna al menu princ. ║\n");
        printf("╚══════════════════════════════════════════╝\n");

        scelta = leggi_intero("Scegli un'opzione: ", 1, 7);

        /* Interruzione dell'input (EOF): esco dal menu */
        if(scelta == -1){
            printf("Lettura interrotta.\n");
            return;
        }

        separatore();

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
                modifica_cella();
                break;
            case 5:
                stampa_mappa();
                break;
            case 6: {
                int numero_livelli = conta_livelli(primo_livello);
                if(numero_livelli == 0){
                    printf("Non ci sono livelli da stampare.\n");
                    break;
                }
                stampa_mappa();
                int livello = leggi_intero("Inserisci il livello da stampare: ", 0, numero_livelli - 1);
                if(livello == -1){
                    printf("Lettura interrotta.\n");
                    return;
                }
                struct Livello *corrente = primo_livello;
                for(int i = 0; i < livello; i++){corrente = corrente->sotto;}
                stampa_livello(corrente, livello);
                break;
            }
            case 7:
                gioco_impostato= chiudi_mappa();
                if(gioco_impostato){fine = 1; break;}
                printf("Impossibile chiudere la mappa: alcuni vincoli non sono rispettati.\n");
                break;

        }
    }while(fine == 0);
}


//utilizzo l'agorimo Fisher-Yates per semplificare il mescolamento degli indici
static void mescola_indici(int indici[], int numero_attivi) {
    for (int i = numero_attivi - 1; i > 0; i--) {
        int j = numero_casuale(0, i);

        int temporaneo = indici[i];
        indici[i] = indici[j];
        indici[j] = temporaneo;
    }
}



void gioca(void) {
    if (!gioco_impostato) {
        separatore();
        printf("Il gioco non e' stato impostato: scegli prima l'opzione 1.\n");
        return;
    }

    int partita_in_corso = 1;
    int numero_round = 1;
    custode_sconfitto = 0;
    int array_indici[numero_giocatori];

    for (int i = 0; i < numero_giocatori; i++) {
        if (giocatori[i] != NULL) {
            giocatori[i]->livello = primo_livello;
            giocatori[i]->riga = 0;
            giocatori[i]->colonna = 0;
        }
    }

    while (partita_in_corso) {
        int numero_attivi = 0;

        separatore();
        printf("                    ROUND %d\n", numero_round);
        separatore();

        for (int i = 0; i < numero_giocatori; i++) {
            if (giocatori[i] != NULL) {
                array_indici[numero_attivi++] = i;
            }
        }

        if (numero_attivi == 0) {
            break;
        }

        mescola_indici(array_indici, numero_attivi);

        for (int i = 0; i < numero_attivi; i++) {
            int indice_giocatore = array_indici[i];

            if (giocatori[indice_giocatore] == NULL) {
                continue;
            }

            separatore();
            printf("                 TURNO DI %s\n",
                   giocatori[indice_giocatore]->nome);
            separatore();

            if (!turno_giocatore(indice_giocatore)) {
                printf("\nInput interrotto. La partita verra' terminata.\n");
                partita_in_corso = 0;
                break;
            }

            /* Il primo che sconfigge il custode vince: la partita termina
               subito, senza completare il giro. */
            if (custode_sconfitto) {
                partita_in_corso = 0;
                break;
            }
        }

        /* Se l'input e' stato interrotto, esco dal ciclo principale. */
        if (!partita_in_corso) {
            break;
        }

        int giocatori_rimasti = 0;
        for (int i = 0; i < numero_giocatori; i++) {
            if (giocatori[i] != NULL) {
                giocatori_rimasti++;
            }
        }

        separatore();
        printf("                 FINE ROUND %d\n", numero_round);
        separatore();

        if (giocatori_rimasti == 0) {
            partita_in_corso = 0;
        } else {
            muovi_entita();
            numero_round++;
        }
    }

    libera_giocatori();
    libera_lista(&primo_livello);
    gioco_impostato = 0;
    printf("\nLa partita e' terminata.\n");
}

static int turno_giocatore(int indice_giocatore) {
    if (giocatori[indice_giocatore] == NULL) {
        return 1;
    }

    int movimento_effettuato = 0;
    struct Giocatore *giocatore = giocatori[indice_giocatore];

    int perdita = 0;

    printf("\nIl ronzio dei neon ti perseguita...\n");

    switch (difficolta) {
        case visitatore:
            perdita = numero_casuale(0, 1);
            break;

        case smarrito:
            perdita = numero_casuale(1, 1);
            break;

        case incubo:
            perdita = numero_casuale(1, 2);
            break;
    }

    giocatore->sanita_mentale -= perdita;

    if (giocatore->sanita_mentale < 0) {
        giocatore->sanita_mentale = 0;
    }

    printf("%s perde %d punti di sanita' mentale.\n",
           giocatore->nome, perdita);

    if (giocatore->sanita_mentale == 0) {
        elimina_giocatore(giocatore);
        return 1;
    }

    /* Il turno dura finche' il giocatore non lo cede con passa(). Si puo'
       effettuare un solo spostamento (muovi, varco, scala, sprofonda); tutte
       le altre azioni si possono ripetere, in qualsiasi ordine. */
    while (1) {
        int scelta = menu_azioni();

        /* EOF: interrompo il turno e segnalo il problema a gioca(). */
        if (scelta == -1) {
            return 0;
        }

        if (scelta >= 1 && scelta <= 4 && movimento_effettuato) {
            printf("Hai gia' effettuato uno spostamento in questo turno.\n");
            continue;
        }

        switch (scelta) {
            case 1:
                movimento_effettuato = muovi_giocatore(giocatore);
                break;

            case 2:
                movimento_effettuato = attraversa_varco(giocatore);
                break;

            case 3:
                movimento_effettuato = risali_scala(giocatore);
                break;

            case 4:
                movimento_effettuato = sprofonda(giocatore);
                break;

            case 5:
                passa(giocatore);
                return 1;

            case 6:
                mostra_giocatore(giocatore);
                break;

            case 7:
                mostra_zona(giocatore);
                break;

            case 8:
                raccogli_oggetto(giocatore);
                break;

            case 9:
                mostra_zaino(giocatore);
                break;

            case 10:
                combatti(giocatore);
                break;

            case 11:
                registra_frammento(giocatore);
                break;

            case 12:
                utilizza_oggetto(giocatore);
                break;
        }

        /* Se durante l'azione il giocatore si e' perso, la sua memoria e'
           stata liberata e il puntatore azzerato: il turno termina qui e
           "giocatore" non va piu' usato. Termina anche se il giocatore ha
           appena sconfitto il custode (la partita e' finita). */
        if (giocatori[indice_giocatore] == NULL || custode_sconfitto) {
            return 1;
        }
    }
}

/* Il giocatore cede il turno. A fine turno la torcia accesa consuma un turno. */
static void passa(struct Giocatore *giocatore) {
    if (giocatore == NULL) {
        return;
    }

    printf("%s passa il turno.\n", giocatore->nome);

    if (giocatore->turni_torcia > 0) {
        giocatore->turni_torcia--;

        if (giocatore->turni_torcia == 0) {
            printf("La torcia di %s si e' spenta.\n", giocatore->nome);
        } else {
            printf("La torcia di %s restera' accesa per altri %d turni.\n",
                   giocatore->nome, giocatore->turni_torcia);
        }
    }
}


static int menu_azioni(void) {
    int scelta;

    printf("\n╔══════════════════════════════════════╗\n");
    printf("║              AZIONI                  ║\n");
    printf("╠══════════════════════════════════════╣\n");
    printf("║ [1] Muoviti                          ║\n");
    printf("║ [2] Attraversa un varco              ║\n");
    printf("║ [3] Risali una scala                 ║\n");
    printf("║ [4] Sprofonda                        ║\n");
    printf("║ [5] Passa il turno                   ║\n");
    printf("║ [6] Mostra giocatore                 ║\n");
    printf("║ [7] Mostra zona                      ║\n");
    printf("║ [8] Raccogli oggetto                 ║\n");
    printf("║ [9] Mostra zaino                     ║\n");
    printf("║ [10] Combatti                        ║\n");
    printf("║ [11] Registra frammento              ║\n");
    printf("║ [12] Utilizza oggetto                ║\n");
    printf("╚══════════════════════════════════════╝\n");

    scelta = leggi_intero("Seleziona un'azione: ",1,12);

    return scelta;
}


static int sposta_entita_un_passo(struct Livello *livello, int *riga, int *colonna) {

    struct Giocatore *giocatore_piu_vicino = NULL;
    int distanza_minima = INT_MAX;

    for (int k = 0; k < numero_giocatori; k++) {

        if (giocatori[k] != NULL &&
            giocatori[k]->livello == livello) {

            int distanza = abs(*riga - giocatori[k]->riga) +
                           abs(*colonna - giocatori[k]->colonna);

            if (distanza < distanza_minima) {
                distanza_minima = distanza;
                giocatore_piu_vicino = giocatori[k];
            }
        }
    }

    if (giocatore_piu_vicino == NULL) {
        return 0;
    }

    int nuova_riga = *riga;
    int nuova_colonna = *colonna;

    /* Primo tentativo: riduco la differenza di riga */
    if (giocatore_piu_vicino->riga > *riga) {
        nuova_riga++;
    } else if (giocatore_piu_vicino->riga < *riga) {
        nuova_riga--;
    }

    if (nuova_riga >= 0 && nuova_riga < RIGHE) {

        struct Cella *destinazione =
            &livello->griglia[nuova_riga][nuova_colonna];

        if (destinazione->tipo != muro &&
            destinazione->entita == nessuna_entita) {

            struct Cella *partenza =
                &livello->griglia[*riga][*colonna];

            destinazione->entita = partenza->entita;
            partenza->entita = nessuna_entita;

            *riga = nuova_riga;
            *colonna = nuova_colonna;

            return 1;
        }
    }

    /* Secondo tentativo: riduco la differenza di colonna */
    nuova_riga = *riga;
    nuova_colonna = *colonna;

    if (giocatore_piu_vicino->colonna > *colonna) {
        nuova_colonna++;
    } else if (giocatore_piu_vicino->colonna < *colonna) {
        nuova_colonna--;
    }

    if (nuova_colonna >= 0 && nuova_colonna < COLONNE) {

        struct Cella *destinazione =
            &livello->griglia[nuova_riga][nuova_colonna];

        if (destinazione->tipo != muro &&
            destinazione->entita == nessuna_entita) {

            struct Cella *partenza =
                &livello->griglia[*riga][*colonna];

            destinazione->entita = partenza->entita;
            partenza->entita = nessuna_entita;

            *riga = nuova_riga;
            *colonna = nuova_colonna;

            return 1;
        }
    }

    return 0;
}


//NB distanza di Manhattan: distanza = |x1 - x2| + |y1 - y2|

static void muovi_entita(void) {

    struct Livello *corrente = primo_livello;

    while (corrente != NULL) {

        struct {
            int riga;
            int colonna;
            enum Tipo_entita tipo;
        } entita[RIGHE * COLONNE];

        int numero_entita = 0;

        /* Individuo tutte le entità presenti nel livello */
        for (int i = 0; i < RIGHE; i++) {
            for (int j = 0; j < COLONNE; j++) {

                enum Tipo_entita tipo =
                    corrente->griglia[i][j].entita;

                if (tipo != nessuna_entita && tipo != custode) {

                    entita[numero_entita].riga = i;
                    entita[numero_entita].colonna = j;
                    entita[numero_entita].tipo = tipo;

                    numero_entita++;
                }
            }
        }

        /* Elaboro le entità individuate */
        for (int k = 0; k < numero_entita; k++) {

            int riga = entita[k].riga;
            int colonna = entita[k].colonna;

            int passi = 1;

            if (entita[k].tipo == segugio) {
                passi = 2;
            }

            for (int p = 0; p < passi; p++) {

                if(!sposta_entita_un_passo(corrente, &riga, &colonna)){
                    break;
                }
            }
        }

        corrente = corrente->sotto;
    }
}


static int attraversa_varco(struct Giocatore *giocatore) {

    if (giocatore == NULL || giocatore->livello == NULL) {
        return 0;
    }

    struct Livello *corrente = giocatore->livello;

    struct Cella *cella_corrente =
        &corrente->griglia[giocatore->riga][giocatore->colonna];

    if (cella_corrente->tipo != varco) {
        printf("Non ti trovi su un varco!\n");
        return 0;
    }

    if (entita_blocca(giocatore)) {
        printf("C'e' un'entita' nella tua cella: sconfiggila con combatti() prima di spostarti.\n");
        return 0;
    }

    struct Livello *successivo = corrente->sotto;

    if (successivo == NULL) {
        printf("Non esiste un livello sottostante!\n");
        return 0;
    }

    struct Cella *destinazione =
        trova_cella_libera(successivo, 0);

    if (destinazione == NULL) {
        printf("Non è disponibile una destinazione valida!\n");
        return 0;
    }

    /* Calcolo la posizione del livello nella lista, partendo da 0. */
    int numero_livello = 0;
    struct Livello *livello = primo_livello;

    while (livello != NULL && livello != successivo) {
        livello = livello->sotto;
        numero_livello++;
    }

    if (livello == NULL) {
        printf("Errore: livello di destinazione non presente nella mappa.\n");
        return 0;
    }

    /* Individuo le coordinate della cella di destinazione. */
    for (int i = 0; i < RIGHE; i++) {
        for (int j = 0; j < COLONNE; j++) {
            if (&successivo->griglia[i][j] == destinazione) {
                giocatore->riga = i;
                giocatore->colonna = j;
                break;
            }
        }
    }

    giocatore->livello = successivo;

    if(numero_livello + 1 > livello_piu_profondo){
        livello_piu_profondo = numero_livello + 1;
    }

    printf("%s ha attraversato il varco e si trova ora nel livello %d.\n",giocatore->nome, numero_livello + 1);

    return 1;
}

static int risali_scala(struct Giocatore *giocatore){
    if(giocatore == NULL || giocatore->livello == NULL){
        return 0;
    }

    struct Livello *corrente = giocatore->livello;
    struct Livello *precedente = corrente->sopra;
    if(precedente == NULL){
        printf("Non esiste un livello precedente!\n");
        return 0;
    }
    struct Cella *cella_corrente = &corrente->griglia[giocatore->riga][giocatore->colonna];

    if(cella_corrente->tipo != scala){
        printf("Non ti trovi su una scala!\n");
        return 0;
    }

    if(entita_blocca(giocatore)){
        printf("C'e' un'entita' nella tua cella: sconfiggila con combatti() prima di spostarti.\n");
        return 0;
    }

    int nuova_riga;
    int nuova_colonna;

    struct Cella *destinazione = trova_cella_libera(precedente, 0);
    if(destinazione == NULL){
        printf("Non è disponibile una destinazione valida!\n");
        return 0;
    }   

    for(int i = 0; i < RIGHE; i++){
        for(int j = 0; j < COLONNE; j++){
            if(&precedente->griglia[i][j] == destinazione){
                nuova_riga = i;
                nuova_colonna = j;
                break;
            }
        }
    }

    giocatore->livello = precedente;
    giocatore->riga = nuova_riga;
    giocatore->colonna = nuova_colonna;
    return 1;
}

static int sprofonda(struct Giocatore *giocatore){
    if(giocatore == NULL || giocatore->livello == NULL){
        return 0;
    }

    struct Livello *corrente = giocatore->livello;
    struct Livello *sottostante = corrente->sotto;
    if(sottostante == NULL){
        printf("Non esiste un livello sottostante!\n");
        return 0;
    }

    int numero =tira_dado(20);
    
    if(numero < giocatore->fortuna/2){
        struct Cella *destinazione = trova_cella_libera(sottostante, 0);
        if(destinazione == NULL){
            printf("Non è disponibile una destinazione valida!\n");
            return 0;
        }

        printf("Hai sprofondato con successo!\n");

        int nuova_riga;
        int nuova_colonna;

        for(int i = 0; i < RIGHE; i++){
            for(int j = 0; j < COLONNE; j++){
                if(&sottostante->griglia[i][j] == destinazione){
                    nuova_riga = i;
                    nuova_colonna = j;
                    break;
                }
            }
        }

        giocatore->livello = sottostante;
        giocatore->riga = nuova_riga;
        giocatore->colonna = nuova_colonna;

        /* Aggiorno il livello più profondo raggiunto. */
        int numero_livello = 1;
        struct Livello *livello = primo_livello;

        while(livello != NULL && livello != sottostante){
            livello = livello->sotto;
            numero_livello++;
        }

        if(livello != NULL && numero_livello > livello_piu_profondo){
            livello_piu_profondo = numero_livello;
        }

        return 1;
    } else {
        printf("Non sei riuscito a sprofondare.\n");
        giocatore->sanita_mentale -= 15;
        if(giocatore->sanita_mentale <= 0){
            giocatore->sanita_mentale = 0;
            elimina_giocatore(giocatore);
        }

        return 1;
    }
}

static int raccogli_oggetto(struct Giocatore *giocatore){
    if(giocatore == NULL || giocatore->livello == NULL){
        return 0;
    }

    struct Cella cella_corrente = giocatore->livello->griglia[giocatore->riga][giocatore->colonna];
    if(cella_corrente.oggetto == nessun_oggetto){
        printf("Non c'è nessun oggetto da raccogliere in questa cella.\n");
        return 0;
    }

    if(entita_blocca(giocatore)){
        printf("Non puoi raccogliere l'oggetto mentre c'è un'entità nella cella.\n");
        return 0;
    }

    int slot_libero = verifica_slot_zaino_liberi(giocatore);
    if(slot_libero == -1){
        printf("Non c'è spazio sufficiente nel tuo zaino per raccogliere questo oggetto.\n");
        return 0;
    }

    giocatore->zaino[slot_libero] = cella_corrente.oggetto;
    giocatore->livello->griglia[giocatore->riga][giocatore->colonna].oggetto = nessun_oggetto;
    printf("Hai raccolto l'oggetto: %s.\n", toStringTipoOggetto(giocatore->zaino[slot_libero]));
    return 1;
}

static int verifica_slot_zaino_liberi(struct Giocatore *giocatore){
    if(giocatore == NULL){
        return -1;
    }

    for(int i = 0; i < 3; i++){
        if(giocatore->zaino[i] == nessun_oggetto){
            return i;
        }
    }

    return -1;
}

static void mostra_zaino(struct Giocatore *giocatore) {
    if (giocatore == NULL) {
        printf("Errore: giocatore non valido.\n");
        return;
    }

    printf("\n╔══════════════════════════════════════╗\n");
    printf("║              ZAINO                   ║\n");
    printf("╠══════════════════════════════════════╣\n");

    for (int i = 0; i < 3; i++) {
        printf("║ Slot %d: %-26s║\n",
               i + 1, toStringTipoOggetto(giocatore->zaino[i]));
    }

    printf("╚══════════════════════════════════════╝\n");
}

static int usa_oggetto(struct Giocatore *giocatore, int indice){
    if(giocatore == NULL || indice < 0 || indice >= 3){
        return 0;
    }

    if(giocatore->zaino[indice] == nessun_oggetto){
        printf("Lo slot %d è vuoto.\n", indice + 1);
        return 0;
    }

    printf("Hai usato l'oggetto: %s.\n", toStringTipoOggetto(giocatore->zaino[indice]));

    if(giocatore->zaino[indice] == latte_di_mandorla){
        giocatore->sanita_mentale += parametri[difficolta].sanita_latte;

        if(giocatore->sanita_mentale > 100){
            giocatore->sanita_mentale = 100;
        }

    }else if(giocatore->zaino[indice] == torcia){
        giocatore->turni_torcia = 5;

    }else if(giocatore->zaino[indice] == mappa_stropicciata){
        printf("La mappa stropicciata ti mostra dove si trovano varchi, scale, frammenti e uscita di questo livello:\n");
        stampa_celle_speciali(giocatore->livello);

    }else if(giocatore->zaino[indice] == walkie_talkie){
        printf("Il walkie-talkie ti permette di comunicare con gli altri giocatori.\nGli altri giocatori ti comunicano le loro posizioni attuali:\n");

        int altri_giocatori = 0;
        for(int i = 0; i < numero_giocatori; i++){
            if(giocatori[i] != NULL && giocatori[i] != giocatore &&
               giocatori[i]->livello != NULL){
                altri_giocatori++;

                printf("%s si trova al livello %d, posizione (%d, %d).\n",
                    giocatori[i]->nome,
                    conta_livelli(primo_livello) - conta_livelli(giocatori[i]->livello),
                    giocatori[i]->riga,
                    giocatori[i]->colonna);
            }
        }

        if(altri_giocatori == 0){
            printf("Non ci sono altri giocatori in gioco.\n");
        }
    }

    giocatore->zaino[indice] = nessun_oggetto;
    return 1;
}

/* Il giocatore sceglie un oggetto dello zaino e lo utilizza; l'oggetto
   viene rimosso dallo zaino. Si puo' usare anche durante un combattimento. */
static int utilizza_oggetto(struct Giocatore *giocatore){
    if(giocatore == NULL){
        return 0;
    }

    if(giocatore->zaino[0] == nessun_oggetto &&
       giocatore->zaino[1] == nessun_oggetto &&
       giocatore->zaino[2] == nessun_oggetto){
        printf("Il tuo zaino e' vuoto: non hai oggetti da utilizzare.\n");
        return 0;
    }

    mostra_zaino(giocatore);

    int slot = leggi_intero("Seleziona lo slot dell'oggetto da usare (1-3, 0 per annullare): ", 0, 3);
    if(slot == -1){
        printf("Lettura interrotta.\n");
        return 0;
    }

    if(slot == 0){
        printf("Nessun oggetto utilizzato.\n");
        return 0;
    }

    return usa_oggetto(giocatore, slot - 1);
}

/* Un'entita' nella cella del giocatore gli impedisce di spostarsi, di
   raccogliere oggetti e di registrare frammenti finche' non e' sconfitta.
   Eccezione: un giocatore con la torcia accesa puo' ignorare il sorridente.
   Restituisce 1 se l'entita' presente blocca il giocatore, 0 altrimenti. */
static int entita_blocca(struct Giocatore *giocatore){
    if(giocatore == NULL || giocatore->livello == NULL){
        return 0;
    }

    enum Tipo_entita entita =
        giocatore->livello->griglia[giocatore->riga][giocatore->colonna].entita;

    if(entita == nessuna_entita){
        return 0;
    }

    if(entita == sorridente && giocatore->turni_torcia > 0){
        return 0;
    }

    return 1;
}

/* Elimina un giocatore che ha perso tutta la sanita' mentale: libera la sua
   memoria e imposta a NULL il puntatore nell'array. Dopo la chiamata il
   puntatore "giocatore" non va piu' usato. */
static void elimina_giocatore(struct Giocatore *giocatore){
    for(int i = 0; i < numero_giocatori; i++){
        if(giocatori[i] == giocatore){
            printf("%s ha perso la sanita' mentale ed e' stato eliminato!\n", giocatore->nome);
            free(giocatore);
            giocatori[i] = NULL;
            return;
        }
    }
}

/* Cella corridoio priva di entita', scelta a caso, dove puo' fuggire
   un'entita' sconfitta (gli oggetti non contano). Va chiamata PRIMA di
   liberare la cella del giocatore: finche' l'entita' e' ancora li', la cella
   non puo' essere scelta e la fuga avviene davvero in un'altra cella. */
static struct Cella *trova_cella_fuga(struct Livello *livello){
    if(livello == NULL){
        return NULL;
    }

    int candidate = 0;
    for(int i = 0; i < RIGHE; i++){
        for(int j = 0; j < COLONNE; j++){
            if(livello->griglia[i][j].tipo == corridoio &&
               livello->griglia[i][j].entita == nessuna_entita){
                candidate++;
            }
        }
    }

    if(candidate == 0){
        return NULL;
    }

    int scelta = numero_casuale(0, candidate - 1);
    for(int i = 0; i < RIGHE; i++){
        for(int j = 0; j < COLONNE; j++){
            if(livello->griglia[i][j].tipo == corridoio &&
               livello->griglia[i][j].entita == nessuna_entita){
                if(scelta == 0){
                    return &livello->griglia[i][j];
                }
                scelta--;
            }
        }
    }

    return NULL;
}

/* Memorizza il nome del vincitore tra gli ultimi tre (copiandolo: le struct
   Giocatore vengono deallocate a fine partita). Il piu' recente e' in posizione 0. */
static void registra_vincitore(const char *nome){
    for(int i = 2; i > 0; i--){
        strcpy(ultimi_vincitori[i], ultimi_vincitori[i - 1]);
    }

    strncpy(ultimi_vincitori[0], nome, sizeof(ultimi_vincitori[0]) - 1);
    ultimi_vincitori[0][sizeof(ultimi_vincitori[0]) - 1] = '\0';

    if(numero_vincitori < 3){
        numero_vincitori++;
    }
}

/* Mappa stropicciata: elenca la posizione delle celle varco, scala,
   frammento e uscita del livello (e nient'altro). */
static void stampa_celle_speciali(struct Livello *livello){
    if(livello == NULL){
        return;
    }

    const enum Tipo_cella speciali[4] = {varco, scala, frammento, uscita};
    int trovate = 0;

    for(int k = 0; k < 4; k++){
        for(int i = 0; i < RIGHE; i++){
            for(int j = 0; j < COLONNE; j++){
                if(livello->griglia[i][j].tipo == speciali[k]){
                    printf("- %s in (%d, %d)\n", nomi_celle[speciali[k]], i, j);
                    trovate++;
                }
            }
        }
    }

    if(trovate == 0){
        printf("Non ci sono celle speciali in questo livello.\n");
    }
}

/* Combattimento contro l'entita' presente nella cella del giocatore.
   Procedura (scelta progettuale): si combatte a round, finche' l'entita' e'
   sconfitta o il giocatore perde tutta la sanita' mentale (unica eccezione:
   contro il sorridente il combattimento si interrompe se si accende una torcia).
   A ogni round il giocatore sceglie se attaccare o usare un oggetto.
   - Attacco: potenza = d20 + resistenza + fortuna/2; il colpo riesce se la
     potenza e' almeno pari alla forza dell'entita' oppure se il d20 vale 20
     (cosi' ogni tentativo ha probabilita' maggiore di zero, anche col custode).
   - Costo in sanita' mentale: ogni round costa il danno dell'entita' se il
     colpo fallisce, la meta' del danno (minimo 1) se riesce. */
static int combatti(struct Giocatore *giocatore){
    if(giocatore == NULL || giocatore->livello == NULL){
        return 0;
    }

    struct Cella *cella_corrente =
        &giocatore->livello->griglia[giocatore->riga][giocatore->colonna];

    enum Tipo_entita tipo_entita = cella_corrente->entita;

    int forza_entita = 0;
    int danno_entita = 0;

    switch(tipo_entita){
        case nessuna_entita:
            printf("Non c'e' nessuna entita' da combattere in questa cella.\n");
            return 0;

        case sorridente:
            if(giocatore->turni_torcia > 0){
                printf("Hai la torcia accesa: il Sorridente non puo' farti nulla e puoi ignorarlo.\n");
                return 0;
            }
            forza_entita = parametri[difficolta].forza_sorridente;
            danno_entita = parametri[difficolta].danno_sorridente;
            break;

        case segugio:
            forza_entita = parametri[difficolta].forza_segugio;
            danno_entita = parametri[difficolta].danno_segugio;
            break;

        case festaiolo:
            forza_entita = parametri[difficolta].forza_festaiolo;
            danno_entita = parametri[difficolta].danno_festaiolo;
            break;

        case custode:
            if(conta_frammenti(giocatore) < 3){
                printf("Non puoi affrontare il Custode: devi prima registrare tutti e 3 i frammenti!\n");
                return 0;
            }
            forza_entita = parametri[difficolta].forza_custode;
            danno_entita = parametri[difficolta].danno_custode;
            break;
    }

    const char *nome_entita = nomi_entita[tipo_entita];
    printf("\nInizia il combattimento contro: %s!\n", nome_entita);

    while(1){
        printf("\n--- COMBATTIMENTO: %s (forza %d) ---\n", nome_entita, forza_entita);
        printf("Sanita' mentale: %d\n", giocatore->sanita_mentale);
        printf("[1] Attacca\n[2] Usa un oggetto\n");

        int scelta = leggi_intero("Cosa fai? ", 1, 2);
        if(scelta == -1){
            printf("Lettura interrotta.\n");
            return 0;
        }

        if(scelta == 2){
            if(utilizza_oggetto(giocatore) &&
               tipo_entita == sorridente && giocatore->turni_torcia > 0){
                printf("La luce della torcia scaccia l'oscurita': il combattimento col Sorridente si interrompe.\n");
                return 1;
            }
            continue;
        }

        int dado = tira_dado(20);
        int potenza = dado + giocatore->resistenza + giocatore->fortuna / 2;
        printf("Tiri %d: la tua potenza di attacco e' %d.\n", dado, potenza);

        int colpo_riuscito = (dado == 20 || potenza >= forza_entita);

        int costo = danno_entita;
        if(colpo_riuscito){
            costo = danno_entita / 2;
            if(costo < 1){
                costo = 1;
            }
        }

        giocatore->sanita_mentale -= costo;
        if(giocatore->sanita_mentale <= 0){
            giocatore->sanita_mentale = 0;
            elimina_giocatore(giocatore);
            return 1;
        }

        printf("Perdi %d punti di sanita' mentale (te ne restano %d).\n",
               costo, giocatore->sanita_mentale);

        if(!colpo_riuscito){
            printf("Il colpo fallisce: %s resiste!\n", nome_entita);
            continue;
        }

        printf("Hai sconfitto: %s!\n", nome_entita);

        if(tipo_entita == custode){
            cella_corrente->entita = nessuna_entita;
            custode_sconfitto = 1;
            registra_vincitore(giocatore->nome);
            printf("%s ha sconfitto il Custode ed e' uscito dagli Sgabuzzini: ha vinto la partita!\n",
                   giocatore->nome);
            return 1;
        }

        /* Un'entita' sconfitta scompare con probabilita' 50%; altrimenti
           fugge in un'altra cella corridoio senza entita' del livello (se non
           ce ne sono, scompare comunque). La cella di fuga si sceglie prima di
           liberare la cella del giocatore. */
        int scompare = (numero_casuale(1, 100) <= 50);
        struct Cella *cella_fuga = NULL;
        if(!scompare){
            cella_fuga = trova_cella_fuga(giocatore->livello);
        }

        cella_corrente->entita = nessuna_entita;

        if(cella_fuga != NULL){
            cella_fuga->entita = tipo_entita;
            printf("%s fugge in un'altra cella del livello!\n", nome_entita);
        } else {
            printf("%s scompare definitivamente dalla mappa!\n", nome_entita);
        }

        printf("La tua cella e' libera: puoi proseguire il turno.\n");
        return 1;
    }
}

/* Mostra la posizione corrente e gestisce uno spostamento del giocatore. */
static int muovi_giocatore(struct Giocatore *giocatore) {
    if (giocatore == NULL || giocatore->livello == NULL) {
        return 0;
    }

    if (entita_blocca(giocatore)) {
        printf("C'e' un'entita' nella tua cella: sconfiggila con combatti() prima di spostarti.\n");
        return 0;
    }

    separatore();
    printf("                 POSIZIONE ATTUALE\n");
    separatore();

    int numero_livello = 0;
    struct Livello *corrente = primo_livello;
    while (corrente != NULL && corrente != giocatore->livello) {
        corrente = corrente->sotto;
        numero_livello++;
    }

    if (corrente == NULL) {
        printf("Errore: il livello del giocatore non appartiene alla mappa.\n");
        return 0;
    }

    printf("Livello: %d (%s)\n", numero_livello + 1,
           nomi_livelli[giocatore->livello->tipo]);
    printf("Riga: %d\n", giocatore->riga);
    printf("Colonna: %d\n", giocatore->colonna);

    printf("\n--- MOVIMENTO ---\n");
    printf("[1] Nord\n[2] Sud\n[3] Est\n[4] Ovest\n");

    int direzione = leggi_intero("Seleziona la direzione: ", 1, 4);
    if (direzione == -1) {
        printf("Lettura interrotta.\n");
        return 0;
    }

    int nuova_riga = giocatore->riga;
    int nuova_colonna = giocatore->colonna;

    switch (direzione) {
        case 1:
            nuova_riga = (giocatore->riga - 1 + RIGHE) % RIGHE;
            break;
        case 2:
            nuova_riga = (giocatore->riga + 1) % RIGHE;
            break;
        case 3:
            nuova_colonna = (giocatore->colonna + 1) % COLONNE;
            break;
        case 4:
            nuova_colonna = (giocatore->colonna - 1 + COLONNE) % COLONNE;
            break;
    }

    struct Cella *destinazione = &giocatore->livello->griglia[nuova_riga][nuova_colonna];
    if (destinazione->tipo == muro) {
        printf("Non puoi attraversare un muro!\n");
        return 0;
    }

    if (destinazione->tipo == uscita) {
        if (conta_frammenti(giocatore) < 3) {
            printf("Non puoi raggiungere l'uscita: ti mancano dei frammenti!\n");
            return 0;
        }
    }

    giocatore->riga = nuova_riga;
    giocatore->colonna = nuova_colonna;
    printf("%s si e' mosso a (%d, %d).\n", giocatore->nome,nuova_riga , nuova_colonna);


    /* Registra automaticamente il frammento, se presente nella cella raggiunta. */
    if(destinazione->tipo == frammento) {
        registra_frammento(giocatore);
    }
    return 1;
}

static int registra_frammento(struct Giocatore *giocatore) {
    if (giocatore == NULL || giocatore->livello == NULL) {
        return 0;
    }

    struct Cella *cella_corrente =
        &giocatore->livello->griglia[giocatore->riga][giocatore->colonna];

    if (cella_corrente->tipo != frammento) {
        printf("Non ti trovi su una cella contenente un frammento.\n");
        return 0;
    }

    if (entita_blocca(giocatore)) {
        printf("C'e' un'entita' nella tua cella: sconfiggila con combatti() prima di registrare il frammento.\n");
        return 0;
    }

    for (int i = 0; i < 3; i++) {
        if (giocatore->frammenti[i] == cella_corrente) {
            printf("%s ha già registrato questo frammento.\n", giocatore->nome);
            return 0;
        }
    }

    for (int i = 0; i < 3; i++) {
        if (giocatore->frammenti[i] == NULL) {
            giocatore->frammenti[i] = cella_corrente;
            printf("%s ha registrato un frammento!\n", giocatore->nome);
            return 1;
        }
    }

    printf("%s ha già registrato tutti e tre i frammenti.\n", giocatore->nome);
    return 0;
}


static int conta_frammenti(struct Giocatore *giocatore) {
    if (giocatore == NULL) {
        return 0;
    }

    int contatore = 0;

    for (int i = 0; i < 3; i++) {
        if (giocatore->frammenti[i] != NULL) {
            contatore++;
        }
    }

    return contatore;
}

static void mostra_giocatore(struct Giocatore *giocatore){
    if(giocatore == NULL || giocatore->livello == NULL){
        printf("Errore: giocatore non valido.\n");
        return;
    }

    separatore();
    printf("                 INFORMAZIONI GIOCATORE\n");
    separatore();

    printf("Nome: %s\n", giocatore->nome);
    printf("Sanita' mentale: %d\n", giocatore->sanita_mentale);
    printf("Fortuna: %d\n", giocatore->fortuna);
    printf("Resistenza: %d\n", giocatore->resistenza);
    printf("Livello corrente: %s\n", nomi_livelli[giocatore->livello->tipo]);
    printf("Posizione: (%d, %d)\n", giocatore->riga, giocatore->colonna);
    printf("Turni torcia rimanenti: %d\n", giocatore->turni_torcia);

    int frammenti_registrati = conta_frammenti(giocatore);
    printf("Frammenti registrati: %d/3\n", frammenti_registrati);

    separatore();
    mostra_zaino(giocatore);
}

/* Legenda dei simboli usati da simbolo_cella(), per la visuale del giocatore */
static void stampa_legenda_zona(void){
    printf("Legenda: . corridoio, # muro, V varco, S scala, F frammento, U uscita\n");
    printf("Entita': R sorridente, G segugio, P festaiolo, C custode\n\n");
}

static void mostra_zona(struct Giocatore *giocatore){
    if(giocatore == NULL || giocatore->livello == NULL){
        printf("Errore: giocatore non valido.\n");
        return;
    }

    int riga = giocatore->riga;
    int colonna = giocatore->colonna;

    separatore();
    printf("                 INFORMAZIONI ZONA\n");
    separatore();

    stampa_legenda_zona();

    if(giocatore->turni_torcia > 0){
        // Torcia accesa: visualizzo un'area 5x5 attorno al giocatore.

        for(int i = riga - 2; i <= riga + 2; i++){
            for(int j = colonna - 2; j <= colonna + 2; j++){

                // Gestione dei bordi della mappa toroidale.
                int r = (i % RIGHE + RIGHE) % RIGHE;
                int c = (j % COLONNE + COLONNE) % COLONNE;

                struct Cella cella_corrente = giocatore->livello->griglia[r][c];

                printf("%c ", simbolo_cella(&cella_corrente));
            }

            printf("\n");
        }

    } else {
        // Torcia spenta: visualizzo un'area 3x3 attorno al giocatore.
        for(int i = riga - 1; i <= riga + 1; i++){
            for(int j = colonna - 1; j <= colonna + 1; j++){

                // Gestione dei bordi della mappa toroidale.
                int r = (i % RIGHE + RIGHE) % RIGHE;
                int c = (j % COLONNE + COLONNE) % COLONNE;

                struct Cella cella_corrente = giocatore->livello->griglia[r][c];

                printf("%c ", simbolo_cella(&cella_corrente));
            }

            printf("\n");
        }
    }

    // Informazioni sulla cella occupata dal giocatore.
    struct Cella *cella_corrente = &giocatore->livello->griglia[riga][colonna];

    printf("\nInformazioni sulla cella corrente:\n");
    printf("Tipo cella: %s\n", nomi_celle[cella_corrente->tipo]);
    printf("Entita': %s\n", nomi_entita[cella_corrente->entita]);
    printf("Oggetto: %s\n", nomi_oggetti[cella_corrente->oggetto]);

    separatore();

}


/* Separa visivamente le schermate del programma. */
static void separatore(void) {
    printf("\n--------------------------------------------------\n");
}

/* Svuota stdin fino al termine della riga. */
static void svuota_buffer(void) {
    int carattere;
    while ((carattere = getchar()) != '\n' && carattere != EOF) {
        /* Scarto i caratteri residui. */
    }
}

/* Legge un intero valido nell'intervallo richiesto; -1 indica EOF. */
static int leggi_intero(const char *messaggio, int min, int max) {
    char input[100];

    while (1) {
        printf("%s", messaggio);
        if (fgets(input, sizeof(input), stdin) == NULL) {
            return -1;
        }

        if (strchr(input, '\n') == NULL && !feof(stdin)) {
            svuota_buffer();
            printf("Input troppo lungo.\n");
            continue;
        }

        errno = 0;
        char *fine;
        long valore = strtol(input, &fine, 10);
        while (isspace((unsigned char)*fine)) {
            fine++;
        }

        if (fine == input || *fine != '\0' || errno == ERANGE ||
            valore < min || valore > max) {
            printf("Inserimento non valido. Inserisci un numero tra %d e %d.\n",
                   min, max);
            continue;
        }

        return (int)valore;
    }
}

/* Restituisce un intero casuale nell'intervallo inclusivo [min, max]. */
static int numero_casuale(int min, int max) {
    if (min > max) {
        return -1;
    }
    return rand() % (max - min + 1) + min;
}

/* Simula il lancio di un dado con il numero di facce specificato. */
static int tira_dado(int facce) {
    if (facce <= 0) {
        return -1;
    }
    return numero_casuale(1, facce);
}

/* Estrae un evento con probabilità percentuale indicata. */
static int evento(int percentuale) {
    if (percentuale < 0 || percentuale > 100) {
        return -1;
    }
    return numero_casuale(1, 100) <= percentuale ? 1 : 0;
}

/* Riporta il valore nell'intervallo inclusivo [min, max]. */
static int limita(int valore, int min, int max) {
    if (min > max) {
        return valore;
    }
    if (valore < min) {
        return min;
    }
    if (valore > max) {
        return max;
    }
    return valore;
}

/* Libera tutti i giocatori e azzera i relativi puntatori. */
static void libera_giocatori(void) {
    for (int i = 0; i < 4; i++) {
        free(giocatori[i]);
        giocatori[i] = NULL;
    }
    numero_giocatori = 0;
}

/* Termina la partita e rilascia tutta la memoria posseduta dal gioco. */
void termina_gioco(void) {
    libera_giocatori();
    libera_lista(&primo_livello);
    gioco_impostato = 0;
    printf("\nGrazie per aver giocato a Sgabuzzini!\n");
}

/* Visualizza i crediti del progetto. */
void crediti(void) {
    separatore();
    printf("                 CREDITI\n");
    separatore();
    printf("Sgabuzzini - Progetto di Programmazione Procedurale\n");
    printf("Realizzato da Andrea Bucigno.\n");
    separatore();

    printf("Vincitori delle ultime partite (dalla piu' recente):\n");
    if (numero_vincitori == 0) {
        printf("  Nessuna partita e' stata ancora vinta.\n");
    } else {
        for (int i = 0; i < numero_vincitori; i++) {
            printf("  %d. %s\n", i + 1, ultimi_vincitori[i]);
        }
    }
    separatore();
    printf("Livello piu' profondo raggiunto: %d\n",livello_piu_profondo);
    separatore();
}