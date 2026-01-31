
#include <iostream>
#include <Windows.h>

using namespace std;

#define MAX_LOGS 1000
#define MAX_TEXT 128

struct LogRecord {
    DWORD threadId; 
    int priority; 
    DWORD tick; 
    char message[MAX_TEXT]; 
};

struct LogBuffer {
    LogRecord records[MAX_LOGS];
   volatile LONG index; 
};

LogBuffer logBuffer = { 0 };
CRITICAL_SECTION cs;
volatile bool stopProgram = false;


DWORD WINAPI LoggerThread(LPVOID lpParam) {
    int threadNumber = *(int*)lpParam;

    while (!stopProgram) {
        EnterCriticalSection(&cs);

        if (logBuffer.index < MAX_LOGS) {
            LONG idx = logBuffer.index;
            logBuffer.index++;

            logBuffer.records[idx].threadId = GetCurrentThreadId();
            logBuffer.records[idx].priority = GetThreadPriority(GetCurrentThread());
            logBuffer.records[idx].tick = GetTickCount();
            sprintf_s(logBuffer.records[idx].message, MAX_TEXT,
                "T%d: запись #%ld", threadNumber, idx);
        }
        LeaveCriticalSection(&cs);

        Sleep(rand() % 101);
    }

    return 0;
}


DWORD WINAPI ObserverThread(LPVOID lpParam) {
    
    while (!stopProgram) {
        Sleep(100);

        EnterCriticalSection(&cs);
        LONG startRecord;
        LONG current = logBuffer.index;
        if (current > 5) {
            startRecord = current - 5;
        }
        else {
            startRecord = 0;
        }

        for (int i = startRecord; i < current && i < MAX_LOGS; i++) {
            LogRecord* logRec = &logBuffer.records[i];
            cout << "ID=" << logRec->threadId
                << " | priority=" << logRec->priority
                << " | tick=" << logRec->tick
                << " | " << logRec->message << endl;
        }

        LeaveCriticalSection(&cs);
    }

    return 0;
}

int main()
{
    setlocale(0, "RUS");
    srand(time(NULL));
    InitializeCriticalSection(&cs);

    int thread1 = 1;
    int thread2 = 2;
    int thread3 = 3;

    HANDLE h1 = CreateThread(NULL, 0, LoggerThread, &thread1, 0, NULL);
    HANDLE h2 = CreateThread(NULL, 0, LoggerThread, &thread2, 0, NULL);
    HANDLE h3 = CreateThread(NULL, 0, LoggerThread, &thread3, 0, NULL);
    HANDLE h4 = CreateThread(NULL, 0, ObserverThread, NULL, 0, NULL);

    if (h1 == NULL) {
        cout << "Не удалось создать поток" << endl;
        cout << GetLastError();
    }
    if (h2 == NULL) {
        cout << "Не удалось создать поток";
        cout << GetLastError();
    }
    if (h3 == NULL) {
        cout << "Не удалось создать поток";
        cout << GetLastError();
    }
    if (h4 == NULL) {
        cout << "Не удалось создать поток";
        cout << GetLastError();
    }
    
    SetThreadPriority(h1, THREAD_PRIORITY_HIGHEST);
    SetThreadPriority(h2, THREAD_PRIORITY_NORMAL);
    SetThreadPriority(h3, THREAD_PRIORITY_BELOW_NORMAL);
    SetThreadPriority(h4, THREAD_PRIORITY_LOWEST);


    cout << "Программа работает 10 секунд" << endl;
    Sleep(10000);
    stopProgram = true;

    HANDLE handles[4] = { h1, h2, h3, h4 };
    WaitForMultipleObjects(4, handles, TRUE, INFINITE);

    CloseHandle(h1);
    CloseHandle(h2);
    CloseHandle(h3);
    CloseHandle(h4);

    DeleteCriticalSection(&cs);
    cout << "Программа завершилась" << endl;
    return 0;
}
