#include <stdlib.h>
#include <string.h>
#include "authentification.h"
#include "hachage.h"
#include "identifiants.h"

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

/* Empreinte d'un code de recuperation saisi (0 si le code est mal forme) */
static unsigned long empreinteCode(const char *identifiant, const char *code)
{
    char propre[LONGUEUR_CODE_RECUP + 4];

    if (normaliserCodeRecuperation(code, propre, (int)sizeof(propre)) != LONGUEUR_CODE_RECUP)
        return 0;
    return hacherMotDePasse(identifiant, propre);
}

/* Creer un compte utilisateur */
int creerUtilisateur(Donnees *donnees, const Utilisateur *createur,
                     const char *identifiant, const char *motDePasse,
                     Role role, char *codeRecuperation)
{
    Utilisateur nouvel;
    char codeLocal[TAILLE_CODE_RECUPERATION];
    size_t longueur;

    if (codeRecuperation == NULL)
        codeRecuperation = codeLocal;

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
    if (!identifiantRespecteFormat(identifiant, role))
        return AUTH_ERR_IDENTIFIANT_FORMAT;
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

    /* Code de recuperation : on garde l'empreinte, on donne le code a l'appelant */
    genererCodeRecuperation(codeRecuperation);
    nouvel.hashCodeRecuperation = empreinteCode(identifiant, codeRecuperation);

    donnees->utilisateurs[donnees->nbUtilisateurs] = nouvel;
    donnees->nbUtilisateurs++;
    return AUTH_OK;
}

/* Trouve un compte actif par son identifiant (NULL si absent) */
static Utilisateur *trouverCompteActif(const Donnees *donnees, const char *identifiant)
{
    int i;

    for (i = 0; i < donnees->nbUtilisateurs; i++)
    {
        Utilisateur *u = &donnees->utilisateurs[i];

        if (u->actif == 1 && strcmp(u->identifiant, identifiant) == 0)
            return u;
    }
    return NULL;
}

/* Mot de passe oublie, etape 1 */
int verifierCodeRecuperation(const Donnees *donnees, const char *identifiant,
                             const char *codeRecuperation)
{
    const Utilisateur *u = trouverCompteActif(donnees, identifiant);
    unsigned long empreinte = empreinteCode(identifiant, codeRecuperation);

    /* 0 = code mal forme, ou ancien compte sans code de recuperation */
    if (u == NULL || empreinte == 0 || u->hashCodeRecuperation == 0 ||
        u->hashCodeRecuperation != empreinte)
        return AUTH_ERR_RECUPERATION;
    return AUTH_OK;
}

