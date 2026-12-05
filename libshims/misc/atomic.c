#include <stdint.h>

/* Oreo inlines these operations; stock GPU and audio libraries import their C symbols. */
int32_t android_atomic_acquire_load(const volatile int32_t* value) {
    return __atomic_load_n(value, __ATOMIC_ACQUIRE);
}

int32_t android_atomic_inc(volatile int32_t* addr) {
    return __atomic_fetch_add(addr, 1, __ATOMIC_SEQ_CST);
}

int32_t android_atomic_dec(volatile int32_t* addr) {
    return __atomic_fetch_sub(addr, 1, __ATOMIC_SEQ_CST);
}
