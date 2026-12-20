#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "fichiers.h"

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#else
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#endif

#define TAILLE_CHEMIN   512
#define TAILLE_COMPLETE (TAILLE_CHEMIN + 64)
#define MAGIE           "SFAC"
#define MAX_ELEMENTS    10000000

/* En-tete place au debut de chaque fichier : sert a reconnaitre un fichier
 * StockFacile et a detecter un fichier d'une autre version. */
typedef struct {
    char magie[4];
    int  version;
    int  tailleElement;     /* taille d'une structure, en octets */
    int  nombre;            /* nombre d'elements enregistres */
} EnTete;

static char dossier[TAILLE_CHEMIN] = "";

/* ------------------------------------------------------------------ */
/* Dossier des donnees                                                 */
/* ------------------------------------------------------------------ */

/* Dossier "data" a cote de l'executable */
static void choisirDossierParDefaut(void)
{
    char chemin[TAILLE_CHEMIN];
    char *sep1, *sep2, *sep;
    int ok = 0;

    chemin[0] = '\0';
#ifdef _WIN32
    {
        DWORD n = GetModuleFileNameA(NULL, chemin, (DWORD)sizeof(chemin));
        ok = (n > 0 && n < (DWORD)sizeof(chemin));
    }
#else
    {
        long n = (long)readlink("/proc/self/exe", chemin, sizeof(chemin) - 1);
        if (n > 0)
        {
            chemin[n] = '\0';
            ok = 1;
        }
    }
#endif

    if (ok)
    {
        /* On enleve le nom de l'executable pour garder son dossier */
        sep1 = strrchr(chemin, '/');
        sep2 = strrchr(chemin, '\\');
        sep = sep1;
        if (sep == NULL || (sep2 != NULL && sep2 > sep))
            sep = sep2;
        if (sep == NULL)
            ok = 0;
        else
            *sep = '\0';
    }

    if (ok && strlen(chemin) + 6 <= sizeof(dossier))
    {
        strcpy(dossier, chemin);
        strcat(dossier, "/data");
    }
    else
    {
        strcpy(dossier, "data");
    }
}

const char *cheminDonnees(void)
{
    if (dossier[0] == '\0')
        choisirDossierParDefaut();
    return dossier;
}

void definirDossierDonnees(const char *chemin)
{
    if (chemin != NULL && strlen(chemin) < sizeof(dossier))
        strcpy(dossier, chemin);
}

/* Cree le dossier s'il n'existe pas */
static int preparerDossier(void)
{
    int r;
    const char *chemin = cheminDonnees();

#ifdef _WIN32
    r = _mkdir(chemin);
#else
    r = mkdir(chemin, 0755);
#endif
    return (r == 0 || errno == EEXIST);
}

static void cheminFichier(char *destination, size_t taille, const char *nom)
{
    snprintf(destination, taille, "%s/%s", cheminDonnees(), nom);
}

/* ------------------------------------------------------------------ */
/* Lecture et ecriture d'un tableau de structures                      */
/* ------------------------------------------------------------------ */

/*
 * Lit un fichier et alloue le tableau correspondant.
 * Fichier absent = premier lancement : tableau vide, pas d'erreur.
 */
static int chargerTableau(const char *nom, void **sortie, int *nb, int *cap,
                          size_t taille)
{
    char chemin[TAILLE_COMPLETE];
    FILE *f;
    EnTete e;
    void *tableau;

    *sortie = NULL;
    *nb = 0;
    *cap = 0;

    cheminFichier(chemin, sizeof(chemin), nom);
    f = fopen(chemin, "rb");
    if (f == NULL)
        return (errno == ENOENT) ? FICHIERS_OK : FICHIERS_ERR_OUVERTURE;

    if (fread(&e, sizeof(e), 1, f) != 1 ||
        memcmp(e.magie, MAGIE, 4) != 0 ||
        e.version != FORMAT_VERSION ||
        e.tailleElement != (int)taille ||
        e.nombre < 0 || e.nombre > MAX_ELEMENTS)
    {
        fclose(f);
        return FICHIERS_ERR_FORMAT;
    }

    if (e.nombre == 0)
    {
        fclose(f);
        return FICHIERS_OK;
    }

    tableau = malloc((size_t)e.nombre * taille);
    if (tableau == NULL)
    {
        fclose(f);
        return FICHIERS_ERR_MEMOIRE;
    }

    /* Le fichier doit contenir exactement "nombre" elements */
    if (fread(tableau, taille, (size_t)e.nombre, f) != (size_t)e.nombre ||
        fgetc(f) != EOF)
    {
        free(tableau);
        fclose(f);
        return FICHIERS_ERR_FORMAT;
    }

    fclose(f);
    *sortie = tableau;
    *nb = e.nombre;
    *cap = e.nombre;
    return FICHIERS_OK;
}

