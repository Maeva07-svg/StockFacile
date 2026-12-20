#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include "console.h"

#define TOUCHE_TABULATION 9
#define TOUCHE_RETOUR_ARRIERE 8
#define TOUCHE_SUPPRIMER 127

/* ------------------------------------------------------------------ */
/* Lecture d'une touche sans affichage (Windows ou Linux)              */
/* ------------------------------------------------------------------ */
#ifdef _WIN32
#include <conio.h>

static int lireTouche(void)
{
    return _getch();
}
#else
#include <termios.h>
#include <unistd.h>

static int lireTouche(void)
{
    struct termios ancien, brut;
    int c;

    /* Si l'entree n'est pas un terminal (fichier, redirection) */
    if (tcgetattr(STDIN_FILENO, &ancien) != 0)
        return getchar();

    brut = ancien;
    brut.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &brut);
    c = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &ancien);
    return c;
}
#endif

/* ------------------------------------------------------------------ */
/* Texte                                                               */
/* ------------------------------------------------------------------ */
int saisirTexte(const char *invite, char *destination, int taille)
{
    size_t n;

    if (destination == NULL || taille <= 0)
        return -1;

    if (invite != NULL)
    {
        printf("%s", invite);
        fflush(stdout);
    }

    if (fgets(destination, taille, stdin) == NULL)
    {
        destination[0] = '\0';
        return -1;
    }

    n = strlen(destination);
    if (n > 0 && destination[n - 1] == '\n')
    {
        destination[--n] = '\0';
    }
    else
    {
        /* Ligne trop longue : on jette le reste de la ligne */
        int c;
        while ((c = getchar()) != '\n' && c != EOF)
            ;
    }
    if (n > 0 && destination[n - 1] == '\r')
        destination[--n] = '\0';

    return (int)n;
}

/* ------------------------------------------------------------------ */
/* Entier                                                              */
/* ------------------------------------------------------------------ */
int saisirEntier(const char *invite, int *valeur)
{
    char ligne[32];
    char *fin;
    long v;
    int n;

    n = saisirTexte(invite, ligne, (int)sizeof(ligne));
    if (n < 0)
        return -1;
    if (n == 0)
        return 0;

    errno = 0;
    v = strtol(ligne, &fin, 10);
    while (*fin == ' ' || *fin == '\t')
        fin++;

    if (fin == ligne || *fin != '\0' || errno == ERANGE ||
        v < INT_MIN || v > INT_MAX)
        return 0;

    *valeur = (int)v;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Mot de passe                                                        */
/* ------------------------------------------------------------------ */

/* Affiche les n premiers caracteres : en clair ou sous forme d'etoiles */
static void afficherSaisie(const char *texte, int n, int visible)
{
    int i;
    for (i = 0; i < n; i++)
        putchar(visible ? texte[i] : '*');
    fflush(stdout);
}

/* Efface n caracteres deja affiches */
static void effacerSaisie(int n)
{
    int i;
    for (i = 0; i < n; i++)
        fputs("\b \b", stdout);
    fflush(stdout);
}

int saisirMotDePasse(const char *invite, char *destination, int taille)
{
    int n = 0;
    int visible = 0;
    int c;

    if (destination == NULL || taille <= 0)
        return -1;

    if (invite != NULL)
    {
        printf("%s", invite);
        fflush(stdout);
    }

    for (;;)
    {
        c = lireTouche();

        if (c == EOF)
        {
            if (n == 0)
            {
                destination[0] = '\0';
                return -1;
            }
            break;
        }
        if (c == '\r' || c == '\n')
            break;

#ifdef _WIN32
        /* Touches speciales (fleches...) : deux codes, on ignore les deux */
        if (c == 0 || c == 224)
        {
            lireTouche();
            continue;
        }
#endif

        if (c == TOUCHE_RETOUR_ARRIERE || c == TOUCHE_SUPPRIMER)
        {
            if (n > 0)
            {
                n--;
                effacerSaisie(1);
            }
        }
        else if (c == TOUCHE_TABULATION)
        {
            effacerSaisie(n);
            visible = !visible;
            afficherSaisie(destination, n, visible);
        }
        else if (c >= 32 && c <= 126 && n < taille - 1)
        {
            destination[n++] = (char)c;
            putchar(visible ? c : '*');
            fflush(stdout);
        }
    }

    destination[n] = '\0';
    putchar('\n');
    return n;
}

/* ------------------------------------------------------------------ */
/* Ecran                                                               */
/* ------------------------------------------------------------------ */
void effacerEcran(void)
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void attendreEntree(const char *message)
{
    char ligne[8];

    if (message == NULL)
        message = "Appuyez sur Entree pour continuer...";

    printf("\n%s", message);
    fflush(stdout);
    saisirTexte(NULL, ligne, (int)sizeof(ligne));
}
