#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include "produits.h"
#include "console.h"

#define VALEUR_MAX     2000000000
#define LOT_MAX        1000000
#define TAILLE_SAISIE  64

/* ------------------------------------------------------------------ */
/* Saisies (chaque fonction retourne 0 si la saisie est interrompue)   */
/* ------------------------------------------------------------------ */
static int texteNonVide(const char *texte)
{
    size_t i;

    for (i = 0; texte[i] != '\0'; i++)
    {
        if (!isspace((unsigned char)texte[i]))
            return 1;
    }
    return 0;
}

/* Texte obligatoire */
static int lireChampObligatoire(const char *message, char *destination, int taille)
{
    for (;;)
    {
        if (saisirTexte(message, destination, taille) < 0)
            return 0;
        if (texteNonVide(destination))
            return 1;
        printf("Ce champ est obligatoire.\n");
    }
}

/* Entier compris entre minimum et maximum */
static int lireEntier(const char *message, int minimum, int maximum, int *valeur)
{
    int resultat, v;

    for (;;)
    {
        resultat = saisirEntier(message, &v);
        if (resultat < 0)
            return 0;
        if (resultat == 1 && v >= minimum && v <= maximum)
        {
            *valeur = v;
            return 1;
        }
        printf("Saisie invalide. Entrez un entier entre %d et %d.\n", minimum, maximum);
    }
}

/* Modification d'un texte : Entree = garder la valeur actuelle */
static int modifierTexte(const char *libelle, char *valeur, int taille)
{
    char invite[96];
    char saisie[TAILLE_NOM + 16];

    snprintf(invite, sizeof(invite), "%s [%s] (Entree = garder) : ", libelle, valeur);
    for (;;)
    {
        if (saisirTexte(invite, saisie, (int)sizeof(saisie)) < 0)
            return 0;
        if (!texteNonVide(saisie))
            return 1;
        if ((int)strlen(saisie) >= taille)
        {
            printf("Texte trop long (%d caracteres maximum).\n", taille - 1);
            continue;
        }
        strcpy(valeur, saisie);
        return 1;
    }
}

/* Modification d'un entier : Entree = garder la valeur actuelle */
static int modifierEntier(const char *libelle, long actuel, int minimum, int maximum, long *valeur)
{
    char invite[96];
    char saisie[TAILLE_SAISIE];
    char *fin;
    long v;

    snprintf(invite, sizeof(invite), "%s [%ld] (Entree = garder) : ", libelle, actuel);
    for (;;)
    {
        if (saisirTexte(invite, saisie, (int)sizeof(saisie)) < 0)
            return 0;
        if (!texteNonVide(saisie))
        {
            *valeur = actuel;
            return 1;
        }
        errno = 0;
        v = strtol(saisie, &fin, 10);
        while (*fin != '\0' && isspace((unsigned char)*fin))
            fin++;
        if (*fin == '\0' && errno == 0 && v >= minimum && v <= maximum)
        {
            *valeur = v;
            return 1;
        }
        printf("Saisie invalide. Entrez un entier entre %d et %d.\n", minimum, maximum);
    }
}

/* ------------------------------------------------------------------ */
/* Dates                                                               */
/* ------------------------------------------------------------------ */
static int dateValide(int jour, int mois, int annee)
{
    if (annee < 2000 || annee > 2100 || mois < 1 || mois > 12 || jour < 1)
        return 0;
    if (mois == 2)
    {
        int bissextile = (annee % 400 == 0) || (annee % 4 == 0 && annee % 100 != 0);
        return jour <= (bissextile ? 29 : 28);
    }
    if (mois == 4 || mois == 6 || mois == 9 || mois == 11)
        return jour <= 30;
    return jour <= 31;
}

/* Lit "JJ/MM/AAAA". Retourne 1 si valide, 0 sinon. */
static int analyserDate(const char *texte, Date *date)
{
    int jour, mois, annee;
    char extra;

    if (sscanf(texte, "%2d/%2d/%4d%c", &jour, &mois, &annee, &extra) != 3)
        return 0;
    if (!dateValide(jour, mois, annee))
        return 0;
    date->jour = jour;
    date->mois = mois;
    date->annee = annee;
    return 1;
}

static void formaterDate(const Date *date, char *destination, size_t taille)
{
    if (date->annee == 0)
        snprintf(destination, taille, "Non renseignee");
    else
        snprintf(destination, taille, "%02d/%02d/%04d", date->jour, date->mois, date->annee);
}

