#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "identifiants.h"

/* Alphabet des codes : sans I, L, O, 0, 1 pour eviter les confusions */
#define ALPHABET_CODE "ABCDEFGHJKMNPQRSTUVWXYZ23456789"

/* ------------------------------------------------------------------ */
/* Nombres aleatoires                                                  */
/* ------------------------------------------------------------------ */
static void initialiserAleatoire(void)
{
    static int fait = 0;

    if (!fait)
    {
        srand((unsigned)time(NULL) ^ (unsigned)clock());
        fait = 1;
    }
}

/* ------------------------------------------------------------------ */
/* Format des identifiants                                             */
/* ------------------------------------------------------------------ */
const char *prefixeRole(Role role)
{
    return (role == ROLE_GERANT) ? PREFIXE_GERANT : PREFIXE_VENDEUR;
}

const char *exempleIdentifiant(Role role)
{
    return (role == ROLE_GERANT) ? "GER-MARIE24" : "VEN-PAUL07";
}

static int estMajusculeOuChiffre(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

int identifiantRespecteFormat(const char *identifiant, Role role)
{
    const char *prefixe = prefixeRole(role);
    size_t lp = strlen(prefixe);
    size_t n = strlen(identifiant);
    size_t i, longueurSuffixe;

    if (n <= lp + 1)
        return 0;
    if (strncmp(identifiant, prefixe, lp) != 0 || identifiant[lp] != '-')
        return 0;

    longueurSuffixe = n - lp - 1;
    if (longueurSuffixe < SUFFIXE_LONGUEUR_MIN ||
        longueurSuffixe > SUFFIXE_LONGUEUR_MAX)
        return 0;

    for (i = lp + 1; i < n; i++)
    {
        if (!estMajusculeOuChiffre(identifiant[i]))
            return 0;
    }
    return 1;
}

void mettreEnMajuscules(char *texte)
{
    for (; *texte != '\0'; texte++)
    {
        if (*texte >= 'a' && *texte <= 'z')
            *texte = (char)(*texte - 'a' + 'A');
    }
}

/* ------------------------------------------------------------------ */
/* Identifiants proposes                                               */
/* ------------------------------------------------------------------ */

/* Retourne 1 si l'identifiant est deja utilise (compte actif ou non) */
static int identifiantDejaPris(const Donnees *donnees, const char *identifiant)
{
    int i;

    for (i = 0; i < donnees->nbUtilisateurs; i++)
    {
        if (strcmp(donnees->utilisateurs[i].identifiant, identifiant) == 0)
            return 1;
    }
    return 0;
}

void proposerIdentifiants(const Donnees *donnees, Role role,
                          char propositions[NB_PROPOSITIONS][TAILLE_IDENTIFIANT])
{
    int i, j, essais, doublon;

    initialiserAleatoire();

    for (i = 0; i < NB_PROPOSITIONS; i++)
    {
        essais = 0;
        do
        {
            essais++;
            if (essais <= 1000)
                snprintf(propositions[i], TAILLE_IDENTIFIANT, "%s-%04d",
                         prefixeRole(role), 1000 + rand() % 9000);
            else    /* tous les nombres a 4 chiffres sont pris : 6 chiffres */
                snprintf(propositions[i], TAILLE_IDENTIFIANT, "%s-%06d",
                         prefixeRole(role), 100000 + rand() % 900000);

            doublon = identifiantDejaPris(donnees, propositions[i]);
            for (j = 0; j < i && !doublon; j++)
            {
                if (strcmp(propositions[i], propositions[j]) == 0)
                    doublon = 1;
            }
        } while (doublon);
    }
}

/* ------------------------------------------------------------------ */
/* Code de recuperation                                                */
/* ------------------------------------------------------------------ */
void genererCodeRecuperation(char *destination)
{
    const char *alphabet = ALPHABET_CODE;
    int longueurAlphabet = (int)strlen(alphabet);
    int i, k = 0;

    initialiserAleatoire();

    for (i = 0; i < LONGUEUR_CODE_RECUP; i++)
    {
        if (i == 4)
            destination[k++] = '-';
        destination[k++] = alphabet[rand() % longueurAlphabet];
    }
    destination[k] = '\0';
}

int normaliserCodeRecuperation(const char *saisie, char *destination, int taille)
{
    int n = 0;

    for (; *saisie != '\0' && n < taille - 1; saisie++)
    {
        char c = *saisie;

        if (c >= 'a' && c <= 'z')
            c = (char)(c - 'a' + 'A');
        if (estMajusculeOuChiffre(c))
            destination[n++] = c;
    }
    destination[n] = '\0';
    return n;
}
