/*
 * types.h - Types de données de StockFacile
 *
 * Toutes les structures manipul�es par l'application.
 * Chaque structure correspond � un fichier.
 *
 * Conventions :
 *  - Les montants sont des entiers en FCFA (type Montant).
 *  - Les quantit�s de stock sont toujours compt�es en unit�s.
 *  - Pas de suppression physique : on d�sactive (champ "actif").
 *    Donc l'identifiant d'un �l�ment = sa position dans le tableau + 1.
 */

#ifndef TYPES_H
#define TYPES_H

#include <time.h>

/* ------------------------------------------------------------------ */
/* Constantes de taille (le '\0' final est compris)                    */
/* ------------------------------------------------------------------ */
#define TAILLE_NOM          50
#define TAILLE_CATEGORIE    30
#define TAILLE_FOURNISSEUR  50
#define TAILLE_TELEPHONE    20
#define TAILLE_IDENTIFIANT  20
#define TAILLE_REFERENCE    30   /* r�f�rence d'une transaction Mobile Money */
#define TAILLE_MOTIF        60
#define MAX_LIGNES_PANIER   50

/* ------------------------------------------------------------------ */
/* Types de base                                                       */
/* ------------------------------------------------------------------ */
typedef long   Montant;     /* FCFA, entier positif (max environ 2 milliards) */
typedef time_t DateHeure;   /* date + heure d'un �v�nement (ventes, mouvements...) */

/* Date simple, utilis�e pour la p�remption. annee == 0 : aucune date. */
typedef struct {
    int jour;
    int mois;
    int annee;
} Date;

/* ------------------------------------------------------------------ */
/* Énum�rations                                                        */
/* ------------------------------------------------------------------ */
typedef enum {
    ROLE_GERANT,
    ROLE_VENDEUR
} Role;

typedef enum {
    LIGNE_DETAIL,           /* vendu � l'unit� */
    LIGNE_GROS              /* vendu par lot (carton, paquet...) */
} TypeLigne;

typedef enum {
    STATUT_VALIDEE,
    STATUT_ANNULEE
} StatutVente;

typedef enum {
    PAIEMENT_ESPECES,
    PAIEMENT_MTN_MOMO,
    PAIEMENT_ORANGE_MONEY
} ModePaiement;

typedef enum {
    NATURE_VENTE,           /* paiement lié à une vente */
    NATURE_REMBOURSEMENT    /* remboursement d'une dette client */
} NaturePaiement;

typedef enum {
    MVT_ENTREE,             /* réception de marchandises */
    MVT_VENTE,              /* sortie due à une vente */
    MVT_PERTE,              /* casse, perte, usage personnel (motif obligatoire) */
    MVT_PEREMPTION,         /* retrait d'un produit périmé */
    MVT_AJUSTEMENT,         /* écart constaté à l'inventaire */
    MVT_ANNULATION          /* stock restitué après annulation d'une vente */
} TypeMouvement;

/* ------------------------------------------------------------------ */
/* Structures enregistrées dans les fichiers                           */
/* ------------------------------------------------------------------ */

/* produits.dat */
typedef struct {
    int     id;
    char    nom[TAILLE_NOM];
    char    fournisseur[TAILLE_FOURNISSEUR];
    char    categorie[TAILLE_CATEGORIE];
    Montant prixAchat;          /* par unité */
    Montant prixDetail;         /* par unité */
    Montant prixGros;           /* par lot complet */
    int     nbParLot;           /* unités dans un lot (1 si pas de vente en gros) */
    int     quantite;           /* stock actuel, en unités */
    int     seuilAlerte;        /* alerte de stock bas (en unités) */
    Date    datePeremption;     /* annee == 0 : produit non périssable */
    int     actif;              /* 1 = actif, 0 = désactivé */
} Produit;

/* clients.dat */
typedef struct {
    int     id;
    char    nom[TAILLE_NOM];
    char    telephone[TAILLE_TELEPHONE];
    Montant plafondCredit;      /* dette maximale autorisée */
    Montant soldeDu;            /* dette actuelle */
    int     actif;
} Client;

