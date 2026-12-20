#ifndef HACHAGE_H
#define HACHAGE_H

/*
 * hachage.h - Hachage des mots de passe de StockFacile.
 *
 * On ne stocke jamais le mot de passe en clair : seulement son empreinte
 * (champ hashMotDePasse de la structure Utilisateur).
 */

/* Nombre de tours de melange : ralentit les essais en force brute. */
#define NB_TOURS_HACHAGE 1000

/*
 * Calcule l'empreinte d'un mot de passe.
 * L'identifiant sert de "sel" : deux utilisateurs qui ont le meme mot de
 * passe n'auront pas la meme empreinte.
 * Le resultat est identique sur tous les systemes (calcul sur 32 bits).
 */
unsigned long hacherMotDePasse(const char *identifiant, const char *motDePasse);

#endif
