#include <bits/stdc++.h>
#include <pthread.h>
#include <semaphore.h>
#include <sched.h>
using namespace std;

int N;
int iteration = 1;
int needed = 1;          // how many of each letter needed this iteration
int countP = 0, countQ = 0, countR = 0;
bool done = false;

sem_t sem;

void* threadFunc(void* arg) {
    char letter = *(char*)arg;

    while (true) {
        sem_wait(&sem);

        if (done) {
            sem_post(&sem);
            break;
        }

        int* myCount = (letter == 'p') ? &countP : (letter == 'q') ? &countQ : &countR;

        if (*myCount < needed) {
            cout << letter;
            (*myCount)++;

            if (countP == needed && countQ == needed && countR == needed) {
                cout << "\n";
                iteration++;

                if (iteration > N) {
                    done = true;
                } else {
                    needed = iteration;
                    countP = countQ = countR = 0;
                }
            }
        }

        sem_post(&sem);
    }
    return nullptr;
}

int main() {
    cin >> N;

    sem_init(&sem, 0, 1);

    pthread_t t1, t2, t3;
    char p = 'p', q = 'q', r = 'r';

    pthread_create(&t1, nullptr, threadFunc, &p);
    pthread_create(&t2, nullptr, threadFunc, &q);
    pthread_create(&t3, nullptr, threadFunc, &r);

    pthread_join(t1, nullptr);
    pthread_join(t2, nullptr);
    pthread_join(t3, nullptr);

    sem_destroy(&sem);
    return 0;
}