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
 * Retourne AUTH_OK ou un code AUTH_ERR_...
 */
int creerUtilisateur(Donnees *donnees, const Utilisateur *createur,
                     const char *identifiant, const char *motDePasse,
                     Role role);

/*
 * Connexion : si l'identifiant et le mot de passe sont corrects, copie
 * l'utilisateur dans *utilisateurConnecte.
 * Retourne AUTH_OK ou AUTH_ERR_IDENTIFIANTS (meme code si l'identifiant
 * n'existe pas ou si le mot de passe est faux).
 */
int connexion(const Donnees *donnees, const char *identifiant,
              const char *motDePasse, Utilisateur *utilisateurConnecte);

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
