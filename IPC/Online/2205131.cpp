#include <bits/stdc++.h>
#include <pthread.h>
#include <semaphore.h>
#include <sched.h>
using namespace std;

int N;
int iteration = 1;
int countA = 0, countB = 0, countC = 0;
bool done = false;

sem_t sem, cA, cB, cC, cI, nL;

void* threadFunc(void* arg) {
    char letter = *(char*)arg;

    while (true) {
        sem_wait(&sem);

        if (done) {
            sem_post(&nL);
            break;
        }

        // cout << letter;

        if(letter == 'A' && countA < 3){
            sem_wait(&cA);
            countA++;
            cout << letter;
            sem_post(&cA);
        }
        else if(letter == 'B' && countB < 4){
            sem_wait(&cB);
            countB++;
            cout << letter;
            sem_post(&cB);
        }
        else if(letter == 'C' && countC < 5){
            sem_wait(&cC);
            countC++;
            cout << letter;
            sem_post(&cC);
        }

        if(countA == 3 && countB == 4 && countC == 5){
            sem_wait(&cI);
            iteration++;
            countA = countB = countC = 0;
            sem_post(&nL);
            sem_post(&cI);
        }

        if(iteration>N){
            done = true;
            sem_post(&nL);
        }
        else{
            sem_post(&sem);
        }
    }
    return nullptr;
}

void* threadNL(void* arg) {
    while (true) {
        sem_wait(&nL);
        if (done) {
            sem_post(&sem);
            break;
        }
        cout << endl;
        sem_post(&sem);
    }
    return nullptr;
}

int main() {
    cin >> N;

    sem_init(&sem, 0, 1);
    sem_init(&cA, 0, 1);
    sem_init(&cB, 0, 1);
    sem_init(&cC, 0, 1);
    sem_init(&cI, 0, 1);
    sem_init(&nL, 0, 0);

    pthread_t t1, t2, t3, t4;
    char a = 'A', b = 'B', c = 'C';

    pthread_create(&t1, nullptr, threadFunc, &a);
    pthread_create(&t2, nullptr, threadFunc, &b);
    pthread_create(&t3, nullptr, threadFunc, &c);
    pthread_create(&t4, nullptr, threadNL, nullptr);

    pthread_join(t1, nullptr);
    pthread_join(t2, nullptr);
    pthread_join(t3, nullptr);
    pthread_join(t4, nullptr);

    sem_destroy(&sem);
    sem_destroy(&cA);
    sem_destroy(&cB);
    sem_destroy(&cC);
    sem_destroy(&cI);
    sem_destroy(&nL);
    return 0;
}