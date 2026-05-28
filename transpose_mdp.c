#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Structure pour garder la lettre du mot de passe et son indice original
typedef struct {
    char letter;
    int original_index;
} PasswordChar;

// Comparateur pour trier les lettres du mot de passe
int compare(const void *a, const void *b) {
    PasswordChar *char1 = (PasswordChar *)a;
    PasswordChar *char2 = (PasswordChar *)b;

    if (char1->letter < char2->letter) return -1;
    if (char1->letter > char2->letter) return 1;

    // Si les lettres sont égales, on compare par l'indice original
    return char1->original_index - char2->original_index;
}

// Fonction pour afficher un message d'erreur et quitter
void error_exit(const char *message) {
    perror(message);
    exit(EXIT_FAILURE);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <source_file> <password>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *source_file = argv[1];
    const char *password = argv[2];
    int k = strlen(password);

    if (k <= 0) {
        fprintf(stderr, "Le mot de passe doit contenir au moins un caractère.\n");
        return EXIT_FAILURE;
    }

    // Construire l'ordre des colonnes basé sur le mot de passe
    PasswordChar *password_chars = (PasswordChar *)malloc(k * sizeof(PasswordChar));
    if (!password_chars) {
        error_exit("Erreur d'allocation de mémoire pour le mot de passe");
    }
    for (int i = 0; i < k; i++) {
        password_chars[i].letter = password[i];
        password_chars[i].original_index = i;
    }
    qsort(password_chars, k, sizeof(PasswordChar), compare);

    int *column_order = (int *)malloc(k * sizeof(int));
    if (!column_order) {
        free(password_chars);
        error_exit("Erreur d'allocation de mémoire pour l'ordre des colonnes");
    }
    for (int i = 0; i < k; i++) {
        column_order[i] = password_chars[i].original_index;
    }
    free(password_chars);

    // Ouverture du fichier source en mode lecture binaire
    FILE *source = fopen(source_file, "rb");
    if (!source) {
        free(column_order);
        error_exit("Erreur lors de l'ouverture du fichier source");
    }

    // Calculer la taille du fichier source
    long file_size = 0;
    while (fgetc(source) != EOF) {
        file_size++;
    }
    rewind(source); // Retour au début du fichier

    if (file_size == 0) {
        fprintf(stderr, "Le fichier source est vide.\n");
        fclose(source);
        free(column_order);
        return EXIT_FAILURE;
    }

    // Lecture complète du fichier source en mémoire
    char *buffer = (char *)malloc(file_size);
    if (!buffer) {
        fclose(source);
        free(column_order);
        error_exit("Erreur d'allocation de mémoire");
    }
    fread(buffer, 1, file_size, source);
    fclose(source);

    // Création des fichiers de sortie
    FILE **output_files = (FILE **)malloc(k * sizeof(FILE *));
    if (!output_files) {
        free(buffer);
        free(column_order);
        error_exit("Erreur d'allocation de mémoire pour les fichiers de sortie");
    }

    char output_filename[256];
    for (int i = 0; i < k; i++) {
        snprintf(output_filename, sizeof(output_filename), "fichier_%d", i + 1);
        output_files[i] = fopen(output_filename, "wb");
        if (!output_files[i]) {
            fprintf(stderr, "Erreur lors de l'ouverture du fichier de sortie: %s\n", output_filename);
            for (int j = 0; j < i; j++) {
                fclose(output_files[j]);
            }
            free(output_files);
            free(buffer);
            free(column_order);
            return EXIT_FAILURE;
        }
    }

    // Transposition des données en fonction de l'ordre du mot de passe
    for (long i = 0; i < file_size; i++) {
        int col = i % k;
        fputc(buffer[i], output_files[column_order[col]]);
    }

    // Fermeture des fichiers de sortie
    for (int i = 0; i < k; i++) {
        fclose(output_files[i]);
    }

    // Libération de la mémoire
    free(output_files);
    free(buffer);
    free(column_order);

    printf("Transposition avec mot de passe effectuée avec succès sur %d fichiers.\n", k);
    return EXIT_SUCCESS;
}
