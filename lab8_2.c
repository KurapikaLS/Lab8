
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

typedef struct {
    int id;
    const char *message;
} ThreadData;

pthread_mutex_t print_mutex = PTHREAD_MUTEX_INITIALIZER;

// Функція перших трьох потоків
void *worker(void *arg) {
    ThreadData *data = (ThreadData *)arg;

    for (int i = 1; i <= 3; i++) {
        pthread_mutex_lock(&print_mutex);

        printf("Потік %d: %s (рядок %d)\n",
               data->id, data->message, i);

        pthread_mutex_unlock(&print_mutex);

        usleep(200000 + data->id * 100000);
    }

    return NULL;
}

// Функція четвертого потоку
void *infinite_worker(void *arg) {
    (void)arg;

    while (1) {
        pthread_mutex_lock(&print_mutex);
        printf("Потік 4 працює і робить затримку...\n");
        pthread_mutex_unlock(&print_mutex);

        sleep(1);
    }

    return NULL;
}

int main() {
    pthread_t threads[4];

    ThreadData data[3] = {
        {1, "Перше текстове повідомлення"},
        {2, "Друге текстове повідомлення"},
        {3, "Третє текстове повідомлення"}
    };

    // Створення перших трьох потоків
    for (int i = 0; i < 3; i++) {
        if (pthread_create(&threads[i], NULL,
                           worker, &data[i]) != 0) {
            perror("Помилка створення потоку");
            return 1;
        }
    }

    // Створення четвертого потоку
    if (pthread_create(&threads[3], NULL,
                       infinite_worker, NULL) != 0) {
        perror("Помилка створення четвертого потоку");
        return 1;
    }

    sleep(2);

    pthread_mutex_lock(&print_mutex);
    printf("\n[Головний потік]: Минуло 2 секунди. "
           "Примусове скасування 4-го потоку "
           "(pthread_cancel)...\n");
    pthread_mutex_unlock(&print_mutex);

    // Скасування четвертого потоку
    pthread_cancel(threads[3]);

    // Очікування завершення перших трьох потоків
    for (int i = 0; i < 3; i++) {
        pthread_join(threads[i], NULL);
    }

    // Перевірка статусу четвертого потоку
    void *status;
    pthread_join(threads[3], &status);

    printf("\n--- Результат перевірки статусу 4-го потоку ---\n");

    if (status == PTHREAD_CANCELED) {
        printf("[УСПІХ]: Статус 4-го потоку дорівнює "
               "PTHREAD_CANCELED.\n");
    } else {
        printf("[ПОМИЛКА]: Потік не був скасований.\n");
    }

    pthread_mutex_destroy(&print_mutex);

    return 0;
}
