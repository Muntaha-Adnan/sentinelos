#include <iostream>     // cout for output
#include <thread>       // std::thread to create threads
#include <mutex>        // std::mutex and lock_guard
#include <vector>       // vector to hold the threads
#include <queue>        // queue used as the shared buffer
#include <chrono>       // sleep durations
#include <semaphore.h>  // POSIX semaphores: sem_init, sem_wait, sem_post
using namespace std;    // avoid writing std:: everywhere

// ---------- Demo 1: race condition vs mutex ----------

int counterNoLock = 0;        // shared counter, NOT protected
int counterWithLock = 0;      // shared counter, protected by a mutex
mutex counterMutex;           // the mutex that protects counterWithLock

// Increments the unprotected counter many times
void incrementNoLock(int times) {
    for (int i = 0; i < times; i++)   // repeat 'times' times
        counterNoLock++;              // read-modify-write, threads can overwrite each other here
}

// Increments the protected counter many times
void incrementWithLock(int times) {
    for (int i = 0; i < times; i++) {         // repeat 'times' times
        lock_guard<mutex> lock(counterMutex); // lock the mutex (it unlocks automatically at the end of the block)
        counterWithLock++;                    // only one thread can be here at a time
    }
}

void demoMutex() {
    const int THREADS = 4;        // number of threads
    const int TIMES = 100000;     // increments per thread

    vector<thread> t1;                                    // threads for the unprotected run
    for (int i = 0; i < THREADS; i++)                     // create the threads
        t1.emplace_back(incrementNoLock, TIMES);          // each thread runs incrementNoLock
    for (auto &t : t1) t.join();                          // wait for all threads to finish

    vector<thread> t2;                                    // threads for the protected run
    for (int i = 0; i < THREADS; i++)                     // create the threads
        t2.emplace_back(incrementWithLock, TIMES);        // each thread runs incrementWithLock
    for (auto &t : t2) t.join();                          // wait for all threads to finish

    cout << "Expected value      : " << THREADS * TIMES << endl;   // what the answer should be
    cout << "Without mutex       : " << counterNoLock << endl;     // usually smaller (race condition)
    cout << "With mutex          : " << counterWithLock << endl;   // always exactly correct
}

// ---------- Demo 2: producer-consumer with semaphores ----------

const int BUFFER_SIZE = 5;    // the buffer can hold at most 5 items
queue<int> buffer;            // the shared buffer
sem_t emptySlots;             // counts free places in the buffer
sem_t fullSlots;              // counts items waiting in the buffer
mutex bufferMutex;            // protects the queue (and cout) itself

// Producer: creates items and puts them in the buffer
void producer(int items) {
    for (int i = 1; i <= items; i++) {            // produce 'items' items
        sem_wait(&emptySlots);                    // wait until there is a free place
        {
            lock_guard<mutex> lock(bufferMutex);  // lock the buffer
            buffer.push(i);                       // put the item in
            cout << "Produced item " << i << " (buffer size " << buffer.size() << ")" << endl;
        }                                         // mutex unlocks here
        sem_post(&fullSlots);                     // tell the consumer one more item is ready
        this_thread::sleep_for(chrono::milliseconds(100));  // producer is fast
    }
}

// Consumer: takes items out of the buffer
void consumer(int items) {
    for (int i = 1; i <= items; i++) {            // consume 'items' items
        sem_wait(&fullSlots);                     // wait until at least one item exists
        {
            lock_guard<mutex> lock(bufferMutex);  // lock the buffer
            int x = buffer.front();               // look at the oldest item
            buffer.pop();                         // remove it
            cout << "    Consumed item " << x << " (buffer size " << buffer.size() << ")" << endl;
        }                                         // mutex unlocks here
        sem_post(&emptySlots);                    // tell the producer one more place is free
        this_thread::sleep_for(chrono::milliseconds(300));  // consumer is slow, so the buffer fills up
    }
}

void demoProducerConsumer() {
    sem_init(&emptySlots, 0, BUFFER_SIZE);        // starts with 5 free places
    sem_init(&fullSlots, 0, 0);                   // starts with 0 items

    thread p(producer, 10);                       // start the producer thread (10 items)
    thread c(consumer, 10);                       // start the consumer thread (10 items)
    p.join();                                     // wait for the producer
    c.join();                                     // wait for the consumer

    sem_destroy(&emptySlots);                     // clean up the semaphores
    sem_destroy(&fullSlots);
}

// Called from the main menu
void runConcurrency() {
    cout << "\n--- Demo 1: Race condition vs Mutex ---\n";
    demoMutex();                                  // run the mutex demo
    cout << "\n--- Demo 2: Producer-Consumer (semaphores) ---\n";
    demoProducerConsumer();                       // run the semaphore demo
    cout << "\nConcurrency demo finished.\n";
}
