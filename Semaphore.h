#ifndef SEMAPHORE_H
#define SEMAPHORE_H

#include <pthread.h>

class Semaphore 
{
public:
    Semaphore(int count);
    ~Semaphore();

    void wait();
    void signal();

private:
    int count;
    pthread_mutex_t mutex;
    pthread_cond_t cond;
};

#endif