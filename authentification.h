#ifndef AUTHENTIFICATION_H
#define AUTHENTIFICATION_H

#include "types.h"

/*
 * authentification.h - Module d'authentification (F1) de StockFacile.
 *
 * Ce module est une bibliotheque : il ne fait AUCUN affichage et AUCUNE
 * saisie. Les valeurs arrivent en parametres, le resultat revient sous
 * forme de code. L'interface (menus, messages) s'occupe de l'affichage.
 * Pour les saisies, voir console.h. Pour le hachage, voir hachage.h.
 */

/* Codes de retour */
#define AUTH_OK                      0
#define AUTH_ERR_IDENTIFIANT_VIDE    1
#define AUTH_ERR_IDENTIFIANT_LONG    2
#define AUTH_ERR_IDENTIFIANT_EXISTE  3
#define AUTH_ERR_MDP_TROP_COURT      4
#define AUTH_ERR_MDP_TROP_LONG       5
#define AUTH_ERR_ROLE_INVALIDE       6
#define AUTH_ERR_PREMIER_GERANT      7  /* le tout premier compte doit etre gerant */
#define AUTH_ERR_DROITS              8  /* seul un gerant connecte cree des comptes */
#define AUTH_ERR_IDENTIFIANTS        9  /* identifiant ou mot de passe incorrect */
#define AUTH_ERR_MEMOIRE            10
#define AUTH_ERR_IDENTIFIANT_FORMAT 11  /* ne respecte pas le format GER-... / VEN-... */
#define AUTH_ERR_RECUPERATION       12  /* identifiant ou code de recuperation incorrect */
#define AUTH_ERR_MDP_ACTUEL         13  /* le mot de passe actuel est incorrect */
#define AUTH_ERR_MDP_IDENTIQUE      14  /* le nouveau mot de passe est le meme que l'ancien */
#define AUTH_ERR_CIBLE_INVALIDE     15  /* le compte vise n'est pas un compte vendeur actif */

/* Longueurs du mot de passe (le '\0' final est compris dans la taille) */
#define MDP_LONGUEUR_MIN             4
#define TAILLE_MOT_DE_PASSE         50

/* Retourne 1 si l'identifiant existe deja (compte actif ou desactive). */
int verifierIdentifiant(const Donnees *donnees, const char *identifiant);

/*
 * Cree un compte utilisateur.
 *  - createur : utilisateur connecte qui demande la creation, ou NULL si
 *    personne n'est connecte.
 *  - Au premier lancement (aucun compte), la creation est libre mais le
 *    compte doit etre gerant. Ensuite, seul un gerant connecte peut creer
 *    un compte.
 *  - L'identifiant doit respecter le format du role (voir identifiants.h).
 *  - codeRecuperation : tableau d'au moins TAILLE_CODE_RECUPERATION
 *    caracteres, rempli avec le code de recuperation du nouveau compte.
 *    Ce code n'est conserve que sous forme d'empreinte : c'est la SEULE
 *    occasion de le communiquer a l'utilisateur.
 * Retourne AUTH_OK ou un code AUTH_ERR_...
 */
int creerUtilisateur(Donnees *donnees, const Utilisateur *createur,
                     const char *identifiant, const char *motDePasse,
                     Role role, char *codeRecuperation);

/*
 * Connexion : si l'identifiant et le mot de passe sont corrects, copie
 * l'utilisateur dans *utilisateurConnecte.
 * Retourne AUTH_OK ou AUTH_ERR_IDENTIFIANTS (meme code si l'identifiant
 * n'existe pas ou si le mot de passe est faux).
 */
int connexion(const Donnees *donnees, const char *identifiant,
              const char *motDePasse, Utilisateur *utilisateurConnecte);

/*
 * Mot de passe oublie, etape 1 : verifie que le code de recuperation
 * correspond bien a l'identifiant (compte actif).
 * Retourne AUTH_OK ou AUTH_ERR_RECUPERATION (meme code si l'identifiant
 * n'existe pas ou si le code est faux).
 */
int verifierCodeRecuperation(const Donnees *donnees, const char *identifiant,
                             const char *codeRecuperation);

/*
 * Mot de passe oublie, etape 2 : apres verification du code, enregistre le
 * nouveau mot de passe. Le code utilise est alors remplace par un NOUVEAU
 * code, ecrit dans nouveauCode (TAILLE_CODE_RECUPERATION caracteres) et a
 * communiquer a l'utilisateur. Si le nouveau mot de passe est refuse,
 * rien n'est modifie et le code reste valable.
 */
int reinitialiserMotDePasse(Donnees *donnees, const char *identifiant,
                            const char *codeRecuperation,
                            const char *nouveauMotDePasse, char *nouveauCode);

/*
 * Verifie le mot de passe de l'utilisateur connecte (avant un changement).
 * Retourne AUTH_OK ou AUTH_ERR_MDP_ACTUEL.
 */
int verifierMotDePasse(const Donnees *donnees, const Utilisateur *utilisateur,
                       const char *motDePasse);

/*
 * Change le mot de passe de l'utilisateur connecte : il faut donner son
 * mot de passe actuel. Le code de recuperation ne change pas.
 * Retourne AUTH_OK ou AUTH_ERR_MDP_ACTUEL, AUTH_ERR_MDP_TROP_COURT,
 * AUTH_ERR_MDP_TROP_LONG, AUTH_ERR_MDP_IDENTIQUE.
 */
int changerMotDePasse(Donnees *donnees, const Utilisateur *utilisateur,
                      const char *ancienMotDePasse, const char *nouveauMotDePasse);

/*
 * Reinitialisation du mot de passe d'un VENDEUR par le gerant (le vendeur
 * a perdu son mot de passe ET son code de recuperation).
 *  - gerant : le gerant connecte ; motDePasseGerant : SON mot de passe,
 *    redemande pour confirmer cette action sensible ;
 *  - identifiantCible : un compte vendeur actif ;
 *  - nouveauMotDePasse : mot de passe provisoire ;
 *  - nouveauCode (TAILLE_CODE_RECUPERATION caracteres) : un nouveau code de
 *    recuperation est genere pour le vendeur ; l'ancien ne vaut plus rien.
 * Retourne AUTH_OK ou AUTH_ERR_DROITS, AUTH_ERR_MDP_ACTUEL (mot de passe
 * du gerant faux), AUTH_ERR_CIBLE_INVALIDE, AUTH_ERR_MDP_TROP_COURT,
 * AUTH_ERR_MDP_TROP_LONG.
 */
int reinitialiserParGerant(Donnees *donnees, const Utilisateur *gerant,
                           const char *motDePasseGerant,
                           const char *identifiantCible,
                           const char *nouveauMotDePasse, char *nouveauCode);

/* Deconnexion : remet l'utilisateur connecte a zero. */
void deconnexion(Utilisateur *utilisateurConnecte);

/* Retourne 1 si un utilisateur actif est connecte. */
int estConnecte(const Utilisateur *utilisateurConnecte);

/*
 * Verification des droits : le gerant a acces a tout, le vendeur
 * seulement a ce qui est ouvert au vendeur. Un compte desactive n'a
 * acces a rien.
 */
int autoriserAcces(Utilisateur utilisateur, Role roleRequis);

/* Texte correspondant a un code de retour, pret a etre affiche. */
const char *messageErreurAuth(int code);

#endif