/*
 * Saisie de la date de peremption.
 *  - ajout (actuelle == NULL) : Entree = aucune date ;
 *  - modification : Entree = garder, "-" = supprimer la date.
 */
static int lireDate(Date *date, const Date *actuelle)
{
    char saisie[TAILLE_SAISIE];
    char texteActuel[16];

    for (;;)
    {
        if (actuelle == NULL)
        {
            if (saisirTexte("Date de peremption (JJ/MM/AAAA, vide si aucune) : ",
                            saisie, (int)sizeof(saisie)) < 0)
                return 0;
            if (!texteNonVide(saisie))
            {
                date->jour = date->mois = date->annee = 0;
                return 1;
            }
        }
        else
        {
            char invite[96];

            formaterDate(actuelle, texteActuel, sizeof(texteActuel));
            snprintf(invite, sizeof(invite),
                     "Date de peremption [%s] (Entree = garder, - = aucune) : ", texteActuel);
            if (saisirTexte(invite, saisie, (int)sizeof(saisie)) < 0)
                return 0;
            if (!texteNonVide(saisie))
            {
                *date = *actuelle;
                return 1;
            }
            if (strcmp(saisie, "-") == 0)
            {
                date->jour = date->mois = date->annee = 0;
                return 1;
            }
        }

        if (analyserDate(saisie, date))
            return 1;
        printf("Date invalide. Exemple : 25/12/2027.\n");
    }
}

/* ------------------------------------------------------------------ */
/* Outils sur le catalogue                                             */
/* ------------------------------------------------------------------ */
int produitsTrouverIndice(const Donnees *donnees, int id)
{
    int i;

    for (i = 0; i < donnees->nbProduits; i++)
    {
        if (donnees->produits[i].id == id)
            return i;
    }
    return -1;
}

int produitsCompterActifs(const Donnees *donnees)
{
    int i, n = 0;

    for (i = 0; i < donnees->nbProduits; i++)
    {
        if (donnees->produits[i].actif)
            n++;
    }
    return n;
}

int produitsCompterStockBas(const Donnees *donnees)
{
    int i, n = 0;

    for (i = 0; i < donnees->nbProduits; i++)
    {
        const Produit *p = &donnees->produits[i];

        if (p->actif && p->quantite <= p->seuilAlerte)
            n++;
    }
    return n;
}

static int contientSansCasse(const char *texte, const char *motif)
{
    size_t i, j;

    if (motif[0] == '\0')
        return 1;
    for (i = 0; texte[i] != '\0'; i++)
    {
        for (j = 0; motif[j] != '\0'; j++)
        {
            if (texte[i + j] == '\0' ||
                tolower((unsigned char)texte[i + j]) != tolower((unsigned char)motif[j]))
                break;
        }
        if (motif[j] == '\0')
            return 1;
    }
    return 0;
}

static int memeTexteSansCasse(const char *a, const char *b)
{
    for (; *a != '\0' && *b != '\0'; a++, b++)
    {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
    }
    return *a == *b;
}

/* Un produit ACTIF porte-t-il deja ce nom ? (on ignore l'indice "sauf") */
static int nomDejaUtilise(const Donnees *donnees, const char *nom, int sauf)
{
    int i;

    for (i = 0; i < donnees->nbProduits; i++)
    {
        if (i != sauf && donnees->produits[i].actif &&
            memeTexteSansCasse(donnees->produits[i].nom, nom))
            return 1;
    }
    return 0;
}

/* Agrandir le tableau des produits si necessaire */
static int preparerPlace(Donnees *donnees)
{
    int nouvelleCapacite;
    Produit *temp;

    if (donnees->nbProduits < donnees->capProduits)
        return 1;

    nouvelleCapacite = (donnees->capProduits == 0) ? 8 : donnees->capProduits * 2;
    temp = (Produit *)realloc(donnees->produits, (size_t)nouvelleCapacite * sizeof(Produit));
    if (temp == NULL)
        return 0;
    donnees->produits = temp;
    donnees->capProduits = nouvelleCapacite;
    return 1;
}

