#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void error_exit(const char *message) {
    perror(message);
    exit(EXIT_FAILURE);
}

int compare(const void *a, const void *b) {
    return (*(char *)a - *(char *)b);
}

void compute_column_order(const char *password, int k, int *column_order) {
    char *sorted_password = strdup(password);
    if (!sorted_password) {
        error_exit("Erreur d'allocation mémoire pour le mot de passe trié");
    }
    qsort(sorted_password, k, sizeof(char), compare);
    for (int i = 0; i < k; i++) {
        for (int j = 0; j < k; j++) {
            if (password[j] == sorted_password[i] && column_order[j] == -1) {
                column_order[j] = i;
                break;
            }
        }
    }
    free(sorted_password);
}

void transposer(const char *source_file, const char *password) {
    FILE *source = fopen(source_file, "rb");
    if (!source) {
        perror("Erreur lors de l'ouverture du fichier source");
        exit(EXIT_FAILURE);
    }

    // Lire le contenu du fichier source
    fseek(source, 0, SEEK_END);
    long file_size = ftell(source);
    fseek(source, 0, SEEK_SET);
    
    char *buffer = malloc(file_size);
    if (!buffer) {
        perror("Erreur d'allocation de mémoire");
        exit(EXIT_FAILURE);
    }
    fread(buffer, 1, file_size, source);
    fclose(source);

    // Créer les fichiers de sortie (output_1.bin, output_2.bin, ...)
    FILE **output_files = malloc(strlen(password) * sizeof(FILE *));
    for (int i = 0; i < strlen(password); i++) {
        char output_filename[256];
        snprintf(output_filename, sizeof(output_filename), "fichier_%d", i+1);
        output_files[i] = fopen(output_filename, "wb");
        if (!output_files[i]) {
            perror("Erreur lors de l'ouverture du fichier de sortie");
            exit(EXIT_FAILURE);
        }
    }

    // Répartition du contenu dans les fichiers de sortie selon la transposition
    for (long i = 0; i < file_size; i++) {
        fputc(buffer[i], output_files[i % strlen(password)]);
    }

    // Fermer les fichiers
    for (int i = 0; i < strlen(password); i++) {
        fclose(output_files[i]);
    }

    free(buffer);
    free(output_files);
}


void detransposition(const char *password, const char *output_file) {
    int k = strlen(password);
    int *column_order = malloc(k * sizeof(int));
    if (!column_order) {
        error_exit("Erreur d'allocation mémoire pour l'ordre des colonnes");
    }
    for (int i = 0; i < k; i++) column_order[i] = -1;

    compute_column_order(password, k, column_order);

    // Ouvrir les fichiers générés
    FILE **input_files = malloc(k * sizeof(FILE *));
    if (!input_files) {
        free(column_order);
        error_exit("Erreur d'allocation mémoire pour les fichiers d'entrée");
    }

    char input_filename[256];
    for (int i = 0; i < k; i++) {
        snprintf(input_filename, sizeof(input_filename), "fichier_%d", i + 1);
        input_files[i] = fopen(input_filename, "rb");
        if (!input_files[i]) {
            fprintf(stderr, "Erreur lors de l'ouverture du fichier : %s\n", input_filename);
            for (int j = 0; j < i; j++) fclose(input_files[j]);
            free(input_files);
            free(column_order);
            return;
        }
    }

    // Trouver la taille des fichiers
    fseek(input_files[0], 0, SEEK_END);
    long part_size = ftell(input_files[0]);
    rewind(input_files[0]);

    // Ouvrir le fichier de sortie
    FILE *output = fopen(output_file, "wb");
    if (!output) {
        error_exit("Erreur lors de l'ouverture du fichier de sortie");
    }

    // Détransposer
    long i = 0;
    char ch;
    while (1) {
        int col = column_order[i % k];
        if (fread(&ch, 1, 1, input_files[col]) == 1) {
            fputc(ch, output);
        } else {
            break; // Fin de fichier
        }
        i++;
    }

    // Fermeture des fichiers
    fclose(output);
    for (int i = 0; i < k; i++) {
        fclose(input_files[i]);
    }
    free(input_files);
    free(column_order);

    printf("Détransposition terminée.\n");
}

int main(int argc, char *argv[]) {
    if (argc < 3 || argc > 4) {
        fprintf(stderr, "Usage: %s [-d] <source_file> <password>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int detranspose = (strcmp(argv[1], "-d") == 0);
    const char *source_file = argv[detranspose ? 2 : 1];
    const char *password = argv[detranspose ? 3 : 2];

    if (detranspose) {
        detransposition(password, source_file);
    } else {
        transposer(source_file, password);
    }

    return EXIT_SUCCESS;
}
