#include <pthread.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

//defines for unbounded buffer
#define BUFF_SIZE 50000
#define NUM_SIZE 49999 

//initialize buffers
char buff1[BUFF_SIZE];
char buff2[BUFF_SIZE];
char buff3[BUFF_SIZE];

//counts for items in buffers
int count1 = 0;
int count2 = 0;
int count3 = 0;

//indicies for producers and consumers in each buffer
int prod1 = 0;
int con1 = 0;
int prod2 = 0;
int con2 = 0;
int prod3 = 0;
int con3 = 0;

//mutexes and signals
pthread_mutex_t mutex1 = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex2 = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex3 = PTHREAD_MUTEX_INITIALIZER;

pthread_cond_t nonempty1 = PTHREAD_COND_INITIALIZER;
pthread_cond_t nonempty2 = PTHREAD_COND_INITIALIZER;
pthread_cond_t nonempty3 = PTHREAD_COND_INITIALIZER;

//boolean for stop indication
int running = 1;

//int for index of stop signal (for output)
int stop_sig = 50002;



void* input(void* args) {
    //initializations for fgets
    char* stop = "STOP\n";
    int n = 1000;

    while (running) {
        char* buff = (char*)malloc(1000 * sizeof(char));
        fgets(buff, n, stdin); //get input from stdin

        pthread_mutex_lock(&mutex1); //locks mutex one
        // CRITICAL SECTION

        //puts fgets return into buffer one
        for (int i = 0; i < strlen(buff); i++) {
            buff1[prod1] = buff[i];
            prod1 += 1; //inc index for producer one
        }
        count1 += strlen(buff); //inc count of characters in buffer one

        if (strcmp(buff, stop) == 0) { //checks if stop str recieved
            stop_sig = prod1; //the index after STOP\n
            pthread_cond_signal(&nonempty1);
            pthread_mutex_unlock(&mutex1);
            break;
        }
        // END OF CRITICAL SECTION
        pthread_cond_signal(&nonempty1); //tells consumer thread buffer is NE
        pthread_mutex_unlock(&mutex1); //unlocks mutex one

    }
    return NULL;
}


void* lineSep(void* args) {
    char nl[1] = "\n"; //newline character
    char space[1] = " "; //space character

    while (running) {
        char* buff = (char*)malloc(1000 * sizeof(char));
        pthread_mutex_lock(&mutex1); //locks mutex one
        while (count1 == 0) {
            //waits for buffer one to have something in it
            pthread_cond_wait(&nonempty1, &mutex1); //unlocks mutex and waits
        }

        //added in case threads blocks and waits after stop sig recieved
        if (running == 0) {
            break;
        }
        //CRITICAL SECTION

        //take input out of buffer one
        for (int i = 0; i < count1; i++) {
            buff[i] = buff1[con1];
            con1 += 1;
        }
        buff[count1] = '\0';
        count1 -= strlen(buff);

        // END OF CRITICAL SECTION
        pthread_mutex_unlock(&mutex1); //unlocks mutex one

        //interates through each part of string. if newline char, replace with
        //a space character
        for (int j = 0; j < strlen(buff); j++) {
            if (buff[j] == nl[0]) {
                buff[j] = space[0];
            }
        }

        pthread_mutex_lock(&mutex2); //locks mutex two
        // CRITICAL SECTION
        
        //puts converted string into buffer two
        for (int k = 0; k < strlen(buff); k++) {
            buff2[prod2] = buff[k];
            prod2 += 1; //inc index for producer two
        }
        count2 += strlen(buff);
        
        if (prod2 >= stop_sig || running == 0) { //checks if stop str recieved
            pthread_cond_signal(&nonempty2);
            pthread_mutex_unlock(&mutex2);
            break;
        }
        // END OF CRITICAL SECTION
        pthread_cond_signal(&nonempty2); //tells consumer thread buffer is NE
        pthread_mutex_unlock(&mutex2); //unlocks mutex two
    }
    return NULL;
}


