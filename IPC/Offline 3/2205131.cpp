#include <iostream>
#include <fstream>
#include <vector>
#include <sstream>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <random>
#include <chrono>

using namespace std;

int N;
int M;
int x;
int y;

ofstream fout;
sem_t print_lock;

auto start_time_global = chrono::steady_clock::now();

int get_elapsed_time()
{
    auto now = chrono::steady_clock::now();
    return chrono::duration_cast<chrono::seconds>(now - start_time_global).count();
}

void log_message(const string &msg)
{
    sem_wait(&print_lock);
    if (fout.is_open())
    {
        fout << msg;
        fout.flush();
    }
    sem_post(&print_lock);
}

sem_t station_sem[4];

void init_stations()
{
    for (int i = 0; i < 4; i++)
    {
        sem_init(&station_sem[i], 0, 1);
    }
}

void destroy_stations()
{
    for (int i = 0; i < 4; i++)
    {
        sem_destroy(&station_sem[i]);
    }
}

sem_t rw_lock;
sem_t read_count_lock;
int read_count = 0;
int completed_operations = 0;
bool global_termination = false;

int get_poisson_delay(double lambda)
{
    static thread_local std::mt19937 gen(std::random_device{}());
    std::poisson_distribution<int> dist(lambda);
    return max(1, dist(gen));
}

struct Operative
{
    int id;
    int unit_id;
    bool is_leader;
};

vector<sem_t> unit_complete_sem;
vector<int> finished_members_count;
sem_t unit_count_lock;

void *operative_routine(void *arg)
{
    Operative *op = static_cast<Operative *>(arg);
    int id = op->id;
    int unit_id = op->unit_id;
    bool is_leader = op->is_leader;

    int station_index = (id % 4);

    int arrival_delay = get_poisson_delay(5);
    sleep(arrival_delay);

    int arrival_time = get_elapsed_time();
    {
        stringstream ss;
        ss << "Operative " << id << " has arrived at typewriting station at time " << arrival_time << "\n";
        log_message(ss.str());
    }

    sem_wait(&station_sem[station_index]);

    sleep(x);
    int recreation_completion_time = get_elapsed_time();

    {
        stringstream ss;
        ss << "Operative " << id << " has completed document recreation at time " << recreation_completion_time << "\n";
        log_message(ss.str());
    }

    sem_post(&station_sem[station_index]);

    sem_wait(&unit_count_lock);
    finished_members_count[unit_id]++;
    bool all_finished = (finished_members_count[unit_id] == M);
    sem_post(&unit_count_lock);

    if (all_finished)
    {
        sem_post(&unit_complete_sem[unit_id]);
    }

    if (is_leader)
    {
        sem_wait(&unit_complete_sem[unit_id]);

        {
            stringstream ss;
            ss << "Unit " << (unit_id + 1) << " has completed document recreation phase at time " << get_elapsed_time() << "\n";
            log_message(ss.str());
        }

        sem_wait(&rw_lock);

        sleep(y);
        completed_operations++;

        {
            stringstream ss;
            ss << "Unit " << (unit_id + 1) << " has completed intelligence distribution at time " << get_elapsed_time() << "\n";
            log_message(ss.str());
        }

        sem_post(&rw_lock);
    }

    delete op;
    pthread_exit(NULL);
}

void *reader_routine(void *arg)
{
    int staff_id = *static_cast<int *>(arg);
    while (!global_termination)
    {
        int read_interval = get_poisson_delay(8);
        for (int i = 0; i < read_interval && !global_termination; i++)
        {
            sleep(1);
        }
        if (global_termination)
            break;

        sem_wait(&read_count_lock);
        read_count++;
        if (read_count == 1)
        {
            sem_wait(&rw_lock);
        }
        sem_post(&read_count_lock);

        {
            stringstream ss;
            ss << "Intelligence Staff " << staff_id << " began reviewing logbook at time " << get_elapsed_time() << ". Operations completed = " << completed_operations << "\n";
            log_message(ss.str());
        }

        sleep(y);

        sem_wait(&read_count_lock);
        read_count--;
        if (read_count == 0)
        {
            sem_post(&rw_lock);
        }
        sem_post(&read_count_lock);
    }
    pthread_exit(NULL);
}

int main(int argc, char *argv[])
{
    string in_path = argc > 1 ? argv[1] : "input.txt";
    string out_path = argc > 2 ? argv[2] : "output.txt";

    ifstream in(in_path);
    if (!in)
    {
        cerr << "Could not open input file: " << in_path << endl;
        return 1;
    }
    in >> N >> M >> x >> y;
    in.close();

    fout.open(out_path);
    if (!fout)
    {
        cerr << "Could not open output file: " << out_path << endl;
        return 1;
    }

    if (M <= 0 || N % M != 0)
    {
        cerr << "N must be a positive multiple of M." << endl;
        fout.close();
        return 1;
    }

    int total_units = N / M;
    finished_members_count.resize(total_units, 0);
    unit_complete_sem.resize(total_units);

    start_time_global = chrono::steady_clock::now();

    init_stations();
    for (int i = 0; i < total_units; i++)
    {
        sem_init(&unit_complete_sem[i], 0, 0);
    }

    sem_init(&print_lock, 0, 1);
    sem_init(&rw_lock, 0, 1);
    sem_init(&read_count_lock, 0, 1);
    sem_init(&unit_count_lock, 0, 1);

    vector<pthread_t> operatives(N);
    pthread_t readers[2];
    int staff_ids[2] = {1, 2};

    for (int i = 0; i < 2; i++)
    {
        pthread_create(&readers[i], NULL, reader_routine, &staff_ids[i]);
    }

    for (int i = 0; i < N; i++)
    {
        Operative *data = new Operative();
        data->id = i + 1;
        data->unit_id = i / M;
        data->is_leader = ((i + 1) % M == 0);

        pthread_create(&operatives[i], NULL, operative_routine, data);
    }

    for (int i = 0; i < N; i++)
    {
        pthread_join(operatives[i], NULL);
    }

    global_termination = true;
    for (int i = 0; i < 2; i++)
    {
        pthread_join(readers[i], NULL);
    }

    destroy_stations();
    for (int i = 0; i < total_units; i++)
    {
        sem_destroy(&unit_complete_sem[i]);
    }
    sem_destroy(&print_lock);
    sem_destroy(&rw_lock);
    sem_destroy(&read_count_lock);
    sem_destroy(&unit_count_lock);

    fout.close();
    return 0;
}