#include <omp.h>
#include <stdatomic.h>
#include <stdio.h>

enum { count = 1000000 };
static int values[count];

static int sum_serial(void) {
    int total = 0;
    for (int i = 0; i < count; ++i) {
        total += values[i];
    }
    return total;
}

static int sum_critical(void) {
    int total = 0;
#pragma omp parallel for default(none) shared(values, total) schedule(static)
    for (int i = 0; i < count; ++i) {
#pragma omp critical(counter_update)
        total += values[i];
    }
    return total;
}

static int sum_cas(unsigned long long *retries, int *lock_free) {
    atomic_int total = 0;
    unsigned long long failures = 0;
    *lock_free = atomic_is_lock_free(&total);
#pragma omp parallel for default(none) shared(values, total) reduction(+ : failures) \
    schedule(static)
    for (int i = 0; i < count; ++i) {
        const int delta = values[i];
        int expected = atomic_load_explicit(&total, memory_order_relaxed);
        // On failure, expected receives the observed value for the next attempt.
        while (!atomic_compare_exchange_weak_explicit(&total, &expected, expected + delta,
                                                      memory_order_relaxed, memory_order_relaxed)) {
            ++failures;
        }
    }
    *retries = failures;
    return atomic_load_explicit(&total, memory_order_relaxed);
}

static int sum_reduction(void) {
    int total = 0;
#pragma omp parallel for default(none) shared(values) reduction(+ : total) schedule(static)
    for (int i = 0; i < count; ++i) {
        total += values[i];
    }
    return total;
}

static void print_result(const char *method, int total, double start) {
    printf("%-10s %10d %10.6f\n", method, total, omp_get_wtime() - start);
}

int main(void) {
    // Each pair sums to two, so the expected total for these inputs is count.
    for (int i = 0; i < count; ++i) {
        values[i] = (i % 2 == 0) ? 3 : -1;
    }

    puts("method            sum    seconds");
    double start = omp_get_wtime();
    int serial = sum_serial();
    print_result("serial", serial, start);

    start = omp_get_wtime();
    int critical = sum_critical();
    print_result("critical", critical, start);

    unsigned long long retries;
    int lock_free;
    start = omp_get_wtime();
    int cas = sum_cas(&retries, &lock_free);
    print_result("CAS", cas, start);

    start = omp_get_wtime();
    int reduction = sum_reduction();
    print_result("reduction", reduction, start);

    printf("CAS retries = %llu, atomic_int lock-free = %s\n", retries, lock_free ? "yes" : "no");
    return serial == count && critical == count && cas == count && reduction == count ? 0 : 1;
}
