#include <stdio.h>
#include <string.h>
#include "interface.h"
#include "authentification.h"
#include "identifiants.h"
#include "console.h"
#include "fichiers.h"

#define NB_ESSAIS_MAX 3

/* Retours des ecrans de saisie */
#define ECRAN_ANNULE   0
#define ECRAN_REUSSI   1
#define ECRAN_ECHEC   -1   /* trop d'essais rates : fermeture de l'application */

/* ------------------------------------------------------------------ */
/* Outils d'affichage                                                  */
/* ------------------------------------------------------------------ */
static const char *libelleRole(Role role)
{
    return (role == ROLE_GERANT) ? "Gerant" : "Vendeur";
}

/* Efface l'ecran et affiche un titre encadre */
static void afficherTitre(const char *titre)
{
    effacerEcran();
    printf("==========================================\n");
    printf("  %s\n", titre);
    printf("==========================================\n\n");
}

/* Enregistre les donnees ; previent l'utilisateur si ca echoue */
static void sauvegarder(const Donnees *donnees)
{
    int code = enregistrerDonnees(donnees);

    if (code != FICHIERS_OK)
        printf("ATTENTION : %s\n", messageErreurFichiers(code));
}

/* Affiche l'identifiant et le code de recuperation a noter */
static void afficherInformationsCompte(const char *identifiant, const char *code)
{
    printf("\n------------------------------------------\n");
    printf("  Identifiant          : %s\n", identifiant);
    printf("  Code de recuperation : %s\n", code);
    printf("------------------------------------------\n");
    printf("IMPORTANT : notez ces deux informations.\n");
    printf("Le code de recuperation ne sera plus jamais\n");
    printf("affiche. Il permet de choisir un nouveau mot\n");
    printf("de passe en cas d'oubli.\n");
}

/*
 * Saisie d'un nouveau mot de passe avec confirmation.
 * Retourne 1 si les deux saisies sont identiques, 0 sinon.
 */
