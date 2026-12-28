#ifndef INTERFACE_H
#define INTERFACE_H

#include "types.h"

/*
 * interface.h - Interface console de StockFacile (ecrans et menus).
 *
 * Ce module est la seule partie qui dialogue avec l'utilisateur pour la
 * connexion : il affiche les ecrans, lit les saisies (console.h) et appelle
 * les fonctions de la bibliotheque d'authentification.
 *
 * Deroulement :
 *   - premier lancement (aucun compte) : creation du compte gerant ;
 *   - ecran d'accueil : se connecter / mot de passe oublie / quitter ;
 *   - apres connexion : espace gerant ou espace vendeur selon le profil.
 *
 * Les autres modules (produits, stock, ventes...) viendront se brancher
 * dans menuGerant() et menuVendeur().
 *
 * Les donnees sont enregistrees apres chaque creation de compte et chaque
 * changement de mot de passe.
 */

/* Lance l'interface. Retourne quand l'utilisateur quitte l'application. */
void lancerInterface(Donnees *donnees);

#endif