/* utilisateurs.dat */
typedef struct {
    int           id;
    char          identifiant[TAILLE_IDENTIFIANT];
    unsigned long hashMotDePasse;   /* jamais le mot de passe en clair */
    Role          role;
    int           actif;
    unsigned long hashCodeRecuperation;  /* code de recuperation (mot de passe oublie) */
} Utilisateur;

/* lignes.dat : une ligne = un produit dans une vente */
typedef struct {
    int       idVente;          /* 0 tant que la vente n'est pas validée */
    int       idProduit;
    int       quantite;         /* en unités si LIGNE_DETAIL, en lots si LIGNE_GROS */
    TypeLigne typeLigne;
    Montant   prixUnitaire;     /* prix d'une unité ou d'un lot, selon typeLigne */
    Montant   sousTotal;        /* quantite x prixUnitaire */
} LigneVente;

/* ventes.dat */
typedef struct {
    int         id;
    DateHeure   dateHeure;
    int         idClient;       /* 0 = client anonyme */
    int         idVendeur;
    Montant     sousTotal;      /* somme des lignes */
    Montant     remise;         /* montant déduit */
    Montant     total;          /* sousTotal - remise */
    Montant     montantPaye;
    Montant     resteACredit;   /* total - montantPaye, devient une dette */
    StatutVente statut;
} Vente;

/* paiements.dat : un paiement mixte donne plusieurs enregistrements */
typedef struct {
    int            id;
    int            idVente;     /* 0 si c'est un remboursement de dette */
    int            idClient;    /* 0 si client anonyme */
    DateHeure      dateHeure;
    ModePaiement   mode;
    Montant        montant;
    char           reference[TAILLE_REFERENCE];  /* transaction Mobile Money */
    NaturePaiement nature;
} Paiement;

/* mouvements.dat : journal du stock, jamais modifié ni effacé */
typedef struct {
    int           id;
    DateHeure     dateHeure;
    int           idProduit;
    TypeMouvement type;
    int           quantite;     /* signée : positive à l'entrée, négative à la sortie */
    int           stockAvant;
    int           stockApres;
    int           idUtilisateur;
    char          motif[TAILLE_MOTIF];
} Mouvement;

/* parametres.dat */
typedef struct {
    char    nomBoutique[TAILLE_NOM];
    int     periodeConsommation;     /* jours pour la consommation moyenne (30) */
    int     seuilRuptureJours;       /* alerte si jours restants <= ce seuil (7) */
    int     joursCouverture;         /* stock visé en jours pour le réappro (14) */
    int     alertePeremption1;       /* première alerte, en jours (30) */
    int     alertePeremption2;       /* alerte urgente, en jours (7) */
    Montant plafondCreditDefaut;
    int     remiseMaxVendeur;        /* en pourcentage */
} Parametres;

/* ------------------------------------------------------------------ */
/* Structures en mémoire uniquement (jamais écrites telles quelles)    */
/* ------------------------------------------------------------------ */

/* Panier d'une vente en cours */
typedef struct {
    LigneVente lignes[MAX_LIGNES_PANIER];
    int        nbLignes;
    int        idClient;        /* 0 = anonyme */
    Montant    remise;
} Panier;

/*
 * Toutes les données chargées en mémoire au démarrage.
 * Chaque liste est un tableau dynamique : donnees, nombre d'éléments
 * utilisés (nb) et capacité allouée (cap).
 */
typedef struct {
    Produit     *produits;      int nbProduits;     int capProduits;
    Client      *clients;       int nbClients;      int capClients;
    Utilisateur *utilisateurs;  int nbUtilisateurs; int capUtilisateurs;
    Vente       *ventes;        int nbVentes;       int capVentes;
    LigneVente  *lignes;        int nbLignes;       int capLignes;
    Paiement    *paiements;     int nbPaiements;    int capPaiements;
    Mouvement   *mouvements;    int nbMouvements;   int capMouvements;
    Parametres   params;
} Donnees;

#endif /* TYPES_H */
