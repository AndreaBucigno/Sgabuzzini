#ifndef GAMELIB_H 
#define GAMELIB_H

#define RIGHE 6
#define COLONNE 6

enum Difficolta{
    visitatore,
    smarrito,
    incubo
};

enum Tipo_livello{
    atrio_giallo,
    magazzino,
    tubature,
    piscine,
    parcheggio,
    uffici,
    fuggi_fuggi
};

enum Tipo_cella{
    corridoio,
    muro,
    varco,
    scala,
    frammento,
    uscita
};

enum Tipo_entita{
    nessuna_entita,
    sorridente,
    segugio,
    festaiolo,
    custode
};

enum Tipo_oggetto{
    nessun_oggetto,
    latte_di_mandorla,
    torcia,
    walkie_talkie,
    mappa_stropicciata
};

struct Cella {
    enum Tipo_cella tipo;
    enum Tipo_entita entita;
    enum Tipo_oggetto oggetto;
};

struct Livello{
    enum Tipo_livello tipo;
    struct Cella griglia[RIGHE][COLONNE];
    struct Livello *sopra;
    struct Livello *sotto;
};

struct Giocatore{
    char nome[40];
    struct Livello *livello;
    int riga;
    int colonna;
    int sanita_mentale;
    int resistenza;
    int fortuna;
    enum Tipo_oggetto zaino[3];
    struct Cella *frammenti[3];
    int turni_torcia;
};
//NB per le prossime volte void funzione() non specifica esplicitamente che la funzione non riceve parametri. Scrivere void funzione(void) lo dichiara chiaramente.
void imposta_gioco(void);
void gioca(void);
void termina_gioco(void);
void crediti(void);

#endif