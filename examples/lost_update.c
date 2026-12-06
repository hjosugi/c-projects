#include <omp.h>
#include <stdatomic.h>
#include <stdio.h>

int main(void) {
    atomic_int counter = 0;
    int threads = 0;

    omp_set_dynamic(0);
#pragma omp parallel num_threads(2) default(none) shared(counter, threads)
    {
        int snapshot = atomic_load_explicit(&counter, memory_order_relaxed);
        // Both workers finish reading zero before either can store one.
#pragma omp barrier
        atomic_store_explicit(&counter, snapshot + 1, memory_order_relaxed);
#pragma omp single
        threads = omp_get_num_threads();
    }

    if (threads < 2) {
        puts("This example needs two OpenMP threads.");
        return 77;
    }
    int total = atomic_load_explicit(&counter, memory_order_relaxed);
    printf("increments = %d, final counter = %d\n", threads, total);
    return total == 1 ? 0 : 1;
}
