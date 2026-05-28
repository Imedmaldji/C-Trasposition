#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Fonction pour afficher un message d'erreur et quitter
void error_exit(const char *message) {
    perror(message);
    exit(EXIT_FAILURE);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <source_file> <transposition_k>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *source_file = argv[1];
    int k = atoi(argv[2]);

    if (k <= 0) {
        fprintf(stderr, "La valeur de transposition k doit être un entier positif.\n");
        return EXIT_FAILURE;
    }

    // Ouverture du fichier source en mode lecture binaire
    FILE *source = fopen(source_file, "rb");
    if (!source) {
        error_exit("Erreur lors de l'ouverture du fichier source");
    }

    // Calculer la taille du fichier source avec une boucle while
    long file_size = 0;
    while (fgetc(source) != EOF) {
        file_size++;
    }
    rewind(source); // Retour au début du fichier

    if (file_size == 0) {
        fprintf(stderr, "Le fichier source est vide.\n");
        fclose(source);
        return EXIT_FAILURE;
    }

    // Lecture complète du fichier source en mémoire
    char *buffer = (char *)malloc(file_size);
    if (!buffer) {
        fclose(source);
        error_exit("Erreur d'allocation de mémoire");
    }

    fread(buffer, 1, file_size, source);
    fclose(source);

    // Création des fichiers de sortie
    FILE **output_files = (FILE **)malloc(k * sizeof(FILE *));
    if (!output_files) {
        free(buffer);
        error_exit("Erreur d'allocation de mémoire pour les fichiers de sortie");
    }

    char output_filename[256];
    for (int i = 1; i <= k; i++) {
        snprintf(output_filename, sizeof(output_filename), "Fichier_%d", i);
        output_files[i] = fopen(output_filename, "wb");
        if (!output_files[i]) {
            fprintf(stderr, "Erreur lors de l'ouverture du fichier de sortie: %s\n", output_filename);
            for (int j = 0; j < i; j++) {
                fclose(output_files[j]);
            }
            free(output_files);
            free(buffer);
            return EXIT_FAILURE;
        }
    }

    // Transposition des données
    for (long i = 0; i < file_size; i++) {
        fputc(buffer[i], output_files[i % k]);
    }

    // Fermeture des fichiers de sortie
    for (int i = 0; i < k; i++) {
        fclose(output_files[i]);
    }

    // Libération de la mémoire
    free(output_files);
    free(buffer);

    printf("Transposition effectuée avec succès sur %d fichiers.\n", k);
    return EXIT_SUCCESS;
}
