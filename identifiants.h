#ifndef IDENTIFIANTS_H
#define IDENTIFIANTS_H

#include "types.h"

/*
 * identifiants.h - Identifiants des comptes et codes de recuperation.
 *
 * Bibliotheque sans affichage ni saisie :
 *  - format des identifiants (different pour le gerant et le vendeur) ;
 *  - propositions d'identifiants generes automatiquement ;
 *  - code de recuperation utilise par "mot de passe oublie".
 *
 * Format d'un identifiant :  PREFIXE-SUFFIXE
 *   - PREFIXE : GER pour un gerant, VEN pour un vendeur ;
 *   - SUFFIXE : 3 a 12 lettres MAJUSCULES ou chiffres, sans accent ni espace.
 *   Exemples : GER-MARIE24, VEN-PAUL07.
 */

#define PREFIXE_GERANT           "GER"
#define PREFIXE_VENDEUR          "VEN"
#define SUFFIXE_LONGUEUR_MIN     3
#define SUFFIXE_LONGUEUR_MAX     12

/* Nombre d'identifiants proposes automatiquement (2 ou 3) */
#define NB_PROPOSITIONS          3

/* Code de recuperation : "XXXX-XXXX" + '\0' */
#define LONGUEUR_CODE_RECUP      8
#define TAILLE_CODE_RECUPERATION 10

/* Prefixe correspondant a un role ("GER" ou "VEN"). */
const char *prefixeRole(Role role);

/* Exemple d'identifiant valide pour un role (pour guider l'utilisateur). */
const char *exempleIdentifiant(Role role);

/* Retourne 1 si l'identifiant respecte le format du role, 0 sinon. */
int identifiantRespecteFormat(const char *identifiant, Role role);

/* Convertit les lettres minuscules en majuscules (sur place). */
void mettreEnMajuscules(char *texte);

/*
 * Remplit "propositions" avec NB_PROPOSITIONS identifiants differents,
 * valides pour le role et qui n'existent pas encore.
 */
void proposerIdentifiants(const Donnees *donnees, Role role,
                          char propositions[NB_PROPOSITIONS][TAILLE_IDENTIFIANT]);

/* Genere un code de recuperation au format XXXX-XXXX. */
void genererCodeRecuperation(char *destination);

/*
 * Nettoie un code saisi par l'utilisateur : majuscules, sans tiret ni
 * espace. Retourne la longueur obtenue.
 */
int normaliserCodeRecuperation(const char *saisie, char *destination, int taille);

#endif
