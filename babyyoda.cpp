#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include "Semaphore.h"

// Semaphores that each thread will have access to as they are global in shared memory
Semaphore *empty = NULL;
Semaphore *full = NULL;

pthread_mutex_t buf_mutex;

// Converted the original buffer to a circular buffer
int *buffer = NULL; // The buffer to hold the Yodas
int buffer_size = 0; // Size of the buffer
int in = 0;   // Index for producer
int out = 0;  // Index for consumer
int consumed = 0; // Total number of consumed items
int num_consumers = 0; // Number of consumer threads
int max_items = 0; // Maximum items to produce


/*************************************************************************************
 * producer_routine - this function is called when the producer thread is created.
 *************************************************************************************/
void *producer_routine(void *data) {
    time_t rand_seed;
    srand((unsigned int) time(&rand_seed));

    unsigned int serialnum = 1;
    int left_to_produce = *((int *) data);

    while (left_to_produce > 0) {
        printf("Producer wants to put Yoda #%d into buffer...\n", serialnum);
        full->wait();

        pthread_mutex_lock(&buf_mutex);

        buffer[in] = serialnum; // Put Yoda on shelf
        in = (in + 1) % buffer_size; // Increment the index to the next shelf position
        serialnum++; // Increment the serial number for the next Yoda
        left_to_produce--; // Decrement how many left to produce

        pthread_mutex_unlock(&buf_mutex);

        printf("   Yoda #%d put on shelf.\n", serialnum - 1);

        empty->signal();

        usleep((useconds_t)(rand() % 200000));  // up to 1/5 sec
    }

    for (int i = 0; i < num_consumers; i++) {
        empty->signal(); // Wake up any remaining consumers
    }

    return NULL;
}


/*************************************************************************************
 * consumer_routine - this function is called when the consumer thread is created.
 *************************************************************************************/
void *consumer_routine(void *data) {
    int consumerNum = *((int *) data);
    delete (int *) data;

    while (1) {
        printf("Consumer #%d wants to buy a Yoda...\n", consumerNum);
        empty->wait();

        pthread_mutex_lock(&buf_mutex);

        if (consumed >= max_items) {
            pthread_mutex_unlock(&buf_mutex);
            break;
        }

        int yoda = buffer[out]; // Get Yoda from shelf
        out = (out + 1) % buffer_size; // Increment the index to the next shelf position
        consumed++;

        pthread_mutex_unlock(&buf_mutex);

        printf("   Consumer #%d bought Yoda #%d.\n", consumerNum, yoda);

        usleep((useconds_t)(rand() % 1000000));  // up to 1 sec

        full->signal();
    }

    printf("No more yodas today. Consumer #%d goes home.\n", consumerNum);
    return NULL;
}


/*************************************************************************************
 * main - Standard C main function for our storefront. 
 *************************************************************************************/
int main(int argv, const char *argc[]) {
    if (argv < 4) {
        printf("Invalid parameters. Format: %s <buffer_size> <num_consumers> <max_items>\n", argc[0]);
        exit(0);
    }

    buffer_size = (unsigned int) strtol(argc[1], NULL, 10); // Size of the buffer from arg 1
    num_consumers = (unsigned int) strtol(argc[2], NULL, 10); // Number of consumer threads from arg 2
    max_items = (unsigned int) strtol(argc[3], NULL, 10); // Maximum items to produce from arg 3

    printf("Producing %d today.\n", max_items);

    buffer = (int *) malloc(buffer_size * sizeof(int)); // Allocate memory for the buffer
    if (!buffer) {
        perror("Buffer memory allocation failed");
        exit(1);
    }

    empty = new Semaphore(0); // Initialize empty semaphore to 0
    full = new Semaphore(buffer_size); // Initialize full semaphore to buffer size

    pthread_mutex_init(&buf_mutex, NULL); // Initialize the mutex

    pthread_t producer; // Producer thread
    pthread_t *consumers = new pthread_t[num_consumers]; // Array of consumer threads

    pthread_create(&producer, NULL, producer_routine, (void *) &max_items); // Create the producer thread

    for (int i = 0; i < num_consumers; i++) { // Create each consumer thread
        int *consumer_id = new int(i + 1);
        pthread_create(&consumers[i], NULL, consumer_routine, (void *) consumer_id);
    }

    pthread_join(producer, NULL); // Wait for the producer to finish

    printf("The manufacturer has completed his work for the day.\n");
    printf("Waiting for consumers to buy up the rest.\n");

    while (consumed < max_items) { // Wait for all items to be consumed
        sleep(1);
    }

    delete[] consumers;
    delete empty;
    delete full;
    free(buffer);

    printf("Producer/Consumer simulation complete!\n");
    return 0;
}
