#ifndef CONSOLE_H
#define CONSOLE_H

/*
 * console.h - Saisies securisees au clavier.
 *
 * Toutes les saisies passent par fgets (jamais scanf) : une mauvaise
 * saisie ne bloque pas et ne ferme pas le programme.
 */

/*
 * Lit une ligne de texte. Le '\n' final est retire. Si la ligne est plus
 * longue que la taille, le surplus est ignore.
 * Retourne la longueur lue, ou -1 si la saisie est impossible (fin d'entree).
 */
int saisirTexte(const char *invite, char *destination, int taille);

/*
 * Lit un nombre entier.
 * Retourne 1 si la saisie est valide, 0 si ce n'est pas un entier,
 * -1 si la saisie est impossible (fin d'entree).
 */
int saisirEntier(const char *invite, int *valeur);

/*
 * Lit un mot de passe sans l'afficher : chaque caractere tape apparait
 * sous forme d'etoile. Touches utiles :
 *   TAB             : afficher / masquer le mot de passe
 *   Retour arriere  : effacer le dernier caractere
 *   Entree          : valider
 * Retourne la longueur saisie, ou -1 si la saisie est impossible.
 */
int saisirMotDePasse(const char *invite, char *destination, int taille);

/*
 * Efface l'ecran de la console (cls sous Windows, clear sous Linux).
 */
void effacerEcran(void);

/*
 * Affiche un message (ou "Appuyez sur Entree pour continuer..." si
 * message vaut NULL) et attend que l'utilisateur appuie sur Entree.
 * A appeler avant effacerEcran() pour laisser le temps de lire le resultat.
 */
void attendreEntree(const char *message);

#endif