static void afficherProduit(const Produit *p, int voirPrixAchat)
{
    char date[16];

    formaterDate(&p->datePeremption, date, sizeof(date));
    printf("\n---------------------------------------------\n");
    printf("ID                : %d\n", p->id);
    printf("Nom               : %s\n", p->nom);
    printf("Categorie         : %s\n", p->categorie);
    printf("Fournisseur       : %s\n", p->fournisseur);
    if (voirPrixAchat)
        printf("Prix d'achat      : %ld FCFA (l'unite)\n", (long)p->prixAchat);
    printf("Prix detail       : %ld FCFA (l'unite)\n", (long)p->prixDetail);
    printf("Prix gros         : %ld FCFA (le lot de %d unite(s))\n",
           (long)p->prixGros, p->nbParLot);
    printf("Quantite en stock : %d unite(s)\n", p->quantite);
    printf("Seuil d'alerte    : %d\n", p->seuilAlerte);
    printf("Peremption        : %s\n", date);
    printf("Etat              : %s\n", p->actif ? "Actif" : "Desactive");
    printf("---------------------------------------------\n");
}

/* Verifie les prix d'un produit. Retourne 1 si coherents, sinon affiche pourquoi. */
static int prixCoherents(const Produit *p)
{
    long long coutLot = (long long)p->prixAchat * p->nbParLot;

    if (p->prixDetail < p->prixAchat)
    {
        printf("Le prix de vente au detail (%ld) ne peut pas etre inferieur\n"
               "au prix d'achat (%ld).\n", (long)p->prixDetail, (long)p->prixAchat);
        return 0;
    }
    if ((long long)p->prixGros < coutLot)
    {
        printf("Le prix du lot (%ld) ne peut pas etre inferieur au prix d'achat\n"
               "du lot : %ld x %d = %lld FCFA.\n", (long)p->prixGros,
               (long)p->prixAchat, p->nbParLot, coutLot);
        return 0;
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* Fonction 1 : ajouter                                                */
/* ------------------------------------------------------------------ */
int produitsAjouter(Donnees *donnees)
{
    Produit nouveau;
    int valeur;

    memset(&nouveau, 0, sizeof(nouveau));
    printf("\n========== AJOUT D'UN PRODUIT ==========\n");

    for (;;)
    {
        if (!lireChampObligatoire("Nom : ", nouveau.nom, (int)sizeof(nouveau.nom)))
            return 0;
        if (!nomDejaUtilise(donnees, nouveau.nom, -1))
            break;
        printf("Un produit actif porte deja ce nom.\n");
    }
    if (!lireChampObligatoire("Categorie : ", nouveau.categorie, (int)sizeof(nouveau.categorie)))
        return 0;
    if (!lireChampObligatoire("Fournisseur : ", nouveau.fournisseur, (int)sizeof(nouveau.fournisseur)))
        return 0;

    if (!lireEntier("Prix d'achat d'une unite (FCFA) : ", 1, VALEUR_MAX, &valeur))
        return 0;
    nouveau.prixAchat = valeur;

    do
    {
        if (!lireEntier("Prix de vente au detail, par unite (FCFA) : ", 1, VALEUR_MAX, &valeur))
            return 0;
        nouveau.prixDetail = valeur;
        if (nouveau.prixDetail >= nouveau.prixAchat)
            break;
        printf("Le prix de vente ne peut pas etre inferieur au prix d'achat (%ld FCFA).\n",
               (long)nouveau.prixAchat);
    } while (1);

    if (!lireEntier("Nombre d'unites par lot (1 si pas de vente en gros) : ", 1, LOT_MAX, &valeur))
        return 0;
    nouveau.nbParLot = valeur;

    printf("Prix de vente du LOT complet de %d unite(s) (minimum %lld FCFA).\n",
           nouveau.nbParLot, (long long)nouveau.prixAchat * nouveau.nbParLot);
    do
    {
        if (!lireEntier("Prix de vente du lot (FCFA) : ", 1, VALEUR_MAX, &valeur))
            return 0;
        nouveau.prixGros = valeur;
        if ((long long)nouveau.prixGros >= (long long)nouveau.prixAchat * nouveau.nbParLot)
            break;
        printf("Le prix du lot ne peut pas etre inferieur a son prix d'achat.\n");
    } while (1);

    if (!lireEntier("Quantite initiale (unites) : ", 0, VALEUR_MAX, &valeur))
        return 0;
    nouveau.quantite = valeur;
    if (!lireEntier("Seuil d'alerte (unites) : ", 0, VALEUR_MAX, &valeur))
        return 0;
    nouveau.seuilAlerte = valeur;
    if (!lireDate(&nouveau.datePeremption, NULL))
        return 0;

    if (!preparerPlace(donnees))
    {
        printf("Memoire insuffisante.\n");
        return 0;
    }
    nouveau.id = donnees->nbProduits + 1;
    nouveau.actif = 1;
    donnees->produits[donnees->nbProduits] = nouveau;
    donnees->nbProduits++;

    printf("\nProduit ajoute avec succes. Identifiant : %d\n", nouveau.id);
    return 1;
}

/* ------------------------------------------------------------------ */
/* Fonction 2 : modifier                                               */
/* ------------------------------------------------------------------ */
int produitsModifier(Donnees *donnees)
{
    Produit copie;
    int id, indice, choix;
    long v;

    printf("\n========== MODIFICATION D'UN PRODUIT ==========\n");
    if (!lireEntier("Identifiant du produit : ", 1, VALEUR_MAX, &id))
        return 0;
    indice = produitsTrouverIndice(donnees, id);
    if (indice < 0 || !donnees->produits[indice].actif)
    {
        printf("Produit introuvable ou desactive.\n");
        return 0;
    }

    afficherProduit(&donnees->produits[indice], 1);
    printf("1. Modifier les informations et les prix\n");
    printf("0. Annuler\n");
    if (!lireEntier("Votre choix : ", 0, 1, &choix) || choix == 0)
        return 0;

    /* On travaille sur une copie : rien n'est change si on abandonne */
    copie = donnees->produits[indice];
    printf("\n(Appuyez sur Entree pour garder une valeur)\n");

    for (;;)
    {
        if (!modifierTexte("Nom", copie.nom, (int)sizeof(copie.nom)))
            return 0;
        if (!nomDejaUtilise(donnees, copie.nom, indice))
            break;
        printf("Un autre produit actif porte deja ce nom.\n");
        strcpy(copie.nom, donnees->produits[indice].nom);
    }
    if (!modifierTexte("Categorie", copie.categorie, (int)sizeof(copie.categorie)))
        return 0;
    if (!modifierTexte("Fournisseur", copie.fournisseur, (int)sizeof(copie.fournisseur)))
        return 0;
    if (!modifierEntier("Prix d'achat d'une unite", copie.prixAchat, 1, VALEUR_MAX, &v))
        return 0;
    copie.prixAchat = v;
    if (!modifierEntier("Prix de vente au detail", copie.prixDetail, 1, VALEUR_MAX, &v))
        return 0;
    copie.prixDetail = v;
    if (!modifierEntier("Nombre d'unites par lot", copie.nbParLot, 1, LOT_MAX, &v))
        return 0;
    copie.nbParLot = (int)v;
    if (!modifierEntier("Prix de vente du lot", copie.prixGros, 1, VALEUR_MAX, &v))
        return 0;
    copie.prixGros = v;
    if (!modifierEntier("Seuil d'alerte", copie.seuilAlerte, 0, VALEUR_MAX, &v))
        return 0;
    copie.seuilAlerte = (int)v;
    if (!lireDate(&copie.datePeremption, &donnees->produits[indice].datePeremption))
        return 0;

    if (!prixCoherents(&copie))
    {
        printf("Modification refusee : le produit n'a pas ete modifie.\n");
        return 0;
    }

    /* La quantite n'est pas modifiee ici : elle depend du module Stock. */
    donnees->produits[indice] = copie;
    printf("\nProduit modifie avec succes.\n");
    return 1;
}

/* ------------------------------------------------------------------ */
/* Fonction 3 : desactiver (suppression logique)                       */
/* ------------------------------------------------------------------ */
int produitsDesactiver(Donnees *donnees)
{
    int id, indice, confirmation;

    printf("\n========== DESACTIVATION D'UN PRODUIT ==========\n");
    if (!lireEntier("Identifiant du produit : ", 1, VALEUR_MAX, &id))
        return 0;
    indice = produitsTrouverIndice(donnees, id);
    if (indice < 0 || !donnees->produits[indice].actif)
    {
        printf("Produit introuvable ou deja desactive.\n");
        return 0;
    }

    afficherProduit(&donnees->produits[indice], 1);
    if (!lireEntier("Confirmer la desactivation ? (1=Oui, 0=Non) : ", 0, 1, &confirmation))
        return 0;
    if (confirmation != 1)
    {
        printf("Operation annulee.\n");
        return 0;
    }

    donnees->produits[indice].actif = 0;
    printf("Produit desactive. Son historique est conserve.\n");
    return 1;
}

/* ------------------------------------------------------------------ */
/* Fonction 4 : rechercher                                             */
/* ------------------------------------------------------------------ */
void produitsRechercher(const Donnees *donnees, int voirPrixAchat)
{
    char nom[TAILLE_NOM];
    int choix, id, indice, i, trouve = 0;

    printf("\n========== RECHERCHE D'UN PRODUIT ==========\n");
    printf("1. Par identifiant\n");
    printf("2. Par nom (ou partie du nom)\n");
    if (!lireEntier("Votre choix : ", 1, 2, &choix))
        return;

    if (choix == 1)
    {
        if (!lireEntier("Identifiant : ", 1, VALEUR_MAX, &id))
            return;
        indice = produitsTrouverIndice(donnees, id);
        if (indice >= 0 && donnees->produits[indice].actif)
        {
            afficherProduit(&donnees->produits[indice], voirPrixAchat);
            trouve = 1;
        }
    }
    else
    {
        if (!lireChampObligatoire("Nom a rechercher : ", nom, (int)sizeof(nom)))
            return;
        for (i = 0; i < donnees->nbProduits; i++)
        {
            if (donnees->produits[i].actif && contientSansCasse(donnees->produits[i].nom, nom))
            {
                afficherProduit(&donnees->produits[i], voirPrixAchat);
                trouve = 1;
            }
        }
    }

    if (!trouve)
        printf("Aucun produit actif correspondant.\n");
}

/* ------------------------------------------------------------------ */
/* Fonction 5 : afficher la liste                                      */
/* ------------------------------------------------------------------ */
void produitsAfficherListe(const Donnees *donnees, int voirPrixAchat)
{
    int i, trouve = 0;

    printf("\n================ LISTE DES PRODUITS ACTIFS ================\n");
    if (voirPrixAchat)
        printf("%-5s %-22s %-10s %-10s %-9s\n", "ID", "NOM", "ACHAT", "DETAIL", "QUANTITE");
    else
        printf("%-5s %-22s %-10s %-9s\n", "ID", "NOM", "PRIX", "QUANTITE");
    printf("-----------------------------------------------------------\n");
    for (i = 0; i < donnees->nbProduits; i++)
    {
        const Produit *p = &donnees->produits[i];

        if (!p->actif)
            continue;
        if (voirPrixAchat)
            printf("%-5d %-22.22s %-10ld %-10ld %-9d", p->id, p->nom,
                   (long)p->prixAchat, (long)p->prixDetail, p->quantite);
        else
            printf("%-5d %-22.22s %-10ld %-9d", p->id, p->nom,
                   (long)p->prixDetail, p->quantite);
        printf("%s\n", (p->quantite <= p->seuilAlerte) ? "  <- stock bas" : "");
        trouve = 1;
    }
    if (!trouve)
        printf("Aucun produit actif dans le catalogue.\n");
}

/* ------------------------------------------------------------------ */
/* Etat du stock                                                       */
/* ------------------------------------------------------------------ */
void produitsAfficherStock(const Donnees *donnees, int seulementStockBas)
{
    int i, trouve = 0;

    printf("\n================ %s ================\n",
           seulementStockBas ? "PRODUITS EN STOCK BAS" : "ETAT DU STOCK");
    printf("(quantites en unites)\n\n");
    printf("%-5s %-22s %-9s %-7s %s\n", "ID", "NOM", "QUANTITE", "SEUIL", "ETAT");
    printf("-----------------------------------------------------------\n");
    for (i = 0; i < donnees->nbProduits; i++)
    {
        const Produit *p = &donnees->produits[i];
        const char *etat;

        if (!p->actif)
            continue;
        if (p->quantite == 0)
            etat = "RUPTURE";
        else if (p->quantite <= p->seuilAlerte)
            etat = "STOCK BAS";
        else
            etat = "OK";

        if (seulementStockBas && strcmp(etat, "OK") == 0)
            continue;
        printf("%-5d %-22.22s %-9d %-7d %s\n", p->id, p->nom,
               p->quantite, p->seuilAlerte, etat);
        trouve = 1;
    }
    if (!trouve)
        printf(seulementStockBas ? "Aucun produit en stock bas.\n"
                                 : "Aucun produit actif dans le catalogue.\n");
}