/* Mot de passe oublie, etape 2 */
int reinitialiserMotDePasse(Donnees *donnees, const char *identifiant,
                            const char *codeRecuperation,
                            const char *nouveauMotDePasse, char *nouveauCode)
{
    Utilisateur *u;
    size_t longueur;
    int code;

    code = verifierCodeRecuperation(donnees, identifiant, codeRecuperation);
    if (code != AUTH_OK)
        return code;

    longueur = strlen(nouveauMotDePasse);
    if (longueur < MDP_LONGUEUR_MIN)
        return AUTH_ERR_MDP_TROP_COURT;
    if (longueur >= TAILLE_MOT_DE_PASSE)
        return AUTH_ERR_MDP_TROP_LONG;

    u = trouverCompteActif(donnees, identifiant);
    u->hashMotDePasse = hacherMotDePasse(identifiant, nouveauMotDePasse);

    /* Le code utilise est remplace par un nouveau */
    genererCodeRecuperation(nouveauCode);
    u->hashCodeRecuperation = empreinteCode(identifiant, nouveauCode);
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

/* Mot de passe de l'utilisateur connecte */
int verifierMotDePasse(const Donnees *donnees, const Utilisateur *utilisateur,
                       const char *motDePasse)
{
    const Utilisateur *u = trouverCompteActif(donnees, utilisateur->identifiant);

    if (u == NULL ||
        u->hashMotDePasse != hacherMotDePasse(u->identifiant, motDePasse))
        return AUTH_ERR_MDP_ACTUEL;
    return AUTH_OK;
}

int changerMotDePasse(Donnees *donnees, const Utilisateur *utilisateur,
                      const char *ancienMotDePasse, const char *nouveauMotDePasse)
{
    Utilisateur *u;
    size_t longueur;

    if (verifierMotDePasse(donnees, utilisateur, ancienMotDePasse) != AUTH_OK)
        return AUTH_ERR_MDP_ACTUEL;

    longueur = strlen(nouveauMotDePasse);
    if (longueur < MDP_LONGUEUR_MIN)
        return AUTH_ERR_MDP_TROP_COURT;
    if (longueur >= TAILLE_MOT_DE_PASSE)
        return AUTH_ERR_MDP_TROP_LONG;
    if (strcmp(ancienMotDePasse, nouveauMotDePasse) == 0)
        return AUTH_ERR_MDP_IDENTIQUE;

    u = trouverCompteActif(donnees, utilisateur->identifiant);
    u->hashMotDePasse = hacherMotDePasse(u->identifiant, nouveauMotDePasse);
    return AUTH_OK;
}

/* Reinitialisation du mot de passe d'un vendeur par le gerant */
int reinitialiserParGerant(Donnees *donnees, const Utilisateur *gerant,
                           const char *motDePasseGerant,
                           const char *identifiantCible,
                           const char *nouveauMotDePasse, char *nouveauCode)
{
    const Utilisateur *g;
    Utilisateur *cible;
    size_t longueur;

    /* 1. Le demandeur doit etre un gerant actif (verifie dans les donnees,
     *    pas seulement dans la copie de session) */
    if (gerant == NULL)
        return AUTH_ERR_DROITS;
    g = trouverCompteActif(donnees, gerant->identifiant);
    if (g == NULL || g->role != ROLE_GERANT)
        return AUTH_ERR_DROITS;

    /* 2. Il confirme avec son propre mot de passe */
    if (verifierMotDePasse(donnees, gerant, motDePasseGerant) != AUTH_OK)
        return AUTH_ERR_MDP_ACTUEL;

    /* 3. La cible doit etre un compte vendeur actif */
    cible = trouverCompteActif(donnees, identifiantCible);
    if (cible == NULL || cible->role != ROLE_VENDEUR)
        return AUTH_ERR_CIBLE_INVALIDE;

    /* 4. Le mot de passe provisoire */
    longueur = strlen(nouveauMotDePasse);
    if (longueur < MDP_LONGUEUR_MIN)
        return AUTH_ERR_MDP_TROP_COURT;
    if (longueur >= TAILLE_MOT_DE_PASSE)
        return AUTH_ERR_MDP_TROP_LONG;

    cible->hashMotDePasse = hacherMotDePasse(cible->identifiant, nouveauMotDePasse);

    /* Nouveau code de recuperation pour le vendeur */
    genererCodeRecuperation(nouveauCode);
    cible->hashCodeRecuperation = empreinteCode(cible->identifiant, nouveauCode);
    return AUTH_OK;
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
        case AUTH_ERR_IDENTIFIANT_FORMAT:
            return "L'identifiant ne respecte pas le format demande.";
        case AUTH_ERR_RECUPERATION:
            return "Identifiant ou code de recuperation incorrect.";
        case AUTH_ERR_MDP_ACTUEL:
            return "Le mot de passe actuel est incorrect.";
        case AUTH_ERR_MDP_IDENTIQUE:
            return "Le nouveau mot de passe doit etre different de l'ancien.";
        case AUTH_ERR_CIBLE_INVALIDE:
            return "Ce compte n'est pas un compte vendeur actif.";
        default:
            return "Erreur inconnue.";
    }
}
