#include <bits/stdc++.h>
#include <pthread.h>
#include <semaphore.h>
#include <sched.h>
using namespace std;

int N;
int lineCount = 0;

bool seenA = false, seenB = false, seenC = false;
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

        cout << letter;

        if (letter == 'A') seenA = true;
        else if (letter == 'B') seenB = true;
        else if (letter == 'C') seenC = true;

        if (seenA && seenB && seenC) {
            cout << "\n";
            lineCount++;

            seenA = seenB = seenC = false;   // reset for next line

            if (lineCount == N) {
                done = true;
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
    char a = 'A', b = 'B', c = 'C';

    pthread_create(&t1, nullptr, threadFunc, &a);
    pthread_create(&t2, nullptr, threadFunc, &b);
    pthread_create(&t3, nullptr, threadFunc, &c);

    pthread_join(t1, nullptr);
    pthread_join(t2, nullptr);
    pthread_join(t3, nullptr);

    sem_destroy(&sem);
    return 0;
}