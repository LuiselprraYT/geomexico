#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LUGARES 70
#define CLAVE_XOR 0x5A

typedef struct
{
    int id;
    char nombre[64];
    char estado[64];
    char epoca[64];
    char pista[256];
    char ficha[512];
    char ruta[128];
    int x;
    int y;
} Lugar;

typedef struct
{
    int id;
    long offset;
} EntradaIndice;

void aplicarXOR(void *datos, size_t tamano)
{
    unsigned char *bytes = (unsigned char *)datos;
    for (size_t i = 0; i < tamano; i++)
    {
        bytes[i] ^= (CLAVE_XOR + (i % 31));
    }
}

int main(void)
{
    FILE *txt = fopen("lugares.txt", "r");
    if (!txt)
    {
        printf("no se pudo abrir lugares.txt\n");
        return 1;
    }

    FILE *bin = fopen("assets/lugares.bin", "wb");
    FILE *idx = fopen("assets/indice.bin", "wb");
    if (!bin || !idx)
    {
        printf("Error: no se pudieron crear los archivos .bin en assets/\n");
        return 1;
    }

    Lugar lugares[MAX_LUGARES];
    int total = 0;
    char linea[1200];

    while (fgets(linea, sizeof(linea), txt) && total < MAX_LUGARES)
    {
        linea[strcspn(linea, "\r\n")] = 0;
        if (strlen(linea) < 5)
            continue;

        memset(&lugares[total], 0, sizeof(Lugar));

        char *tok = strtok(linea, "|");
        if (!tok)
            continue;
        lugares[total].id = atoi(tok);

        strncpy(lugares[total].nombre, strtok(NULL, "|"), sizeof(lugares[total].nombre) - 1);
        strncpy(lugares[total].estado, strtok(NULL, "|"), sizeof(lugares[total].estado) - 1);
        strncpy(lugares[total].epoca, strtok(NULL, "|"), sizeof(lugares[total].epoca) - 1);
        strncpy(lugares[total].pista, strtok(NULL, "|"), sizeof(lugares[total].pista) - 1);
        strncpy(lugares[total].ficha, strtok(NULL, "|"), sizeof(lugares[total].ficha) - 1);
        strncpy(lugares[total].ruta, strtok(NULL, "|"), sizeof(lugares[total].ruta) - 1);
        lugares[total].x = atoi(strtok(NULL, "|"));
        lugares[total].y = atoi(strtok(NULL, "|"));

        total++;
    }
    fclose(txt);

    fwrite(&total, sizeof(int), 1, idx);

    for (int i = 0; i < total; i++)
    {
        EntradaIndice entrada;
        entrada.id = lugares[i].id;
        entrada.offset = ftell(bin);

        Lugar copia = lugares[i];
        aplicarXOR(&copia, sizeof(Lugar));

        fwrite(&copia, sizeof(Lugar), 1, bin);
        fwrite(&entrada, sizeof(EntradaIndice), 1, idx);
    }

    fclose(bin);
    fclose(idx);

    printf("Compilacion exitosa: %d lugares guardados en assets/lugares.bin y assets/indice.bin\n", total);
    return 0;
}