#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpi.h>

#define nLines 9
#define nCharsPerLine 33
#define nRotors 2

int ciphered[nLines][nCharsPerLine] = {
    {65,63,59,89,50,117,131,56,142,132,131,64,153,133,154,139,146,145,160,80,161,162,86,172,162,161,94,183,163,176,178,187,120},
    {57,65,57,87,48,115,129,54,140,130,129,62,134,139,150,139,72,158,148,143,164,82,150,171,170,168,175,94,161,169,165,175,182},
    {53,57,53,125,128,46,132,122,121,54,123,137,136,130,76,66,152,142,141,74,152,151,151,154,168,86,172,162,157,178,96,164,182},
    {61,70,60,122,129,124,138,57,143,133,132,65,135,134,158,151,87,77,163,153,152,85,159,168,173,171,95,181,171,166,187,105,194},
    {55,58,54,108,120,116,132,51,137,127,126,59,144,139,134,136,149,140,155,158,89,79,165,155,154,87,172,163,166,164,173,167,101},
    {61,58,56,129,119,114,135,53,126,142,124,143,131,148,67,153,143,142,75,159,148,146,159,162,170,89,170,163,95,174,168,179,117},
    {57,65,57,87,48,130,128,123,124,129,129,62,141,155,68,146,145,144,145,78,145,160,152,86,160,169,170,173,178,98,184,181,104},
    {67,64,60,133,123,122,55,103,132,132,135,149,8252,152,71,128,140,161,146,153,95,85,157,168,173,93,179,169,172,184,103,183,180},
    {57,56,54,114,117,131,49,116,131,123,57,124,137,139,65,151,141,140,73,153,150,150,153,167,168,87,173,170,93,162,176,176,170}
};

// Función original para imprimir el texto
void printNumbersAsString(int lines[nLines][nCharsPerLine])
{
    for (int idx = 0; idx < nLines; idx++)
    {
        char line[nCharsPerLine + 1];

        for (int idx2 = 0; idx2 < nCharsPerLine; idx2++)
        {
            line[idx2] = lines[idx][idx2];
        }

        line[nCharsPerLine] = '\0';

        printf("%s\n", line);
    }
}

// Función original de descifrado
void decipher(int line[], int key, int rawData[nCharsPerLine])
{
    for (int idx = 0; idx < nCharsPerLine; idx++)
    {
        rawData[idx] = line[idx];
    }

    int* rotorKeys = (int*)malloc(sizeof(int) * nRotors);
    int remainder = key;

    for (int idx = 0; idx < nRotors; idx++)
    {
        int divisor = pow(10, (nRotors - (1 + idx)));

        rotorKeys[idx] = (int)(remainder / divisor);
        remainder = (int)(remainder % divisor);
    }

    for (int rotorIdx = 0; rotorIdx < nRotors; rotorIdx++)
    {
        int displacement = rotorKeys[rotorIdx];

        for (int idx = 0; idx < nCharsPerLine; idx++)
        {
            rawData[idx] = rawData[idx] - displacement++;
        }
    }

    free(rotorKeys);
}

// Descifrado de una línea mediante fuerza bruta
int descifrarLinea(int fila, int resultado[nCharsPerLine])
{
    int primeraClave = (int)pow(10, nRotors - 1);
    int limiteClave = (int)pow(10, nRotors);

    for (int clave = primeraClave; clave < limiteClave; clave++)
    {
        int numeros[nCharsPerLine];

        decipher(ciphered[fila], clave, numeros);

        char texto[nCharsPerLine];

        for (int j = 0; j < nCharsPerLine; j++)
        {
            texto[j] = (char)numeros[j];
        }

        char claveTexto[nRotors + 1];

        snprintf(claveTexto, sizeof(claveTexto), "%d", clave);

        if (strncmp(claveTexto, texto, nRotors) == 0)
        {
            for (int j = 0; j < nCharsPerLine; j++)
            {
                resultado[j] = numeros[j];
            }

            return clave;
        }
    }

    return -1;
}

// CASO 5: Peer-to-peer con MPI_Reduce
int peerToPeer(int rank, int size)
{
    // PASO 1: Reparto estático entre todos los procesos
    int base = nLines / size;
    int resto = nLines % size;
    int cantidad = base;
    int inicio = rank * base;

    if (rank < resto)
    {
        cantidad++;
        inicio += rank;
    }
    else
    {
        inicio += resto;
    }

    // PASO 2: Inicialización de los resultados locales
    int clavesLocales[nLines] = {0};
    int textoLocal[nLines][nCharsPerLine] = {0};

    // Resultados finales
    int clavesFinales[nLines] = {0};
    int deciphered[nLines][nCharsPerLine] = {0};

    // El proceso 0 imprime la entrada
    if (rank == 0)
    {
        printf("ESTO ES LA ENTRADA: \n");

        printNumbersAsString(ciphered);

        printf("\n\nDESCIFRANDO...: \n");
    }

    // PASO 3: Cada proceso descifra sus líneas
    for (int fila = inicio; fila < inicio + cantidad; fila++)
    {
        int clave = descifrarLinea(fila, textoLocal[fila]);

        if (clave != -1)
        {
            clavesLocales[fila] = clave;
        }
    }

    // PASO 4: Reducción de las claves
    MPI_Reduce(
        clavesLocales,
        clavesFinales,
        nLines,
        MPI_INT,
        MPI_SUM,
        0,
        MPI_COMM_WORLD
    );

    // PASO 5: Reducción de las líneas descifradas
    MPI_Reduce(
        textoLocal,
        deciphered,
        nLines * nCharsPerLine,
        MPI_INT,
        MPI_SUM,
        0,
        MPI_COMM_WORLD
    );

    // PASO 6: El proceso 0 muestra los resultados
    if (rank == 0)
    {
        for (int i = 0; i < nLines; i++)
        {
            if (clavesFinales[i] == 0)
            {
                fprintf(stderr,
                        "No se encontro clave para la fila %d\n", i);

                return 1;
            }

            printf("Descifrada linea %d con clave %d\n",
                   i, clavesFinales[i]);
        }

        printf("\nESTO ES LA SALIDA:\n");

        printNumbersAsString(deciphered);

        printf("\n\n");
    }

    return 0;
}

// Función principal
int main(int argc, char *argv[])
{
    int rank;
    int size;

    MPI_Init(&argc, &argv);

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int resultado = peerToPeer(rank, size);

    MPI_Finalize();

    return resultado;
}