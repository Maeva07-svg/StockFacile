#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "authentification.h"
#include "console.h"
#include "fichiers.h"

/*
 * BANC D'ESSAI temporaire du module d'authentification.
 * Il sera remplace par l'interface : les fonctions du module ne font
 * aucun affichage, tout ce qui s'affiche ici vient de ce fichier.
 */

static int creerCompte(Donnees *donnees, const Utilisateur *connecte)
{
    char identifiant[TAILLE_IDENTIFIANT];
    char mdp[TAILLE_MOT_DE_PASSE];
    char confirmation[TAILLE_MOT_DE_PASSE];
    int role;
    int code;

    printf("\n===== CREATION DE COMPTE =====\n");
    saisirTexte("Identifiant : ", identifiant, sizeof(identifiant));
    saisirMotDePasse("Mot de passe (TAB = voir/masquer) : ", mdp, sizeof(mdp));
    saisirMotDePasse("Confirmer le mot de passe : ", confirmation, sizeof(confirmation));

    if (strcmp(mdp, confirmation) != 0)
    {
        printf("Les mots de passe ne correspondent pas.\n");
        return 0;
    }
    if (saisirEntier("Role (0 = GERANT, 1 = VENDEUR) : ", &role) != 1)
    {
        printf("Role invalide.\n");
        return 0;
    }

    code = creerUtilisateur(donnees, estConnecte(connecte) ? connecte : NULL,
                            identifiant, mdp, (Role)role);
    printf("%s\n", messageErreurAuth(code));
    return code == AUTH_OK;
}

static void seConnecter(const Donnees *donnees, Utilisateur *connecte)
{
    char identifiant[TAILLE_IDENTIFIANT];
    char mdp[TAILLE_MOT_DE_PASSE];
    int code;

    printf("\n===== CONNEXION =====\n");
    saisirTexte("Identifiant : ", identifiant, sizeof(identifiant));
    saisirMotDePasse("Mot de passe (TAB = voir/masquer) : ", mdp, sizeof(mdp));

    code = connexion(donnees, identifiant, mdp, connecte);
    printf("%s\n", messageErreurAuth(code));
    if (code == AUTH_OK)
        printf("Bienvenue, %s.\n",
               connecte->role == ROLE_GERANT ? "Gerant" : "Vendeur");
}

/* Enregistre les donnees et affiche un message si ca echoue */
static void sauvegarder(const Donnees *donnees)
{
    int code = enregistrerDonnees(donnees);
    if (code != FICHIERS_OK)
        printf("ATTENTION : %s\n", messageErreurFichiers(code));
}

static void listerComptes(const Donnees *donnees)
{
    int i;

    printf("\n===== LISTE DES UTILISATEURS =====\n");
    for (i = 0; i < donnees->nbUtilisateurs; i++)
    {
        const Utilisateur *u = &donnees->utilisateurs[i];
        printf("ID %d | %s | %s | %s | empreinte %08lx\n",
               u->id, u->identifiant,
               u->role == ROLE_GERANT ? "Gerant" : "Vendeur",
               u->actif ? "Actif" : "Desactive",
               u->hashMotDePasse);
    }
}

int main(void)
{
    Donnees donnees = {0};
    Utilisateur connecte = {0};
    int choix;
    int code;

    /* Chargement des donnees enregistrees lors des lancements precedents */
    code = chargerDonnees(&donnees);
    if (code != FICHIERS_OK)
    {
        printf("ERREUR : %s\n", messageErreurFichiers(code));
        printf("Dossier : %s\n", cheminDonnees());
        printf("Les fichiers existants n'ont pas ete modifies.\n");
        attendreEntree(NULL);
        return 1;
    }
    printf("Donnees chargees : %d utilisateur(s).\n", donnees.nbUtilisateurs);
    printf("Dossier des donnees : %s\n", cheminDonnees());
    attendreEntree(NULL);

    do
    {
        effacerEcran();
        printf("===== STOCKFACILE (banc d'essai) =====\n");
        if (estConnecte(&connecte))
            printf("Connecte : %s (%s)\n", connecte.identifiant,
                   connecte.role == ROLE_GERANT ? "Gerant" : "Vendeur");
        else
            printf("Non connecte\n");
        printf("\n");
        printf("1. Creer un compte\n");
        printf("2. Se connecter\n");
        printf("3. Se deconnecter\n");
        printf("4. Afficher les utilisateurs\n");
        printf("0. Quitter\n");

        if (saisirEntier("Votre choix : ", &choix) != 1)
        {
            printf("Choix invalide.\n");
            attendreEntree(NULL);
            choix = -1;
            continue;
        }

        switch (choix)
        {
            case 1:
                if (creerCompte(&donnees, &connecte))
                    sauvegarder(&donnees);
                break;
            case 2:
                if (estConnecte(&connecte))
                    printf("Un utilisateur est deja connecte.\n");
                else
                    seConnecter(&donnees, &connecte);
                break;
            case 3:
                if (estConnecte(&connecte))
                {
                    deconnexion(&connecte);
                    printf("Deconnexion reussie.\n");
                }
                else
                    printf("Aucune session ouverte.\n");
                break;
            case 4:
                listerComptes(&donnees);
                break;
            case 0:
                printf("Fermeture de StockFacile.\n");
                break;
            default:
                printf("Choix invalide.\n");
        }

        /* Laisser lire le resultat, puis l'ecran sera efface au tour suivant */
        if (choix != 0)
            attendreEntree(NULL);
    } while (choix != 0);

    sauvegarder(&donnees);
    libererDonnees(&donnees);
    return 0;
}
