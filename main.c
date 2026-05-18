#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <pthread.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <stdint.h>

#define THREAD_COUNT 6
#define MAX_NUMBER 1000000LL

typedef struct {
    int thread_id;
    long long start;
    long long end;
} ThreadData;

static long long total_sum = 0;
static pthread_mutex_t sum_mutex;

static double elapsed_seconds(struct timespec start, struct timespec finish) {
    return (double)(finish.tv_sec - start.tv_sec) +
           (double)(finish.tv_nsec - start.tv_nsec) / 1000000000.0;
}

static long long expected_total_sum(void) {
    return MAX_NUMBER * (MAX_NUMBER + 1) / 2;
}

static void *calculate_sum(void *arg) {
    ThreadData *data = (ThreadData *)arg;
    long long partial_sum = 0;

    for (long long number = data->start; number <= data->end; ++number) {
        partial_sum += number;
    }

    /*
     * Мьютекс нужен, потому что несколько потоков одновременно обращаются
     * к общей переменной total_sum. Без блокировки два потока могут прочитать
     * старое значение, перезаписать результат друг друга и испортить итоговую сумму.
     */
    int error_code = pthread_mutex_lock(&sum_mutex);
    if (error_code != 0) {
        fprintf(stderr, "Поток %d: ошибка блокировки мьютекса: %s\n",
                data->thread_id, strerror(error_code));
        return (void *)(intptr_t)EXIT_FAILURE;
    }

    total_sum += partial_sum;

    error_code = pthread_mutex_unlock(&sum_mutex);
    if (error_code != 0) {
        fprintf(stderr, "Поток %d: ошибка разблокировки мьютекса: %s\n",
                data->thread_id, strerror(error_code));
        return (void *)(intptr_t)EXIT_FAILURE;
    }

    printf("Поток %d завершён: диапазон [%lld; %lld], частичная сумма = %lld\n",
           data->thread_id, data->start, data->end, partial_sum);

    return NULL;
}

int main(void) {
    pthread_t threads[THREAD_COUNT];
    ThreadData thread_data[THREAD_COUNT];
    struct timespec start_time;
    struct timespec finish_time;
    int created_threads = 0;

    int error_code = pthread_mutex_init(&sum_mutex, NULL);
    if (error_code != 0) {
        fprintf(stderr, "Ошибка инициализации мьютекса: %s\n", strerror(error_code));
        return EXIT_FAILURE;
    }

    if (clock_gettime(CLOCK_MONOTONIC, &start_time) != 0) {
        perror("Ошибка получения времени начала");
        pthread_mutex_destroy(&sum_mutex);
        return EXIT_FAILURE;
    }

    long long base_range_size = MAX_NUMBER / THREAD_COUNT;
    long long remainder = MAX_NUMBER % THREAD_COUNT;
    long long current_start = 1;

    for (int i = 0; i < THREAD_COUNT; ++i) {
        long long range_size = base_range_size + (i < remainder ? 1 : 0);

        thread_data[i].thread_id = i + 1;
        thread_data[i].start = current_start;
        thread_data[i].end = current_start + range_size - 1;
        current_start = thread_data[i].end + 1;

        error_code = pthread_create(&threads[i], NULL, calculate_sum, &thread_data[i]);
        if (error_code != 0) {
            fprintf(stderr, "Ошибка создания потока %d: %s\n", i + 1, strerror(error_code));

            for (int j = 0; j < created_threads; ++j) {
                pthread_join(threads[j], NULL);
            }

            pthread_mutex_destroy(&sum_mutex);
            return EXIT_FAILURE;
        }

        ++created_threads;
    }

    for (int i = 0; i < THREAD_COUNT; ++i) {
        void *thread_result = NULL;

        error_code = pthread_join(threads[i], &thread_result);
        if (error_code != 0) {
            fprintf(stderr, "Ошибка ожидания потока %d: %s\n", i + 1, strerror(error_code));
            pthread_mutex_destroy(&sum_mutex);
            return EXIT_FAILURE;
        }

        if ((intptr_t)thread_result != EXIT_SUCCESS) {
            fprintf(stderr, "Поток %d завершился с ошибкой.\n", i + 1);
            pthread_mutex_destroy(&sum_mutex);
            return EXIT_FAILURE;
        }
    }

    if (clock_gettime(CLOCK_MONOTONIC, &finish_time) != 0) {
        perror("Ошибка получения времени окончания");
        pthread_mutex_destroy(&sum_mutex);
        return EXIT_FAILURE;
    }

    error_code = pthread_mutex_destroy(&sum_mutex);
    if (error_code != 0) {
        fprintf(stderr, "Ошибка уничтожения мьютекса: %s\n", strerror(error_code));
        return EXIT_FAILURE;
    }

    long long expected_sum = expected_total_sum();

    printf("\nИтоговая сумма чисел от 1 до %lld: %lld\n", MAX_NUMBER, total_sum);
    printf("Контрольная сумма по формуле: %lld\n", expected_sum);
    printf("Время выполнения: %.6f секунд\n", elapsed_seconds(start_time, finish_time));
    printf("\nКомпиляция: gcc main.c -o main -pthread\n");

    if (total_sum != expected_sum) {
        fprintf(stderr, "Ошибка: итоговая сумма не совпадает с контрольной суммой.\n");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
