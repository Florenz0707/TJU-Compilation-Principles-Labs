#include <stdio.h>
#include <stdlib.h>
#include "parser.h"

// Function to read an entire file into a string buffer
char* read_file(const char* filepath) {
    FILE* file = fopen(filepath, "rb");
    if (file == NULL) {
        fprintf(stderr, "Error: Could not open file '%s'\n", filepath);
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    fseek(file, 0, SEEK_SET);

    char* buffer = (char*)malloc(length + 1);
    if (buffer == NULL) {
        fprintf(stderr, "Error: Could not allocate memory for file content\n");
        fclose(file);
        return NULL;
    }

    fread(buffer, 1, length, file);
    buffer[length] = '\0';

    fclose(file);
    return buffer;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <source_file>\n", argv[0]);
        return 1;
    }

    const char* filepath = argv[1];
    printf("--- C-- LL(1) Parser ---\n");
    printf("Parsing file: %s\n", filepath);

    char* source_code = read_file(filepath);
    if (source_code == NULL) {
        return 1;
    }

    // Run the parser
    parse(source_code);

    // Clean up
    free(source_code);

    return 0;
}
