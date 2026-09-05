#include <bits/stdc++.h>
#include <pthread.h>
#include <semaphore.h>
using namespace std;

int N;
int totalLines;
int line = 1;

int underscoreNeeded, plusNeeded;
int underscorePrinted = 0, plusPrinted = 0;

bool done = false;

sem_t semUnderscore;
sem_t semPlus;

void* underscoreThread(void* arg) {
    while (true) {
        sem_wait(&semUnderscore);

        if (done) {
            sem_post(&semPlus);   // wake plus thread so it can also exit
            break;
        }

        cout << '_';
        underscorePrinted++;

        if (underscorePrinted == underscoreNeeded) {
            underscorePrinted = 0;
            sem_post(&semPlus);   // hand off to plus thread
        } else {
            sem_post(&semUnderscore); // continue underscore's own turn
        }
    }
    return nullptr;
}

void* plusThread(void* arg) {
    while (true) {
        sem_wait(&semPlus);

        if (done) {
            sem_post(&semUnderscore);
            break;
        }

        cout << '+';
        plusPrinted++;

        if (plusPrinted == plusNeeded) {
            plusPrinted = 0;
            cout << "\n";
            line++;

            if (line > totalLines) {
                done = true;
                sem_post(&semUnderscore);  // let underscore thread wake up and exit
                break;
            }

            underscoreNeeded = N - line;
            plusNeeded = line;
            sem_post(&semUnderscore);      // next line starts with underscore's turn
        } else {
            sem_post(&semPlus);            // continue plus's own turn
        }
    }
    return nullptr;
}

int main() {
    cin >> N;

    totalLines = N / 2;
    underscoreNeeded = N - 1;   // line 1: N-1 underscores
    plusNeeded = 1;             // line 1: 1 plus

    sem_init(&semUnderscore, 0, 1); // Thread1 starts first
    sem_init(&semPlus, 0, 0);       // Thread2 waits

    pthread_t t1, t2;
    pthread_create(&t1, nullptr, underscoreThread, nullptr);
    pthread_create(&t2, nullptr, plusThread, nullptr);

    pthread_join(t1, nullptr);
    pthread_join(t2, nullptr);

    sem_destroy(&semUnderscore);
    sem_destroy(&semPlus);
    return 0;
}