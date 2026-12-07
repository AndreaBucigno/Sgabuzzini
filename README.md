# Sgabuzzini

Progetto finale di Programmazione Procedurale con Laboratorio, a.a. 2026/2027.

**Nome:** Andrea

**Cognome:** Bucigno

**Matricola:** *403798*

## Compilazione ed esecuzione

```
gcc -c main.c -std=c11 -Wall
gcc -c gamelib.c -std=c11 -Wall
gcc -o gioco main.o gamelib.o
./gioco
```

## Struttura del progetto

- `main.c`: contiene solo `main()`, che mostra il menu principale (imposta gioco, gioca, termina gioco, crediti) e inizializza il generatore di numeri casuali.
- `gamelib.c`: contiene la logica del gioco. Tutte le funzioni e le variabili globali sono `static`, tranne `imposta_gioco()`, `gioca()`, `termina_gioco()` e `crediti()`.
- `gamelib.h`: contiene le costanti `RIGHE` e `COLONNE`, i tipi `enum` e le `struct` (`Giocatore`, `Livello`, `Cella`) e le dichiarazioni delle quattro funzioni pubbliche.

## Scelte progettuali

### Lettura dell'input

Ogni lettura da tastiera passa da funzioni di supporto, per non ripetere i controlli.

- `leggi_intero()` legge una riga con `fgets()`, la converte con `strtol()` e accetta solo un numero compreso nell'intervallo richiesto. Rifiuta lettere, numeri seguiti da altri caratteri, righe troppo lunghe e numeri fuori intervallo, e richiede l'inserimento.
- `svuota_buffer()` scarta i caratteri rimasti nel buffer. Viene usata anche dopo la lettura del nome: un nome più lungo di 39 caratteri viene troncato e il resto non finisce nella lettura successiva.
- Il nome del giocatore si legge con `fgets()`, quindi può contenere spazi.

### Difficoltà

I parametri delle tre difficoltà (probabilità di muri, entità e oggetti, ronzio dei neon, sanità recuperata con il latte di mandorla) sono raccolti in un array di `struct Parametri_di_difficolta` e coincidono con quelli della Tabella 1 della traccia. Per modificarli basta cambiare l'array. Le probabilità delle tre entità sommano sempre 100 per ogni difficoltà.

### Generazione della mappa

`genera_mappa()` elimina i livelli precedenti e ne crea 6 (`NUMERO_LIVELLI`), ognuno con un tipo scelto a caso. Poi, nell'ordine:

1. **Muri**: solo sui pilastri (riga e colonna dispari), con la probabilità della difficoltà. Gli altri pilastri restano corridoio.
2. **Celle speciali**: un varco in ogni livello tranne l'ultimo, una scala in ogni livello tranne il primo, un frammento in 3 livelli diversi estratti a caso, l'uscita con il custode nell'ultimo livello. Ogni cella speciale si ottiene trasformando un corridoio libero scelto a caso (`trova_cella_libera()` e `piazza_cella()`), quindi due celle speciali non si sovrappongono mai. La cella (0,0) del primo livello non viene mai scelta.
3. **Entità e oggetti**: sulle sole celle corridoio, con due estrazioni indipendenti, quindi una cella può avere entrambi. La cella (0,0) del primo livello non riceve entità. Il tipo di entità e di oggetto si sceglie confrontando un numero da 1 a 100 con soglie cumulative (`genera_entita()` e `genera_oggetto()`).

Se una fase fallisce, la lista viene deallocata e la funzione restituisce 0.

### Lista dei livelli

La mappa è una lista doppiamente collegata di `struct Livello`, con puntatore globale e statico `primo_livello`. Le operazioni sulla lista (`inserisci_nodo()`, `elimina_nodo()`, `libera_lista()`, `conta_livelli()`) ricevono il doppio puntatore `struct Livello **testa`, perché possono cambiare la testa. I nomi `inserisci_livello()` e `cancella_livello()` sono riservati alle funzioni del menu del game master, che chiederanno la posizione all'utente.

### Rappresentazione della mappa

`simbolo_cella()` restituisce il carattere da stampare per una cella; l'entità ha la precedenza sul tipo di cella.

| Simbolo | Significato |
|---|---|
| `.` | corridoio |
| `#` | muro |
| `V` | varco |
| `S` | scala |
| `F` | frammento |
| `U` | uscita |
| `R` | sorridente |
| `G` | segugio |
| `P` | festaiolo |
| `C` | custode (si trova sulla cella uscita, quindi la copre) |

Gli oggetti non vengono disegnati nella mappa. Gli stessi simboli verranno usati da `stampa_zona()`.

## Stato di avanzamento

*(Sezione da rimuovere a fine progetto.)*

**Fatto**
- Menu principale.
- Impostazione dei giocatori (nome, dadi, specializzazione, Viandante) e della difficoltà.
- Generazione completa della mappa e `stampa_mappa()`.
- Operazioni sulla lista dei livelli (inserimento, eliminazione, deallocazione).

**Da fare**
- Menu del game master (inserimento e cancellazione di livelli, modifica di una cella, stampa di un livello, chiusura della mappa con controllo dei vincoli).
- Fase di gioco: turni, movimenti, entità, combattimento, oggetti, frammenti.
- `termina_gioco()` e `crediti()`.