/* Ecrit un tableau : fichier temporaire d'abord, puis renommage */
static int enregistrerTableau(const char *nom, const void *tableau, int nb,
                              size_t taille)
{
    char chemin[TAILLE_COMPLETE];
    char temporaire[TAILLE_COMPLETE + 8];
    FILE *f;
    EnTete e;
    int ok;

    cheminFichier(chemin, sizeof(chemin), nom);
    snprintf(temporaire, sizeof(temporaire), "%s.tmp", chemin);

    f = fopen(temporaire, "wb");
    if (f == NULL)
        return FICHIERS_ERR_OUVERTURE;

    memset(&e, 0, sizeof(e));
    memcpy(e.magie, MAGIE, 4);
    e.version = FORMAT_VERSION;
    e.tailleElement = (int)taille;
    e.nombre = nb;

    ok = (fwrite(&e, sizeof(e), 1, f) == 1);
    if (ok && nb > 0)
        ok = (fwrite(tableau, taille, (size_t)nb, f) == (size_t)nb);
    if (fflush(f) != 0)
        ok = 0;
    if (fclose(f) != 0)
        ok = 0;

    if (!ok)
    {
        remove(temporaire);
        return FICHIERS_ERR_ECRITURE;
    }

#ifdef _WIN32
    remove(chemin);     /* sous Windows, rename refuse d'ecraser un fichier */
#endif
    if (rename(temporaire, chemin) != 0)
    {
        remove(temporaire);
        return FICHIERS_ERR_ECRITURE;
    }
    return FICHIERS_OK;
}

/* ------------------------------------------------------------------ */
/* Parametres par defaut                                               */
/* ------------------------------------------------------------------ */
void initialiserParametres(Parametres *parametres)
{
    memset(parametres, 0, sizeof(*parametres));
    strcpy(parametres->nomBoutique, "Ma boutique");
    parametres->periodeConsommation = 30;
    parametres->seuilRuptureJours = 7;
    parametres->joursCouverture = 14;
    parametres->alertePeremption1 = 30;
    parametres->alertePeremption2 = 7;
    parametres->plafondCreditDefaut = 50000;
    parametres->remiseMaxVendeur = 10;
}

/* ------------------------------------------------------------------ */
/* Liberation                                                           */
/* ------------------------------------------------------------------ */
void libererDonnees(Donnees *donnees)
{
    free(donnees->produits);
    free(donnees->clients);
    free(donnees->utilisateurs);
    free(donnees->ventes);
    free(donnees->lignes);
    free(donnees->paiements);
    free(donnees->mouvements);
    memset(donnees, 0, sizeof(*donnees));
}

/* ------------------------------------------------------------------ */
/* Chargement de toutes les donnees                                    */
/* ------------------------------------------------------------------ */

/* Charge un fichier dans un champ de "tmp" ; en cas d'erreur, libere et sort */
#define CHARGER(champ, nbChamp, capChamp, nom, Type)                        \
    do {                                                                    \
        void *liste_ = NULL;                                                \
        code = chargerTableau(nom, &liste_, &nbChamp, &capChamp,            \
                              sizeof(Type));                                \
        if (code != FICHIERS_OK)                                            \
        {                                                                   \
            libererDonnees(&tmp);                                           \
            return code;                                                    \
        }                                                                   \
        champ = (Type *)liste_;                                             \
    } while (0)

