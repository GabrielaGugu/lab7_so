#include <iostream>
#include <windows.h>
#include <random>
using namespace std;

CRITICAL_SECTION mtx;
CONDITION_VARIABLE cv_white;
CONDITION_VARIABLE cv_black;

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
    EnterCriticalSection(&mtx);
    waiting_whites++;

    while (!((active_type == 0 && turn != 2) ||
             (active_type == 1 && waiting_blacks == 0) ||
             (turn == 1 && batch > 0))) {
        SleepConditionVariableCS(&cv_white, &mtx, INFINITE);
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
    LeaveCriticalSection(&mtx);
}

void leave_white(int id) {
    EnterCriticalSection(&mtx);
    active_count--;
    cout << "[IESIRE]  Firul ALB " << id
         << " a eliberat resursa. Albi ramasi: " << active_count << "\n";

    if (active_count == 0) {
        active_type = 0;
        if (waiting_blacks > 0) {
            turn = 2;
            batch = waiting_blacks;
            WakeAllConditionVariable(&cv_black);
        } else if (waiting_whites > 0) {
            turn = 1;
            batch = waiting_whites;
            WakeAllConditionVariable(&cv_white);
        } else {
            turn = 0;
        }
    }
    LeaveCriticalSection(&mtx);
}

void enter_black(int id) {
    EnterCriticalSection(&mtx);
    waiting_blacks++;

    while (!((active_type == 0 && turn != 1) ||
             (active_type == 2 && waiting_whites == 0) ||
             (turn == 2 && batch > 0))) {
        SleepConditionVariableCS(&cv_black, &mtx, INFINITE);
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
    LeaveCriticalSection(&mtx);
}

void leave_black(int id) {
    EnterCriticalSection(&mtx);
    active_count--;
    cout << "[IESIRE]  Firul NEGRU " << id
         << " a eliberat resursa. Negri ramasi: " << active_count << "\n";

    if (active_count == 0) {
        active_type = 0;
        if (waiting_whites > 0) {
            turn = 1;
            batch = waiting_whites;
            WakeAllConditionVariable(&cv_white);
        } else if (waiting_blacks > 0) {
            turn = 2;
            batch = waiting_blacks;
            WakeAllConditionVariable(&cv_black);
        } else {
            turn = 0;
        }
    }
    LeaveCriticalSection(&mtx);
}

DWORD WINAPI worker_white(LPVOID param) {
    int id = *(int*)param;
    Sleep(random_ms(0, 100));
    enter_white(id);
    Sleep(random_ms(40, 80));
    leave_white(id);
    return 0;
}

DWORD WINAPI worker_black(LPVOID param) {
    int id = *(int*)param;
    Sleep(random_ms(0, 100));
    enter_black(id);
    Sleep(random_ms(40, 80));
    leave_black(id);
    return 0;
}

int main() {
    InitializeCriticalSection(&mtx);
    InitializeConditionVariable(&cv_white);
    InitializeConditionVariable(&cv_black);

    const int NUM_PER_TYPE = 10;
    HANDLE threads[NUM_PER_TYPE * 2];
    int ids[NUM_PER_TYPE];

    for (int i = 0; i < NUM_PER_TYPE; ++i) {
        ids[i] = i + 1;
        threads[i] = CreateThread(nullptr, 0, worker_white, &ids[i], 0, nullptr);
        threads[i + NUM_PER_TYPE] = CreateThread(nullptr, 0, worker_black, &ids[i], 0, nullptr);
    }

    WaitForMultipleObjects(NUM_PER_TYPE * 2, threads, TRUE, INFINITE);

    for (int i = 0; i < NUM_PER_TYPE * 2; ++i) {
        CloseHandle(threads[i]);
    }
    DeleteCriticalSection(&mtx);

    cout << "Toate firele au terminat executia pe Windows.\n";
    return 0;
}
