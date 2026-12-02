/* test_buffer.c - buffer.c-ийн unit тест
 *  1) буруу хэмжээг татгалзах (0, 65)
 *  2) 1P+1C: 1, 5, 64 нүдэнд 10 000 item FIFO дарааллаар ирэх
 *  3) (БД2) 4P+4C: 40 000 item, item бүр яг нэг удаа авагдах (алдагдах,
 *     давхардах ёсгүй), insert/remove-ийн буцаах утга бүр 0 байх
 */
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include "../src/buffer.h"

#define N      10000
#define NP     4
#define NC     4

static int fails = 0;     /* insert/remove -1 буцаасан тоо */
static pthread_mutex_t fl = PTHREAD_MUTEX_INITIALIZER;

static void fail(void) { pthread_mutex_lock(&fl); fails++; pthread_mutex_unlock(&fl); }

static void *prod(void *p) {
    (void)p;
    for (int i = 1; i <= N; i++)
        if (insert_item(i) != 0) fail();
    return NULL;
}

static void *cons(void *p) {
    int *errors = p;
    buffer_item x;
    for (int i = 1; i <= N; i++) {
        if (remove_item(&x) != 0) { fail(); continue; }
        if (x != i) (*errors)++;
    }
    return NULL;
}

/* --- олон producer/consumer --- */
static unsigned char seen[NP * N];
static pthread_mutex_t seen_lock = PTHREAD_MUTEX_INITIALIZER;
static int dup = 0;

static void *mprod(void *p) {
    int base = *(int *)p * N;
    for (int i = 0; i < N; i++)
        if (insert_item(base + i) != 0) fail();
    return NULL;
}

static void *mcons(void *p) {
    (void)p;
    buffer_item x;
    for (int i = 0; i < N * NP / NC; i++) {
        if (remove_item(&x) != 0) { fail(); continue; }
        pthread_mutex_lock(&seen_lock);
        if (x < 0 || x >= NP * N || seen[x]++) dup++;
        pthread_mutex_unlock(&seen_lock);
    }
    return NULL;
}

int main(void) {
    printf("init(0)  -> %d (хүлээгдэх: -1)\n", buffer_init(0));
    printf("init(65) -> %d (хүлээгдэх: -1)\n", buffer_init(65));

    int sizes[] = {1, 5, 64};
    for (int k = 0; k < 3; k++) {
        int errors = 0;
        fails = 0;
        if (buffer_init(sizes[k]) != 0) { printf("size=%d init FAIL\n", sizes[k]); return 1; }
        pthread_t p, c;
        pthread_create(&p, NULL, prod, NULL);
        pthread_create(&c, NULL, cons, &errors);
        pthread_join(p, NULL);
        pthread_join(c, NULL);
        buffer_destroy();
        printf("size=%-2d  %d item, алдаа=%d, буцаах утга алдаа=%d  %s\n",
               sizes[k], N, errors, fails, errors || fails ? "FAIL" : "PASS");
    }

    /* 4P + 4C, 3 нүд */
    fails = 0;
    memset(seen, 0, sizeof seen);
    if (buffer_init(3) != 0) return 1;
    pthread_t tp[NP], tc[NC];
    int ids[NP];
    for (int i = 0; i < NP; i++) { ids[i] = i; pthread_create(&tp[i], NULL, mprod, &ids[i]); }
    for (int i = 0; i < NC; i++) pthread_create(&tc[i], NULL, mcons, NULL);
    for (int i = 0; i < NP; i++) pthread_join(tp[i], NULL);
    for (int i = 0; i < NC; i++) pthread_join(tc[i], NULL);
    buffer_destroy();
    int missing = 0;
    for (int i = 0; i < NP * N; i++) if (!seen[i]) missing++;
    printf("4P+4C   %d item, давхардсан=%d, алдагдсан=%d, буцаах утга алдаа=%d  %s\n",
           NP * N, dup, missing, fails, dup || missing || fails ? "FAIL" : "PASS");
    return 0;
}
