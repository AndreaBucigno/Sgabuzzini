# Sgabuzzini

Progetto finale di Programmazione Procedurale con Laboratorio, anno accademico 2026/2027.

**Nome:** Andrea  
**Cognome:** Bucigno  
**Matricola:** 403798

## Compilazione ed esecuzione

Per compilare il progetto con GCC:

```bash
gcc -std=c11 -Wall -Wextra main.c gamelib.c -o sgabuzzini
```

Per avviare il gioco:

```bash
./sgabuzzini
```

## Struttura del progetto

- `main.c`: contiene la funzione `main()`, che mostra il menu principale e inizializza il generatore di numeri casuali.
- `gamelib.c`: contiene la logica del gioco, le funzioni di gestione della mappa, dei giocatori, delle entità e delle meccaniche di gioco. Le funzioni e le variabili interne sono dichiarate `static`, ad eccezione delle funzioni pubbliche.
- `gamelib.h`: contiene le costanti, i tipi `enum`, le strutture (`Giocatore`, `Livello`, `Cella`) e le dichiarazioni delle funzioni pubbliche.

## Scelte progettuali

### Lettura dell'input

Le letture da tastiera vengono gestite attraverso funzioni di supporto, per centralizzare i controlli ed evitare di ripetere il codice.

- `leggi_intero()` legge una riga tramite `fgets()`, la converte con `strtol()` e verifica che il valore sia compreso nell'intervallo richiesto. Rifiuta caratteri non numerici, numeri seguiti da altri caratteri, righe troppo lunghe e valori fuori intervallo.
- `svuota_buffer()` elimina i caratteri eventualmente rimasti nel buffer. Viene utilizzata anche dopo la lettura del nome, per evitare che eventuali caratteri in eccesso interferiscano con gli input successivi.
- Il nome del giocatore viene letto con `fgets()`, consentendo l'inserimento di nomi contenenti spazi.

La funzione `leggi_intero()` restituisce `-1` in caso di fine dell'input (EOF), permettendo di interrompere correttamente le operazioni in corso.

### Difficoltà

I parametri delle tre difficoltà (`visitatore`, `smarrito` e `incubo`) sono raccolti in un array di strutture `Parametri_di_difficolta`.

```c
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
    /* Parametri di combattimento: forza delle entita'. */
    int forza_sorridente; 
    int forza_segugio;
    int forza_festaiolo;
    int forza_custode;
    /* Danno inflitto da ciascuna entita', in base alla difficolta'. */
    int danno_sorridente;
    int danno_segugio;
    int danno_festaiolo;
    int danno_custode;
};
```
I valori dell'array seguente corrispondono a quelli previsti dalla Tabella 1 della traccia. Ogni riga rappresenta, nell'ordine, le difficolta' Visitatore, Smarrito e Incubo:
```c
static const struct Parametri_di_difficolta parametri[3] = {
    {30, 10, 50, 30, 20, 30, 0, 1, 40, 15, 17, 19, 21, 5, 8, 15, 20}, /* Visitatore */
    {60, 20, 40, 35, 25, 20, 1, 1, 30, 17, 19, 21, 23, 8, 12, 18, 25}, /* Smarrito */
    {90, 30, 30, 40, 30, 10, 1, 2, 20, 19, 21, 23, 25,10, 15, 22, 30} /* Incubo */
};
```

I parametri comprendono le probabilità di generazione di muri, entità e oggetti, il danno causato dalle entità, la loro forza, il ronzio dei neon e il recupero di sanità mentale ottenuto utilizzando il latte di mandorla.

I valori sono definiti in un unico punto del programma e possono essere modificati senza intervenire direttamente sulle funzioni che li utilizzano.

### Generazione della mappa

La mappa viene rappresentata tramite una lista doppiamente collegata di livelli. `genera_mappa()` elimina eventuali livelli precedenti e ne genera sei (`NUMERO_LIVELLI`), assegnando a ciascuno un tipo casuale.

La generazione avviene in più fasi:

