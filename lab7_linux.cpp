#include <iostream>
#include <pthread.h>
#include <unistd.h>
#include <random>
using namespace std;

pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cv_white = PTHREAD_COND_INITIALIZER;
pthread_cond_t cv_black = PTHREAD_COND_INITIALIZER;

int active_type = 0;
int active_count = 0;
int waiting_whites = 0;
int waiting_blacks = 0;
int turn = 0;
int batch = 0;

int random_ms(int min_ms, int max_ms) {
    thread_local mt19937 gen(random_device{}());
    uniform_int_distribution<int> dist(min_ms, max_ms);
    return dist(gen);
}

void enter_white(int id) {
    pthread_mutex_lock(&mtx);
    waiting_whites++;

    while (!((active_type == 0 && turn != 2) ||
             (active_type == 1 && waiting_blacks == 0) ||
             (turn == 1 && batch > 0))) {
        pthread_cond_wait(&cv_white, &mtx);
    }

    waiting_whites--;
    active_type = 1;
    if (turn == 1 && batch > 0) {
        batch--;
        if (batch == 0) turn = 0;
    } else {
        turn = 0;
    }
    active_count++;

    cout << "[INTRARE] Firul ALB " << id
         << " foloseste resursa. Albi activi: " << active_count << "\n";
    pthread_mutex_unlock(&mtx);
}

void leave_white(int id) {
    pthread_mutex_lock(&mtx);
    active_count--;
    cout << "[IESIRE]  Firul ALB " << id
         << " a eliberat resursa. Albi ramasi: " << active_count << "\n";

    if (active_count == 0) {
        active_type = 0;
        if (waiting_blacks > 0) {
            turn = 2;
            batch = waiting_blacks;
            pthread_cond_broadcast(&cv_black);
        } else if (waiting_whites > 0) {
            turn = 1;
            batch = waiting_whites;
            pthread_cond_broadcast(&cv_white);
        } else {
            turn = 0;
        }
    }
    pthread_mutex_unlock(&mtx);
}

void enter_black(int id) {
    pthread_mutex_lock(&mtx);
    waiting_blacks++;

    while (!((active_type == 0 && turn != 1) ||
             (active_type == 2 && waiting_whites == 0) ||
             (turn == 2 && batch > 0))) {
        pthread_cond_wait(&cv_black, &mtx);
    }

    waiting_blacks--;
    active_type = 2;
    if (turn == 2 && batch > 0) {
        batch--;
        if (batch == 0) turn = 0;
    } else {
        turn = 0;
    }
    active_count++;

    cout << "[INTRARE] Firul NEGRU " << id
         << " foloseste resursa. Negri activi: " << active_count << "\n";
    pthread_mutex_unlock(&mtx);
}

void leave_black(int id) {
    pthread_mutex_lock(&mtx);
    active_count--;
    cout << "[IESIRE]  Firul NEGRU " << id
         << " a eliberat resursa. Negri ramasi: " << active_count << "\n";

    if (active_count == 0) {
        active_type = 0;
        if (waiting_whites > 0) {
            turn = 1;
            batch = waiting_whites;
            pthread_cond_broadcast(&cv_white);
        } else if (waiting_blacks > 0) {
            turn = 2;
            batch = waiting_blacks;
            pthread_cond_broadcast(&cv_black);
        } else {
            turn = 0;
        }
    }
    pthread_mutex_unlock(&mtx);
}

void* worker_white(void* param) {
    int id = *(int*)param;
    usleep(random_ms(0, 100) * 1000);
    enter_white(id);
    usleep(random_ms(40, 80) * 1000);
    leave_white(id);
    return nullptr;
}

void* worker_black(void* param) {
    int id = *(int*)param;
    usleep(random_ms(0, 100) * 1000);
    enter_black(id);
    usleep(random_ms(40, 80) * 1000);
    leave_black(id);
    return nullptr;
}

int main() {
    const int NUM_PER_TYPE = 10;
    pthread_t threads[NUM_PER_TYPE * 2];
    int ids[NUM_PER_TYPE];

    for (int i = 0; i < NUM_PER_TYPE; ++i) {
        ids[i] = i + 1;
        pthread_create(&threads[i], nullptr, worker_white, &ids[i]);
        pthread_create(&threads[i + NUM_PER_TYPE], nullptr, worker_black, &ids[i]);
    }

    for (int i = 0; i < NUM_PER_TYPE * 2; ++i) {
        pthread_join(threads[i], nullptr);
    }

    pthread_cond_destroy(&cv_white);
    pthread_cond_destroy(&cv_black);
    pthread_mutex_destroy(&mtx);

    cout << "Toate firele au terminat executia pe Linux.\n";
    return 0;
}
