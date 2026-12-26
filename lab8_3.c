
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <sys/time.h>

#define N 5
#define MEALS 3
#define WAIT_LIMIT 5

pthread_mutex_t forks[N];
pthread_mutex_t print_mutex = PTHREAD_MUTEX_INITIALIZER;

int fork_state[N] = {0};

// Випадкова затримка у мілісекундах
int random_time(unsigned int *seed) {
    return 500 + rand_r(seed) % 1501;
}

// Затримка у мілісекундах
void delay_ms(int ms) {
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

// Виведення часу та повідомлення
void log_event(const char *message) {
    struct timeval tv;
    struct tm tm_info;
    char time_buffer[20];

    gettimeofday(&tv, NULL);
    localtime_r(&tv.tv_sec, &tm_info);

    strftime(time_buffer, sizeof(time_buffer),
             "%H:%M:%S", &tm_info);

    pthread_mutex_lock(&print_mutex);

    printf("%s.%03ld %s\n",
           time_buffer, tv.tv_usec / 1000, message);

    pthread_mutex_unlock(&print_mutex);
}

// Виведення стану виделок
void update_fork(int fork, int state) {
    pthread_mutex_lock(&print_mutex);

    fork_state[fork] = state;

    printf("Стан виделок: ");

    for (int i = 0; i < N; i++) {
        printf("%c", fork_state[i] ? 'X' : 'O');
    }

    printf("\n");

    pthread_mutex_unlock(&print_mutex);
}

// Очікування на виделку з обмеженням часу
int take_fork(int philosopher, int fork,
              const char *side) {
    struct timespec start, now;

    clock_gettime(CLOCK_MONOTONIC, &start);

    while (1) {
        int result = pthread_mutex_trylock(&forks[fork]);

        if (result == 0) {
            char message[100];

            snprintf(message, sizeof(message),
                     "Філософ %d узяв виделку %d (%s).",
                     philosopher + 1, fork + 1, side);

            log_event(message);
            update_fork(fork, 1);

            return 1;
        }

        clock_gettime(CLOCK_MONOTONIC, &now);

        double elapsed =
            (now.tv_sec - start.tv_sec) +
            (now.tv_nsec - start.tv_nsec) / 1000000000.0;

        if (elapsed >= WAIT_LIMIT) {
            char message[120];

            snprintf(message, sizeof(message),
                     "Філософ %d не зміг узяти виделку %d (%s).",
                     philosopher + 1, fork + 1, side);

            log_event(message);
            return 0;
        }

        delay_ms(50);
    }
}

// Звільнення виделки
void release_fork(int philosopher, int fork,
                  const char *side) {
    char message[100];

    snprintf(message, sizeof(message),
             "Філософ %d поклав виделку %d (%s).",
             philosopher + 1, fork + 1, side);

    log_event(message);
    update_fork(fork, 0);

    pthread_mutex_unlock(&forks[fork]);
}

// Функція кожного філософа
void *philosopher(void *arg) {
    int id = *(int *)arg;

    unsigned int seed = (unsigned int)time(NULL)
                        ^ (unsigned int)(id * 12345);

    int left = id;
    int right = (id + 1) % N;

    char message[100];

    for (int meal = 0; meal < MEALS; meal++) {

        // Філософ думає
        snprintf(message, sizeof(message),
                 "Філософ %d думає.", id + 1);

        log_event(message);
        delay_ms(random_time(&seed));

        // Спроба взяти ліву виделку
        if (!take_fork(id, left, "ліва")) {
            snprintf(message, sizeof(message),
                     "Філософ %d заснув через очікування.",
                     id + 1);

            log_event(message);
            return NULL;
        }

        // Спроба взяти праву виделку
        if (!take_fork(id, right, "права")) {
            release_fork(id, left, "ліва");

            snprintf(message, sizeof(message),
                     "Філософ %d заснув через очікування.",
                     id + 1);

            log_event(message);
            return NULL;
        }

        // Філософ їсть
        snprintf(message, sizeof(message),
                 "Філософ %d почав їсти.", id + 1);

        log_event(message);
        delay_ms(random_time(&seed));

        snprintf(message, sizeof(message),
                 "Філософ %d закінчив їсти.", id + 1);

        log_event(message);

        // Звільнення виделок
        release_fork(id, right, "права");
        release_fork(id, left, "ліва");
    }

    snprintf(message, sizeof(message),
             "Філософ %d закінчив усю лапшу.", id + 1);

    log_event(message);

    return NULL;
}

int main(void) {
    pthread_t threads[N];
    int ids[N];

    // Ініціалізація м'ютексів
    for (int i = 0; i < N; i++) {
        pthread_mutex_init(&forks[i], NULL);
    }

    printf("=== Симуляція задачі про філософів ===\n");
    printf("Кількість філософів: %d\n", N);
    printf("Кількість порцій для кожного: %d\n\n", MEALS);

    // Створення п'яти потоків
    for (int i = 0; i < N; i++) {
        ids[i] = i;

        if (pthread_create(&threads[i], NULL,
                           philosopher, &ids[i]) != 0) {
            perror("Помилка створення потоку");
            return 1;
        }
    }

    // Очікування завершення потоків
    for (int i = 0; i < N; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("\n=== Симуляцію завершено ===\n");

    // Знищення м'ютексів
    for (int i = 0; i < N; i++) {
        pthread_mutex_destroy(&forks[i]);
    }

    pthread_mutex_destroy(&print_mutex);

    return 0;
}