1. **Muri:** vengono generati esclusivamente sui pilastri, cioè nelle celle con riga e colonna dispari, secondo le probabilità definite dalla difficoltà selezionata.
2. **Celle speciali:** vengono posizionati i varchi, le scale, i tre frammenti e l'uscita con il custode. Ogni cella speciale viene collocata trasformando un corridoio libero scelto casualmente. La posizione iniziale `(0,0)` del primo livello viene esclusa.
3. **Entità e oggetti:** vengono distribuiti sulle celle di tipo corridoio attraverso estrazioni casuali indipendenti. Di conseguenza, una cella può contenere contemporaneamente un'entità e un oggetto.

La scelta del tipo di entità e di oggetto avviene confrontando un numero casuale compreso tra 1 e 100 con le soglie cumulative definite nelle funzioni dedicate.

In caso di errore durante la generazione, la lista dei livelli viene deallocata e la funzione restituisce un valore che segnala il fallimento.

### Lista dei livelli

La mappa è organizzata come una lista doppiamente collegata di strutture `Livello`, con puntatore globale e statico `primo_livello`.

Le operazioni di inserimento, eliminazione, deallocazione e conteggio dei nodi sono gestite da funzioni di supporto. Le funzioni che possono modificare la testa della lista ricevono un doppio puntatore (`struct Livello **`).

Le funzioni `inserisci_livello()` e `cancella_livello()` sono invece dedicate alle operazioni richieste dal menu del Game Master.

Durante l'inserimento di un livello, i collegamenti vengono aggiornati automaticamente: un livello inserito in testa non necessita di una scala, mentre un livello inserito in coda non necessita di un varco. In questo modo vengono mantenuti i collegamenti coerenti tra i livelli adiacenti.

### Validazione della mappa

Prima di avviare una partita, la funzione `chiudi_mappa()` verifica che la mappa rispetti i vincoli richiesti.

Tra i controlli effettuati:

- Presenza di almeno sei livelli.
- Posizione iniziale libera e di tipo corridoio.
- Presenza di esattamente tre frammenti, con al massimo un frammento per livello.
- Presenza di una sola uscita, collocata nell'ultimo livello.
- Presenza di un solo custode, posizionato sulla cella dell'uscita.
- Numero e posizione corretti di varchi e scale.
- Posizionamento dei muri esclusivamente sui pilastri.
- Assenza di entità e oggetti nelle celle occupate dai muri.

La funzione controlla i vincoli e stampa l'elenco di quelli non rispettati, consentendo al Game Master di correggere la mappa senza uscire dal menu.

### Rappresentazione della mappa

La funzione `simbolo_cella()` restituisce il carattere da visualizzare per ogni cella. Se è presente un'entità, il suo simbolo ha la precedenza rispetto al tipo della cella.

| Simbolo | Significato |
|---|---|
| `.` | Corridoio |
| `#` | Muro |
| `V` | Varco |
| `S` | Scala |
| `F` | Frammento |
| `U` | Uscita |
| `R` | Sorridente |
| `G` | Segugio |
| `P` | Festaiolo |
| `C` | Custode |

Il custode si trova sulla cella dell'uscita e ne copre il simbolo. Gli oggetti vengono rappresentati separatamente, attraverso una mappa dedicata, per rendere più leggibile la visualizzazione del livello.

## Gestione della partita

### Giocatori

È possibile configurare da uno a quattro giocatori. Per ciascun giocatore vengono richiesti il nome e la specializzazione. Dopo aver configurato tutti i giocatori, viene selezionata una difficoltà comune all'intera partita.

Le statistiche iniziali di resistenza e fortuna vengono generate con un dado a venti facce. Le specializzazioni permettono di modificare i valori iniziali, mantenendoli comunque nell'intervallo consentito. La specializzazione Viandante può essere scelta da un solo giocatore.

Ogni giocatore dispone inoltre di:
- 100 punti di sanità mentale iniziali.
- Uno zaino con tre slot.
- Un insieme di frammenti raccolti.
- Un eventuale effetto della torcia, espresso in turni rimanenti.

### Turni e movimento

La partita procede a round. All'inizio di ogni round viene stabilito casualmente l'ordine in cui i giocatori effettuano il proprio turno.

Durante il turno, il giocatore può consultare le proprie statistiche, osservare la zona, gestire lo zaino, raccogliere oggetti, registrare frammenti, utilizzare oggetti e affrontare le entità.

Le azioni di movimento comprendono:
- Spostamento all'interno del livello.
- Attraversamento di un varco per scendere al livello successivo.
- Risalita tramite una scala.
- Sprofondamento, che permette di tentare una discesa attraverso il pavimento.

