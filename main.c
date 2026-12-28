#include <stdio.h>
#include "types.h"
#include "interface.h"
#include "fichiers.h"
#include "console.h"

/*
 * StockFacile - application de gestion de boutique.
 * Ordre : charger les donnees, lancer l'interface, enregistrer, liberer.
 */
int main(void)
{
    Donnees donnees = {0};
    int code;

    /* 1. Chargement des donnees enregistrees lors des lancements precedents */
    code = chargerDonnees(&donnees);
    if (code != FICHIERS_OK)
    {
        printf("ERREUR : %s\n", messageErreurFichiers(code));
        printf("Dossier : %s\n", cheminDonnees());
        printf("Les fichiers existants n'ont pas ete modifies.\n");
        attendreEntree(NULL);
        return 1;
    }

    /* 2. Interface (connexion, menus) */
    lancerInterface(&donnees);

    /* 3. Enregistrement final et liberation de la memoire */
    code = enregistrerDonnees(&donnees);
    if (code != FICHIERS_OK)
        printf("ATTENTION : %s\n", messageErreurFichiers(code));
    libererDonnees(&donnees);

    printf("\nFermeture de StockFacile.\n");
    return 0;
}
