#include <bits/stdc++.h>
#include <pthread.h>
#include <semaphore.h>
using namespace std;

int N, L, iteration_count = 0, letter_count = 0;
string print_buff;
bool finished = false;
sem_t sem;

void* threadFunc(void* arg){
    char c = *(char *)arg;
    while(1){
        sem_wait(&sem);

        if(finished){
            sem_post(&sem);
            break;
        }

        print_buff += c;
        letter_count++;

        if(letter_count==L){
            print_buff += "$\n";
            cout << print_buff;
            print_buff.clear();
            letter_count = 0;
            iteration_count++;
            if(iteration_count==N){
                finished = true;
            }
        }
        sem_post(&sem);
    }
    return nullptr;
}


int main(){
    cin >> N >> L;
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