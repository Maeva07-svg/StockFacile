#ifndef PRODUITS_H
#define PRODUITS_H

#include "types.h"

/*
 * produits.h - Module Produits (F2) : gestion du catalogue.
 *
 * Le module travaille sur les donnees du programme (Donnees, types.h) :
 * il ne lit ni n'ecrit aucun fichier. C'est l'interface qui enregistre les
 * donnees (fichiers.h) quand une fonction retourne 1.
 *
 * Regles :
 *  - prixDetail : prix d'UNE unite ; prixGros : prix d'UN LOT complet de
 *    nbParLot unites (1 si le produit ne se vend pas en gros) ;
 *  - un prix de vente ne peut pas etre inferieur au prix d'achat
 *    (prixGros est compare au prix d'achat du lot : prixAchat x nbParLot) ;
 *  - un produit n'est jamais supprime, seulement desactive ;
 *  - la quantite en stock n'est pas modifiable ici : elle depend du
 *    module Stock.
 *
 * Les fonctions interactives retournent 1 si les donnees ont ete modifiees
 * (il faut alors enregistrer), 0 sinon.
 */

int  produitsAjouter(Donnees *donnees);
int  produitsModifier(Donnees *donnees);
int  produitsDesactiver(Donnees *donnees);

/*
 * Consultation (aucune modification des donnees).
 * voirPrixAchat : 1 pour le gerant, 0 pour le vendeur, qui n'a pas acces
 * aux prix d'achat.
 */

void produitsRechercher(const Donnees *donnees, int voirPrixAchat);
void produitsAfficherListe(const Donnees *donnees, int voirPrixAchat);

/*
 * Etat du stock : quantite, seuil et etat (OK, STOCK BAS, RUPTURE).
 * Si seulementStockBas vaut 1, seuls les produits en stock bas ou en
 * rupture sont affiches.
 */
void produitsAfficherStock(const Donnees *donnees, int seulementStockBas);

/* Fonctions utilitaires accessibles aux autres modules */
int  produitsTrouverIndice(const Donnees *donnees, int id);
int  produitsCompterActifs(const Donnees *donnees);
int  produitsCompterStockBas(const Donnees *donnees);  /* quantite <= seuilAlerte */

#endif
