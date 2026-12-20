#include <stddef.h>
#include <stdint.h>
#include "hachage.h"

/* Constantes de l'algorithme FNV-1a 32 bits */
#define FNV_DEPART  2166136261u
#define FNV_PREMIER 16777619u

unsigned long hacherMotDePasse(const char *identifiant, const char *motDePasse)
{
    uint32_t h = FNV_DEPART;
    const unsigned char *p;
    int tour;

    if (identifiant == NULL)
        identifiant = "";
    if (motDePasse == NULL)
        motDePasse = "";

    for (tour = 0; tour < NB_TOURS_HACHAGE; tour++)
    {
        /* Le sel : l'identifiant */
        for (p = (const unsigned char *)identifiant; *p != '\0'; p++)
        {
            h ^= *p;
            h *= FNV_PREMIER;
        }

        /* Separateur qui change a chaque tour */
        h ^= (uint32_t)(tour & 0xFF);
        h *= FNV_PREMIER;

        /* Le mot de passe */
        for (p = (const unsigned char *)motDePasse; *p != '\0'; p++)
        {
            h ^= *p;
            h *= FNV_PREMIER;
        }
    }

    return (unsigned long)h;
}
