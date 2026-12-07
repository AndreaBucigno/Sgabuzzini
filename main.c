
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <ctype.h>
#include "gamelib.h"

int main(void) {
    int scelta = 0;
    int fine = 0; // variabile che consente il ciclo (0 per entrare nel ciclo != 0 per uscire)
    char input[100];
    char *fine_conversione;
    long numero;

    srand((unsigned)time(NULL)); // Inizializzo il generatore di numeri casuali

    do {
        printf("╔═══════════════════════════════╗\n");
        printf("║             MENU              ║\n");
        printf("╠═══════════════════════════════╣\n");
        printf("║  • [1] Imposta Gioco          ║\n");
        printf("║  • [2] Gioca                  ║\n");
        printf("║  • [3] Termina Gioco          ║\n");
        printf("║  • [4] Visualizza Crediti     ║\n");
        printf("╚═══════════════════════════════╝\n");

        printf("\nInserisci l'opzione: ");

        // Leggo l'intera riga inserita dall'utente
        if (fgets(input, sizeof(input), stdin) == NULL) {
            printf("\nFine dell'input.\n");
            break;
        }

        // Converto la stringa inserita in un numero intero
        numero = strtol(input, &fine_conversione, 10);

        // Controllo che la stringa contenga effettivamente un numero
        if (fine_conversione == input) {
            printf("Input non valido!\n");
            continue;
        }

        // Ignoro eventuali spazi o tabulazioni dopo il numero
        while (isspace((unsigned char)*fine_conversione)) {
            fine_conversione++;
        }

        // Controllo che dopo il numero non siano presenti altri caratteri
        if (*fine_conversione != '\0') {
            printf("Input non valido!\n");
            continue;
        }

        // Verifico che il numero inserito corrisponda a una voce del menu
        if (numero < 1 || numero > 4) {
            printf("Scelta non valida!\n");
            continue;
        }

        // Converto il numero in int per utilizzarlo nello switch
        scelta = (int)numero;

        switch (scelta) {
            case 1:
                imposta_gioco();
                break;

            case 2:
                gioca();
                break;

            case 3:
                termina_gioco();
                fine = 1;
                break;

            case 4:
                crediti();
                break;
        }

    } while (fine == 0);

    return 0; 
}