int chargerDonnees(Donnees *donnees)
{
    Donnees tmp;
    void *liste = NULL;
    int n = 0, c = 0;
    int code;

    memset(&tmp, 0, sizeof(tmp));
    initialiserParametres(&tmp.params);

    if (!preparerDossier())
        return FICHIERS_ERR_DOSSIER;

    CHARGER(tmp.produits,     tmp.nbProduits,     tmp.capProduits,     "produits.dat",     Produit);
    CHARGER(tmp.clients,      tmp.nbClients,      tmp.capClients,      "clients.dat",      Client);
    CHARGER(tmp.utilisateurs, tmp.nbUtilisateurs, tmp.capUtilisateurs, "utilisateurs.dat", Utilisateur);
    CHARGER(tmp.ventes,       tmp.nbVentes,       tmp.capVentes,       "ventes.dat",       Vente);
    CHARGER(tmp.lignes,       tmp.nbLignes,       tmp.capLignes,       "lignes.dat",       LigneVente);
    CHARGER(tmp.paiements,    tmp.nbPaiements,    tmp.capPaiements,    "paiements.dat",    Paiement);
    CHARGER(tmp.mouvements,   tmp.nbMouvements,   tmp.capMouvements,   "mouvements.dat",   Mouvement);

    /* Parametres : un seul element. Absent = valeurs par defaut. */
    code = chargerTableau("parametres.dat", &liste, &n, &c, sizeof(Parametres));
    if (code != FICHIERS_OK)
    {
        libererDonnees(&tmp);
        return code;
    }
    if (n == 1)
    {
        tmp.params = *(Parametres *)liste;
    }
    else if (n != 0)
    {
        free(liste);
        libererDonnees(&tmp);
        return FICHIERS_ERR_FORMAT;
    }
    free(liste);

    *donnees = tmp;
    return FICHIERS_OK;
}

/* ------------------------------------------------------------------ */
/* Enregistrement de toutes les donnees                                */
/* ------------------------------------------------------------------ */
int enregistrerDonnees(const Donnees *donnees)
{
    int code;

    if (!preparerDossier())
        return FICHIERS_ERR_DOSSIER;

    code = enregistrerTableau("produits.dat", donnees->produits, donnees->nbProduits, sizeof(Produit));
    if (code != FICHIERS_OK) return code;
    code = enregistrerTableau("clients.dat", donnees->clients, donnees->nbClients, sizeof(Client));
    if (code != FICHIERS_OK) return code;
    code = enregistrerTableau("utilisateurs.dat", donnees->utilisateurs, donnees->nbUtilisateurs, sizeof(Utilisateur));
    if (code != FICHIERS_OK) return code;
    code = enregistrerTableau("ventes.dat", donnees->ventes, donnees->nbVentes, sizeof(Vente));
    if (code != FICHIERS_OK) return code;
    code = enregistrerTableau("lignes.dat", donnees->lignes, donnees->nbLignes, sizeof(LigneVente));
    if (code != FICHIERS_OK) return code;
    code = enregistrerTableau("paiements.dat", donnees->paiements, donnees->nbPaiements, sizeof(Paiement));
    if (code != FICHIERS_OK) return code;
    code = enregistrerTableau("mouvements.dat", donnees->mouvements, donnees->nbMouvements, sizeof(Mouvement));
    if (code != FICHIERS_OK) return code;

    return enregistrerTableau("parametres.dat", &donnees->params, 1, sizeof(Parametres));
}

/* ------------------------------------------------------------------ */
/* Messages                                                            */
/* ------------------------------------------------------------------ */
const char *messageErreurFichiers(int code)
{
    switch (code)
    {
        case FICHIERS_OK:
            return "Operation reussie.";
        case FICHIERS_ERR_DOSSIER:
            return "Impossible de creer le dossier des donnees.";
        case FICHIERS_ERR_OUVERTURE:
            return "Impossible d'ouvrir un fichier de donnees.";
        case FICHIERS_ERR_FORMAT:
            return "Un fichier de donnees est abime ou d'une autre version.";
        case FICHIERS_ERR_ECRITURE:
            return "Impossible d'ecrire dans un fichier de donnees.";
        case FICHIERS_ERR_MEMOIRE:
            return "Erreur d'allocation memoire.";
        default:
            return "Erreur inconnue.";
    }
}
