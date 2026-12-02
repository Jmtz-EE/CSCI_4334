// TODO Your name: Jesus Martinez

#include <stdio.h> // printf()
#include <stdlib.h> // atoi(), exit(), ...
#include <string.h> // strtok(), strcmp(), ...
#include <pthread.h> // pthread types and functions 

#define MAX_LINE_LENGTH 255
#define MAX_DICTIONARY_SIZE 202412

char dictionary[MAX_DICTIONARY_SIZE][MAX_LINE_LENGTH];
int dictionary_size = 0;

void *check_word(void *arg) {
    char *word = (char *) arg;
    int i;
    // TODO find in the dictionary if the word exists, if it does print %word% is spelled correctly.
    for (i = 0; i < dictionary_size; i++)
    {
        if (strcmp(word, dictionary[i]) == 0)
        {
            printf("%s is spelled correctly.\n", word); 
            pthread_exit(NULL); 
        }
    }

    // TODO if it does not then print %word% is spelled incorrectly.
    printf("%s is spelled incorrectly.\n", word); 
    pthread_exit(NULL);
}

int main() {
    char line[MAX_LINE_LENGTH];
    pthread_t thread; // How many threads do you think we need?
    //Added enough to crate one worker per word ie line length at worst case
    pthread_t threads[MAX_LINE_LENGTH];
    char *words[MAX_LINE_LENGTH];
    
    FILE *dictionary_file = fopen("dictionary.txt", "r");
    if (dictionary_file == NULL) {
        printf("Error: cannot open dictionary file\n");
        exit(EXIT_FAILURE);
    }
    while (dictionary_size < MAX_DICTIONARY_SIZE &&
           fgets(dictionary[dictionary_size], sizeof dictionary[0], dictionary_file) != NULL) {
        dictionary[dictionary_size][strcspn(dictionary[dictionary_size], "\r\n")] = '\0';
        dictionary_size++;
    }

    if (dictionary_size == MAX_DICTIONARY_SIZE && fgetc(dictionary_file) != EOF) {
        fprintf(stderr, "Error: dictionary exceeds the maximum of %d entries\n", MAX_DICTIONARY_SIZE);
        fclose(dictionary_file);
        return EXIT_FAILURE;
    }
   


    fclose(dictionary_file);
    printf("Enter a line of text: ");
    // TODO get the user input using fgets until the user enters a single dot
    // for every word create a thread that checks the spelling of that word.

    while (fgets(line, sizeof(line), stdin) != NULL) //My note: so i can keep it runnign as long as there is input 
    {
        
    line[strcspn(line, "\r\n")] = '\0';

    if (strcmp(line, ".") == 0) 
    {
        break;
    }

    int thread_count = 0;
    char *saveptr;
    char *word = strtok_r(line, " \t", &saveptr);

    while (word != NULL) 
    {
        words[thread_count] = malloc(strlen(word) + 1); //My note: same as in the calculator need +1 for the \0
        strcpy(words[thread_count], word); 

        pthread_create(&threads[thread_count], NULL, check_word, words[thread_count]);
        //My note: will create thread to check word with input word at that thread count index 

        thread_count++;
        word = strtok_r(NULL, " \t", &saveptr); 
    }

    for (int i = 0; i < thread_count; i++) 
    {
        pthread_join(threads[i], NULL);
        free(words[i]);
    }

    printf("Enter a line of text: ");
}
   
    
    pthread_exit(NULL);
}