void* plusSigns(void* args) {
    char* plusSigns = "++";
    char* carat = "^";
    int total_ps = 0;

    while (running) {
        char* buff = (char*)malloc(1000 * sizeof(char));
        pthread_mutex_lock(&mutex2); //locks mutex two
        while (count2 == 0) {
            //waits for buffer two to have something in it
            pthread_cond_wait(&nonempty2, &mutex2); //unlocks mutex and waits
        }

        //added in case thread blocks and waits after stop recieved
        if (running == 0) {
            break;
        }
        // CRITICAL SECTION

        //take input out of buffer two
        for (int i = 0; i < count2; i++) {
            buff[i] = buff2[con2];
            con2 += 1;
        }
        buff[count2] = '\0';
        count2 -= strlen(buff);

        // END OF CRITICAL SECTION
        pthread_mutex_unlock(&mutex2); //unlocks mutex two

        //converion of two plus signs to singular carat
        char* return_buff; //pointer to string to put in buffer three
        char* idx; //keeps track of where next ++ is
        char* temp; //temporary pointer, serves multiple purposes
        int front; //distance between consecutive plus signs
        int count; //the number of double plus signs

        idx = buff;
        //counting number of double plus signs in string
        for (count = 0; (temp = strstr(idx, plusSigns)); ++count) {
            idx = temp + 2;
        }

        //prepping return buffer with right amount of space
        temp = return_buff = malloc(strlen(buff) - 1 * count + 1);
        total_ps += count;
        
        if (con2 >= stop_sig) {
            stop_sig -= total_ps; //recalculates correct num of chars for stop sig
        }

        while (count--) { //looks for all iterations of ++
            idx = strstr(buff, plusSigns);
            front = idx - buff; //pointer arithmetic
            temp = strncpy(temp, buff, front) + front;
            temp = strcpy(temp, carat) + 1;
            buff += front + 2; //moves to next ++
        }

        strcpy(temp, buff);
        //return_buff now holds correct string
        
        pthread_mutex_lock(&mutex3); //locks mutex three
        // CRITICAL SECTION
        
        //puts converted string into buffer three
        for (int k = 0; k < strlen(return_buff); k++) {
            buff3[prod3] = return_buff[k];
            prod3 += 1; //inc index for producer three
        }
        count3 += strlen(return_buff);
        
        if (prod3 >= stop_sig || running == 0) { //checks if stop str recieved
            pthread_cond_signal(&nonempty3);
            pthread_mutex_unlock(&mutex3);
            break;
        }
        // END OF CRITICAL SECTION
        pthread_cond_signal(&nonempty3); //tells consumer thread buffer is NE
        pthread_mutex_unlock(&mutex3); //unlocks mutex three

        }
    return NULL;
}


void* output(void* args) {
    char* buff = (char*)malloc(50000 * sizeof(char));
    int idx = 0;
    int chars_printed = 0;

    while (running) {
        int orig_len = strlen(buff);
        pthread_mutex_lock(&mutex3); //locks mutex three
        while (count3 == 0) {
            //waits for buffer two to have something in it
            pthread_cond_wait(&nonempty3, &mutex3); //unlocks mutex and waits
        }
        // CRITICAL SECTION
        
        //take input out of buffer three
        for (int i = 0; i < count3; i++) {
            if (con3 < stop_sig) {
                buff[con3] = buff3[con3];
                con3 += 1;
            }
        }
        count3 -= strlen(buff) - orig_len;

        // END OF CRITICAL SECTION
        pthread_mutex_unlock(&mutex3); //unlocks mutex three

        int buffLen = strlen(buff); //length of string
        int buffLenMut = buffLen - chars_printed; //mutable length of string
        while (idx < buffLen) { //while the idx is less than the len of string
            if (buffLenMut >= 80) { //if we have enough to print a line
                char print[81];
                //sets part of original buffer to print buffer
                for (int j = 0; j < 80; j++) {
                    print[j] = buff[idx];
                    idx += 1;
                    chars_printed += 1;
                }

                print[80] = '\0'; //caps string with null character
                buffLenMut -= 80; //decrements
                printf("%s\n", print); //prints with newline
            } else {
                break; //if less than 80 characters left, break
            }
        }

        if (con3 >= stop_sig) { //checks if stop str received
            running = 0; //redundancy
            //in case threads block and wait after stop str recieved
            count1 = -1;
            count2 = -1;
            pthread_cond_signal(&nonempty1);
            pthread_cond_signal(&nonempty2);
            break;
        }
    }

    return NULL;
}


int main() {
    //initialization
    pthread_t input_t, linesep_t, plussigns_t, output_t;

    //create four separate threads
    pthread_create(&input_t, NULL, input, NULL);
    pthread_create(&linesep_t, NULL, lineSep, NULL);
    pthread_create(&plussigns_t, NULL, plusSigns, NULL);
    pthread_create(&output_t, NULL, output, NULL);

    //join threads once completed
    pthread_join(input_t, NULL);
    pthread_join(linesep_t, NULL);
    pthread_join(plussigns_t, NULL);
    pthread_join(output_t, NULL);

    return 0;
}