static int saisirMotDePasseConfirme(char *motDePasse, int taille)
{
    char confirmation[TAILLE_MOT_DE_PASSE];

    printf("Mot de passe, %d caracteres minimum (TAB = voir/masquer)\n", MDP_LONGUEUR_MIN);
    if (saisirMotDePasse("Mot de passe : ", motDePasse, taille) < 0)
        return 0;
    if (saisirMotDePasse("Confirmer    : ", confirmation, (int)sizeof(confirmation)) < 0)
        return 0;

    if (strcmp(motDePasse, confirmation) != 0)
    {
        printf("Les deux mots de passe sont differents.\n");
        return 0;
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* Choix de l'identifiant                                              */
/* ------------------------------------------------------------------ */

/*
 * L'utilisateur choisit parmi des identifiants proposes ou saisit le sien.
 * Retourne 1 si un identifiant a ete choisi, 0 si annule.
 */
static int choisirIdentifiant(const Donnees *donnees, Role role,
                              char *identifiant, int taille)
{
    char propositions[NB_PROPOSITIONS][TAILLE_IDENTIFIANT];
    int choix, i, resultat;

    proposerIdentifiants(donnees, role, propositions);

    for (;;)
    {
        printf("Choisissez l'identifiant du compte %s :\n\n", libelleRole(role));
        for (i = 0; i < NB_PROPOSITIONS; i++)
            printf("  %d. %s\n", i + 1, propositions[i]);
        printf("  %d. Saisir mon propre identifiant\n", NB_PROPOSITIONS + 1);
        printf("  0. Annuler\n\n");

        resultat = saisirEntier("Votre choix : ", &choix);
        if (resultat < 0)
            return 0;

        if (resultat == 1 && choix == 0)
            return 0;

        if (resultat == 1 && choix >= 1 && choix <= NB_PROPOSITIONS)
        {
            strncpy(identifiant, propositions[choix - 1], (size_t)taille - 1);
            identifiant[taille - 1] = '\0';
            return 1;
        }

        if (resultat == 1 && choix == NB_PROPOSITIONS + 1)
        {
            printf("\nFormat : %s- suivi de %d a %d lettres ou chiffres,\n",
                   prefixeRole(role), SUFFIXE_LONGUEUR_MIN, SUFFIXE_LONGUEUR_MAX);
            printf("sans espace ni accent. Exemple : %s\n", exempleIdentifiant(role));
            printf("(laissez vide pour revenir au choix precedent)\n");

            for (;;)
            {
                if (saisirTexte("Votre identifiant : ", identifiant, taille) <= 0)
                    break;
                mettreEnMajuscules(identifiant);

                if (!identifiantRespecteFormat(identifiant, role))
                    printf("Format incorrect. Exemple : %s\n", exempleIdentifiant(role));
                else if (verifierIdentifiant(donnees, identifiant))
                    printf("Cet identifiant est deja utilise.\n");
                else
                    return 1;
            }
            printf("\n");
            continue;
        }

        printf("Choix invalide.\n\n");
    }
}

/* ------------------------------------------------------------------ */
/* Creation d'un compte (premier gerant ou vendeur cree par le gerant) */
/* ------------------------------------------------------------------ */
static int creerCompteInteractif(Donnees *donnees, const Utilisateur *createur, Role role)
{
    char identifiant[TAILLE_IDENTIFIANT];
    char motDePasse[TAILLE_MOT_DE_PASSE];
    char codeRecuperation[TAILLE_CODE_RECUPERATION];
    int essais, code;

    if (!choisirIdentifiant(donnees, role, identifiant, (int)sizeof(identifiant)))
        return ECRAN_ANNULE;

    printf("\nIdentifiant retenu : %s\n\n", identifiant);

    for (essais = 1; essais <= NB_ESSAIS_MAX; essais++)
    {
        if (!saisirMotDePasseConfirme(motDePasse, (int)sizeof(motDePasse)))
            continue;

        code = creerUtilisateur(donnees, createur, identifiant, motDePasse,
                                role, codeRecuperation);
        if (code == AUTH_OK)
        {
            printf("\nCompte %s cree avec succes.\n", libelleRole(role));
            afficherInformationsCompte(identifiant, codeRecuperation);
            sauvegarder(donnees);
            return ECRAN_REUSSI;
        }

        printf("%s\n", messageErreurAuth(code));
        if (code != AUTH_ERR_MDP_TROP_COURT && code != AUTH_ERR_MDP_TROP_LONG)
            return ECRAN_ANNULE;    /* erreur qu'un nouvel essai ne corrigera pas */
    }

    printf("Trop d'essais. Creation du compte annulee.\n");
    return ECRAN_ANNULE;
}

/* ------------------------------------------------------------------ */
/* Premier lancement                                                   */
/* ------------------------------------------------------------------ */
static int ecranPremierLancement(Donnees *donnees)
{
    int resultat;

    afficherTitre("BIENVENUE DANS STOCKFACILE");
    printf("Premier lancement : aucun compte n'existe encore.\n");
    printf("Creons le compte GERANT (administrateur).\n\n");

    resultat = creerCompteInteractif(donnees, NULL, ROLE_GERANT);
    attendreEntree(NULL);
    return resultat;
}

/* ------------------------------------------------------------------ */
/* Connexion                                                           */
/* ------------------------------------------------------------------ */
static int ecranConnexion(const Donnees *donnees, Utilisateur *connecte)
{
    char identifiant[TAILLE_IDENTIFIANT];
    char motDePasse[TAILLE_MOT_DE_PASSE];
    int essais, code;

    afficherTitre("CONNEXION");
    printf("Exemples d'identifiants : %s (gerant), %s (vendeur)\n",
           exempleIdentifiant(ROLE_GERANT), exempleIdentifiant(ROLE_VENDEUR));
    printf("(laissez l'identifiant vide pour revenir a l'accueil)\n\n");

    for (essais = 1; essais <= NB_ESSAIS_MAX; essais++)
    {
        if (saisirTexte("Identifiant : ", identifiant, (int)sizeof(identifiant)) <= 0)
            return ECRAN_ANNULE;
        mettreEnMajuscules(identifiant);

        if (saisirMotDePasse("Mot de passe (TAB = voir/masquer) : ",
                             motDePasse, (int)sizeof(motDePasse)) < 0)
            return ECRAN_ANNULE;

        code = connexion(donnees, identifiant, motDePasse, connecte);
        if (code == AUTH_OK)
            return ECRAN_REUSSI;

        printf("%s\n", messageErreurAuth(code));
        if (essais < NB_ESSAIS_MAX)
            printf("Il vous reste %d essai(s).\n\n", NB_ESSAIS_MAX - essais);
    }

    printf("\nTrop de tentatives. L'application va se fermer.\n");
    printf("Au prochain lancement, utilisez \"Mot de passe oublie\" si besoin.\n");
    return ECRAN_ECHEC;
}

/* ------------------------------------------------------------------ */
/* Mot de passe oublie                                                 */
/* ------------------------------------------------------------------ */
static void ecranMotDePasseOublie(Donnees *donnees)
{
    char identifiant[TAILLE_IDENTIFIANT];
    char codeSaisi[32];
    char motDePasse[TAILLE_MOT_DE_PASSE];
    char nouveauCode[TAILLE_CODE_RECUPERATION];
    int essais, code, verifie = 0;

    afficherTitre("MOT DE PASSE OUBLIE");
    printf("Pour gerant et vendeur : entrez votre identifiant et le\n");
    printf("code de recuperation recu a la creation de votre compte.\n");
    printf("(laissez l'identifiant vide pour revenir a l'accueil)\n\n");

    /* Etape 1 : identifiant + code */
    for (essais = 1; essais <= NB_ESSAIS_MAX && !verifie; essais++)
    {
        if (saisirTexte("Identifiant          : ", identifiant, (int)sizeof(identifiant)) <= 0)
            return;
        mettreEnMajuscules(identifiant);
        if (saisirTexte("Code de recuperation : ", codeSaisi, (int)sizeof(codeSaisi)) < 0)
            return;

        if (verifierCodeRecuperation(donnees, identifiant, codeSaisi) == AUTH_OK)
        {
            verifie = 1;
        }
        else
        {
            printf("%s\n", messageErreurAuth(AUTH_ERR_RECUPERATION));
            if (essais < NB_ESSAIS_MAX)
                printf("Il vous reste %d essai(s).\n\n", NB_ESSAIS_MAX - essais);
        }
    }

    if (!verifie)
    {
        printf("\nTrop de tentatives. Retour a l'accueil.\n");
        attendreEntree(NULL);
        return;
    }

    /* Etape 2 : nouveau mot de passe */
    printf("\nVerification reussie. Choisissez un nouveau mot de passe.\n\n");
    for (essais = 1; essais <= NB_ESSAIS_MAX; essais++)
    {
        if (!saisirMotDePasseConfirme(motDePasse, (int)sizeof(motDePasse)))
            continue;

        code = reinitialiserMotDePasse(donnees, identifiant, codeSaisi,
                                       motDePasse, nouveauCode);
        if (code == AUTH_OK)
        {
            printf("\nMot de passe modifie avec succes.\n");
            printf("Votre ancien code de recuperation n'est plus valable :\n");
            afficherInformationsCompte(identifiant, nouveauCode);
            sauvegarder(donnees);
            attendreEntree(NULL);
            return;
        }
        printf("%s\n", messageErreurAuth(code));
    }

    printf("Trop d'essais. Le mot de passe n'a pas ete modifie.\n");
    attendreEntree(NULL);
}

/* ------------------------------------------------------------------ */
/* Espaces gerant et vendeur                                           */
/* ------------------------------------------------------------------ */
static void afficherComptes(const Donnees *donnees)
{
    int i;

    afficherTitre("LISTE DES COMPTES");
    printf("%-4s %-18s %-9s %s\n", "ID", "Identifiant", "Profil", "Statut");
    printf("------------------------------------------\n");
    for (i = 0; i < donnees->nbUtilisateurs; i++)
    {
        const Utilisateur *u = &donnees->utilisateurs[i];

        printf("%-4d %-18s %-9s %s\n", u->id, u->identifiant,
               libelleRole(u->role), u->actif ? "Actif" : "Desactive");
    }
    attendreEntree(NULL);
}

static void menuGerant(Donnees *donnees, Utilisateur *connecte)
{
    int choix;

    do
    {
        afficherTitre("ESPACE GERANT");
        printf("Connecte : %s (%s)\n\n", connecte->identifiant, libelleRole(connecte->role));
        printf("  1. Creer un compte vendeur\n");
        printf("  2. Voir les comptes\n");
        printf("  0. Se deconnecter\n\n");
        printf("(Produits, stock, ventes... seront ajoutes ici)\n\n");

        if (saisirEntier("Votre choix : ", &choix) != 1)
            choix = -1;

        switch (choix)
        {
            case 1:
                afficherTitre("CREATION D'UN COMPTE VENDEUR");
                creerCompteInteractif(donnees, connecte, ROLE_VENDEUR);
                attendreEntree(NULL);
                break;
            case 2:
                afficherComptes(donnees);
                break;
            case 0:
                break;
            default:
                printf("Choix invalide.\n");
                attendreEntree(NULL);
        }
    } while (choix != 0);
}

static void menuVendeur(Donnees *donnees, Utilisateur *connecte)
{
    int choix;

    (void)donnees;      /* utilise plus tard par les modules de vente */

    do
    {
        afficherTitre("ESPACE VENDEUR");
        printf("Connecte : %s (%s)\n\n", connecte->identifiant, libelleRole(connecte->role));
        printf("  0. Se deconnecter\n\n");
        printf("(Les fonctions de vente seront ajoutees ici)\n\n");

        if (saisirEntier("Votre choix : ", &choix) != 1)
            choix = -1;

        if (choix != 0)
        {
            printf("Choix invalide.\n");
            attendreEntree(NULL);
        }
    } while (choix != 0);
}

/* ------------------------------------------------------------------ */
/* Boucle principale                                                   */
/* ------------------------------------------------------------------ */
void lancerInterface(Donnees *donnees)
{
    Utilisateur connecte = {0};
    char titre[TAILLE_NOM + 16];
    int choix, resultat;

    for (;;)
    {
        /* Aucun compte : on cree d'abord le gerant */
        while (donnees->nbUtilisateurs == 0)
        {
            if (ecranPremierLancement(donnees) == ECRAN_ANNULE &&
                donnees->nbUtilisateurs == 0)
                return;
        }

        snprintf(titre, sizeof(titre), "STOCKFACILE - %s", donnees->params.nomBoutique);
        afficherTitre(titre);
        printf("  1. Se connecter\n");
        printf("  2. Mot de passe oublie\n");
        printf("  0. Quitter\n\n");

        if (saisirEntier("Votre choix : ", &choix) != 1)
            choix = -1;

        switch (choix)
        {
            case 1:
                resultat = ecranConnexion(donnees, &connecte);
                if (resultat == ECRAN_REUSSI)
                {
                    printf("\nConnexion reussie. Profil : %s.\n", libelleRole(connecte.role));
                    attendreEntree(NULL);

                    /* Selon le profil, on ouvre l'espace correspondant */
                    if (connecte.role == ROLE_GERANT)
                        menuGerant(donnees, &connecte);
                    else
                        menuVendeur(donnees, &connecte);

                    deconnexion(&connecte);
                }
                else if (resultat == ECRAN_ECHEC)
                {
                    attendreEntree(NULL);
                    return;
                }
                break;
            case 2:
                ecranMotDePasseOublie(donnees);
                break;
            case 0:
                return;
            default:
                printf("Choix invalide.\n");
                attendreEntree(NULL);
        }
    }
}