È consentita una sola azione di movimento per turno. Le altre operazioni possono essere effettuate prima di passare il turno.

Al termine del round, le entità effettuano i propri movimenti. Il loro comportamento dipende dal tipo di entità e dai parametri della difficoltà selezionata.

### Sanità mentale

La sanità mentale diminuisce a causa degli effetti ambientali e degli scontri con le entità.

All'inizio del turno viene applicata la perdita causata dal ronzio dei neon, secondo i parametri della difficoltà. Alcuni oggetti permettono di recuperare sanità mentale.

Quando la sanità mentale raggiunge zero, il giocatore viene eliminato dalla partita.

### Entità e combattimento

Le entità presenti nella mappa possono ostacolare o danneggiare i giocatori.

Il movimento delle entità viene gestito alla fine di ogni round: quelle che inseguono i giocatori cercano di avvicinarsi al giocatore più vicino presente nello stesso livello. Il custode rimane invece a guardia dell'uscita.

Per ogni attacco viene lanciato un dado a venti facce. La potenza di attacco è calcolata sommando al risultato del dado la resistenza del giocatore e la metà della sua fortuna:

```text
Potenza = D20 + resistenza + fortuna / 2
```

Il colpo riesce se la potenza raggiunge o supera la forza dell'entità. Un risultato naturale di 20 garantisce comunque il successo, indipendentemente dalla potenza calcolata.

Ogni tentativo comporta una perdita di sanità mentale: in caso di fallimento viene sottratto il danno completo previsto per l'entità; in caso di successo viene sottratta la metà del danno, con un minimo di un punto. Se la sanità mentale raggiunge zero, il giocatore viene eliminato.

Quando un'entità diversa dal Custode viene sconfitta, ha il 50% di probabilità di scomparire; altrimenti fugge in un'altra cella libera del livello. Se non è disponibile una cella di fuga, scompare comunque. Se la torcia è accesa, il Sorridente non può danneggiare il giocatore e il combattimento può essere interrotto. Il Custode può essere affrontato soltanto dopo aver registrato tutti e tre i frammenti.

La sconfitta del Custode consente di completare la partita e registra il nome del vincitore.

### Oggetti e inventario

Ogni giocatore dispone di uno zaino con tre slot. Non è possibile raccogliere un oggetto se lo zaino è pieno o se nella cella è presente un'entità.

Gli oggetti disponibili sono:

| Oggetto | Effetto |
|---|---|
| Latte di mandorla | Recupera sanità mentale, secondo la difficoltà selezionata. |
| Torcia | Permette di affrontare il Sorridente e rimane attiva per un numero limitato di turni. |
| Walkie-talkie | Mostra la posizione degli altri giocatori. |
| Mappa stropicciata | Mostra le celle speciali del livello corrente. |

Gli oggetti possono essere utilizzati selezionando lo slot corrispondente dello zaino. Dopo l'utilizzo, vengono rimossi dall'inventario.

### Frammenti

Per completare la raccolta è necessario trovare e registrare tutti e tre i frammenti presenti nella mappa.

La registrazione avviene automaticamente quando il giocatore entra in una cella contenente un frammento. È inoltre disponibile un'azione dedicata che permette di registrarlo manualmente quando si trova sulla cella corretta.

Il programma impedisce di registrare più volte lo stesso frammento.

## Informazioni e crediti

La funzione `mostra_giocatore()` visualizza le informazioni del giocatore, comprese le statistiche, la posizione, i frammenti raccolti e i turni residui della torcia.

La funzione `mostra_zona()` permette di visualizzare la zona circostante al giocatore, mentre le funzioni dedicate allo zaino e alla mappa degli oggetti consentono di consultare le informazioni necessarie durante la partita.

La sezione Crediti mostra i vincitori delle ultime partite e il livello più profondo raggiunto.

## Gestione della memoria

Le strutture allocate dinamicamente vengono liberate attraverso funzioni dedicate.

La deallocazione dei giocatori e della lista dei livelli viene effettuata quando necessario, ad esempio durante una nuova impostazione della partita o alla sua conclusione.

In caso di interruzione dell'input, il programma gestisce l'uscita dalle operazioni in corso e libera le risorse allocate, evitando di proseguire con un turno incompleto.