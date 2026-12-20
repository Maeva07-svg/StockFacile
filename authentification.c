#include <stdlib.h>
#include <string.h>
#include "authentification.h"
#include "hachage.h"

/* Verifier si un identifiant existe (comptes actifs ET desactives) */
int verifierIdentifiant(const Donnees *donnees, const char *identifiant)
{
    int i;

    for (i = 0; i < donnees->nbUtilisateurs; i++)
    {
        if (strcmp(donnees->utilisateurs[i].identifiant, identifiant) == 0)
            return 1;
    }
    return 0;
}

/* Agrandir le tableau des utilisateurs si necessaire */
static int preparerPlace(Donnees *donnees)
{
    int nouvelleCapacite;
    Utilisateur *temp;

    if (donnees->nbUtilisateurs < donnees->capUtilisateurs)
        return 1;

    nouvelleCapacite = (donnees->capUtilisateurs == 0)
                       ? 4 : donnees->capUtilisateurs * 2;
    temp = realloc(donnees->utilisateurs,
                   nouvelleCapacite * sizeof(Utilisateur));
    if (temp == NULL)
        return 0;

    donnees->utilisateurs = temp;
    donnees->capUtilisateurs = nouvelleCapacite;
    return 1;
}

/* Creer un compte utilisateur */
int creerUtilisateur(Donnees *donnees, const Utilisateur *createur,
                     const char *identifiant, const char *motDePasse,
                     Role role)
{
    Utilisateur nouvel;
    size_t longueur;

    /* 1. Droits */
    if (donnees->nbUtilisateurs == 0)
    {
        if (role != ROLE_GERANT)
            return AUTH_ERR_PREMIER_GERANT;
    }
    else if (createur == NULL || !autoriserAcces(*createur, ROLE_GERANT))
    {
        return AUTH_ERR_DROITS;
    }

    /* 2. Role */
    if (role != ROLE_GERANT && role != ROLE_VENDEUR)
        return AUTH_ERR_ROLE_INVALIDE;

    /* 3. Identifiant */
    longueur = strlen(identifiant);
    if (longueur == 0)
        return AUTH_ERR_IDENTIFIANT_VIDE;
    if (longueur >= TAILLE_IDENTIFIANT)
        return AUTH_ERR_IDENTIFIANT_LONG;
    if (verifierIdentifiant(donnees, identifiant))
        return AUTH_ERR_IDENTIFIANT_EXISTE;

    /* 4. Mot de passe */
    longueur = strlen(motDePasse);
    if (longueur < MDP_LONGUEUR_MIN)
        return AUTH_ERR_MDP_TROP_COURT;
    if (longueur >= TAILLE_MOT_DE_PASSE)
        return AUTH_ERR_MDP_TROP_LONG;

    /* 5. Enregistrement */
    if (!preparerPlace(donnees))
        return AUTH_ERR_MEMOIRE;

    memset(&nouvel, 0, sizeof(nouvel));
    nouvel.id = donnees->nbUtilisateurs + 1;
    strcpy(nouvel.identifiant, identifiant);
    nouvel.hashMotDePasse = hacherMotDePasse(identifiant, motDePasse);
    nouvel.role = role;
    nouvel.actif = 1;

    donnees->utilisateurs[donnees->nbUtilisateurs] = nouvel;
    donnees->nbUtilisateurs++;
    return AUTH_OK;
}

/* Connexion */
int connexion(const Donnees *donnees, const char *identifiant,
              const char *motDePasse, Utilisateur *utilisateurConnecte)
{
    unsigned long hash;
    int i;

    hash = hacherMotDePasse(identifiant, motDePasse);

    for (i = 0; i < donnees->nbUtilisateurs; i++)
    {
        const Utilisateur *u = &donnees->utilisateurs[i];

        if (u->actif == 1 && strcmp(u->identifiant, identifiant) == 0)
        {
            /* Identifiant trouve : il est unique, inutile de continuer */
            if (u->hashMotDePasse != hash)
                return AUTH_ERR_IDENTIFIANTS;

            *utilisateurConnecte = *u;
            return AUTH_OK;
        }
    }
    return AUTH_ERR_IDENTIFIANTS;
}

/* Deconnexion */
void deconnexion(Utilisateur *utilisateurConnecte)
{
    memset(utilisateurConnecte, 0, sizeof(*utilisateurConnecte));
}

/* Un utilisateur est connecte s'il a un identifiant valide et un compte actif */
int estConnecte(const Utilisateur *utilisateurConnecte)
{
    return utilisateurConnecte->id != 0 && utilisateurConnecte->actif == 1;
}

/* Verifier les autorisations */
int autoriserAcces(Utilisateur utilisateur, Role roleRequis)
{
    if (utilisateur.actif != 1)
        return 0;
    if (utilisateur.role == ROLE_GERANT)
        return 1;
    return utilisateur.role == roleRequis;
}

/* Messages a afficher par l'interface */
const char *messageErreurAuth(int code)
{
    switch (code)
    {
        case AUTH_OK:
            return "Operation reussie.";
        case AUTH_ERR_IDENTIFIANT_VIDE:
            return "L'identifiant ne peut pas etre vide.";
        case AUTH_ERR_IDENTIFIANT_LONG:
            return "L'identifiant est trop long.";
        case AUTH_ERR_IDENTIFIANT_EXISTE:
            return "Cet identifiant existe deja.";
        case AUTH_ERR_MDP_TROP_COURT:
            return "Le mot de passe est trop court.";
        case AUTH_ERR_MDP_TROP_LONG:
            return "Le mot de passe est trop long.";
        case AUTH_ERR_ROLE_INVALIDE:
            return "Role invalide.";
        case AUTH_ERR_PREMIER_GERANT:
            return "Le premier compte doit etre un compte gerant.";
        case AUTH_ERR_DROITS:
            return "Seul un gerant connecte peut creer un compte.";
        case AUTH_ERR_IDENTIFIANTS:
            return "Identifiant ou mot de passe incorrect.";
        case AUTH_ERR_MEMOIRE:
            return "Erreur d'allocation memoire.";
        default:
            return "Erreur inconnue.";
    }
}
