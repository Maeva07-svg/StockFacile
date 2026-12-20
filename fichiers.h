#ifndef FICHIERS_H
#define FICHIERS_H

#include "types.h"

/*
 * fichiers.h - Sauvegarde et chargement des donnees de StockFacile.
 *
 * Chaque liste de Donnees est enregistree dans son propre fichier binaire
 * (produits.dat, clients.dat, utilisateurs.dat, ventes.dat, lignes.dat,
 * paiements.dat, mouvements.dat, parametres.dat), dans le dossier "data"
 * situe a cote de l'executable. Ainsi les donnees sont retrouvees quel que
 * soit l'endroit d'ou le programme est lance.
 *
 * Ce module ne fait AUCUN affichage : il renvoie des codes.
 */

/* Codes de retour */
#define FICHIERS_OK              0
#define FICHIERS_ERR_DOSSIER     1  /* dossier de donnees impossible a creer */
#define FICHIERS_ERR_OUVERTURE   2  /* fichier impossible a ouvrir */
#define FICHIERS_ERR_FORMAT      3  /* fichier abime ou d'une autre version */
#define FICHIERS_ERR_ECRITURE    4  /* ecriture impossible (disque plein...) */
#define FICHIERS_ERR_MEMOIRE     5

/* Version du format des fichiers : a changer si types.h change. */
#define FORMAT_VERSION 1

/*
 * Charge toutes les donnees depuis les fichiers.
 *  - "donnees" doit etre initialise a zero avant l'appel (Donnees d = {0};).
 *  - Si un fichier n'existe pas encore (premier lancement), la liste
 *    correspondante est simplement vide.
 *  - Tout ou rien : en cas d'erreur, "donnees" n'est pas modifie.
 * Retourne FICHIERS_OK ou un code FICHIERS_ERR_...
 */
int chargerDonnees(Donnees *donnees);

/*
 * Enregistre toutes les donnees. Chaque fichier est ecrit d'abord dans un
 * fichier temporaire, puis renomme : un arret en cours d'ecriture
 * n'abime donc pas l'ancienne version.
 */
int enregistrerDonnees(const Donnees *donnees);

/* Libere toutes les listes et remet "donnees" a zero. */
void libererDonnees(Donnees *donnees);

/* Valeurs par defaut des parametres (premier lancement). */
void initialiserParametres(Parametres *parametres);

/* Dossier ou sont rangees les donnees (pour l'afficher a l'utilisateur). */
const char *cheminDonnees(void);

/* Change le dossier des donnees (le dossier parent doit exister). */
void definirDossierDonnees(const char *chemin);

/* Texte correspondant a un code de retour. */
const char *messageErreurFichiers(int code);

#endif
