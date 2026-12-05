/* buffer.c - хязгаарлагдмал тойрог буфер (OSC Figure 7.1 / 7.2)
 *
 * insert_item: sem_wait(empty) -> lock(mutex) -> бичих -> unlock -> sem_post(full)
 * remove_item: sem_wait(full)  -> lock(mutex) -> унших -> unlock -> sem_post(empty)
 *
 * БД2 өөрчлөлт:
 *  - JSON event-д семафорын БОДИТ утгыг (sem_getvalue) нэмсэн (шүүмж #1).
 *  - Текст горимын мөрийг mutex дотор хэвлэдэг болгосон (шүүмж #6).
 *  - sem_wait EINTR-ийн үед дахин оролддог, buffer_init алдааны үед
 *    нөөцөө цэвэрлэдэг болсон (шүүмж #13).
 */
#include <stdio.h>
#include <errno.h>
#include <time.h>
#include <pthread.h>
#include <semaphore.h>
#include "buffer.h"

static buffer_item buffer[MAX_BUFFER_SIZE];
static int size;
static int in  = 0;
static int out = 0;
static int count = 0;

static sem_t empty;
static sem_t full;
static pthread_mutex_t mutex;

static int json = 0;
static int text = 0;
static struct timespec t0;
static __thread const char *tname = "main";

void buffer_set_json(int enabled)            { json = enabled; }
void buffer_set_text(int enabled)            { text = enabled; }
void buffer_set_thread_name(const char *n)   { tname = n; }

long buffer_now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (t.tv_sec - t0.tv_sec) * 1000L + (t.tv_nsec - t0.tv_nsec) / 1000000L;
}

/* Семафорын одоогийн утга. sem_getvalue нь агшин зуурын утга буцаана:
 * mutex дотор уншсан ч бусад thread sem_wait/sem_post хийж болох тул
 * empty + full <= size л баталгаатай (sem_wait-ийг давсан боловч
 * sem_post хараахан хийгээгүй "замд яваа" нүд аль ч семафорт тоологдоогүй). */
static int sem_value(sem_t *s)
{
    int v = 0;
    sem_getvalue(s, &v);
    return v < 0 ? 0 : v;      /* Linux дээр сөрөг гарахгүй, бусад POSIX-д болно */
}

static void emit_state(const char *ev, buffer_item item, int slot)
{
    int e = sem_value(&empty), f = sem_value(&full);
    flockfile(stdout);   /* бүх мөрийг нэг дор бичих - бусад thread хүлээнэ */
    printf("{\"t\":%ld,\"ev\":\"%s\",\"who\":\"%s\",\"item\":%d,\"slot\":%d,"
           "\"count\":%d,\"in\":%d,\"out\":%d,\"empty\":%d,\"full\":%d,\"buf\":[",
           buffer_now_ms(), ev, tname, item, slot, count, in, out, e, f);
    for (int i = 0; i < size; i++) {
        /* i нүд дүүрсэн эсэх: out-оос эхлээд count нүд дүүрсэн */
        int filled = ((i - out + size) % size) < count;
        if (filled) printf("%d", buffer[i]);
        else        printf("null");
        if (i < size - 1) putchar(',');
    }
    printf("]}\n");
    funlockfile(stdout);
}

static void emit_simple(const char *ev, const char *reason)
{
    flockfile(stdout);
    printf("{\"t\":%ld,\"ev\":\"%s\",\"who\":\"%s\",\"reason\":\"%s\"}\n",
           buffer_now_ms(), ev, tname, reason);
    funlockfile(stdout);
}

/* Номын текст мөр: "producer 1 produced 123". tname нь "P1" / "C1". */
static void emit_text(const char *verb, buffer_item item)
{
    flockfile(stdout);
    printf("%s %s %s %d\n", tname[0] == 'P' ? "producer" : "consumer",
           tname + 1, verb, item);
    funlockfile(stdout);
}

static int sem_wait_retry(sem_t *s)
{
    while (sem_wait(s) != 0) {
        if (errno != EINTR)          /* дохиогоор тасалдвал дахин хүлээнэ */
            return -1;
    }
    return 0;
}

static int sem_wait_traced(sem_t *s, const char *reason)
{
    while (sem_trywait(s) != 0) {
        if (errno == EINTR)
            continue;
        if (errno != EAGAIN)         /* жинхэнэ алдаа */
            return -1;
        /* EAGAIN: семафор 0 - thread үнэхээр блоклогдоно */
        if (json) emit_simple("wait", reason);
        if (sem_wait_retry(s) != 0)
            return -1;
        if (json) emit_simple("wake", reason);
        return 0;
    }
    return 0;
}

int buffer_init(int n)
{
    if (n < 1 || n > MAX_BUFFER_SIZE)
        return -1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    size = n;
    in = out = count = 0;
    if (pthread_mutex_init(&mutex, NULL) != 0)
        return -1;
    if (sem_init(&empty, 0, n) != 0) {
        pthread_mutex_destroy(&mutex);
        return -1;
    }
    if (sem_init(&full, 0, 0) != 0) {
        sem_destroy(&empty);
        pthread_mutex_destroy(&mutex);
        return -1;
    }
    return 0;
}

void buffer_destroy(void)
{
    sem_destroy(&empty);
    sem_destroy(&full);
    pthread_mutex_destroy(&mutex);
}

int insert_item(buffer_item item)
{
    if (sem_wait_traced(&empty, "full") != 0)
        return -1;
    pthread_mutex_lock(&mutex);

    int slot = in;
    buffer[in] = item;
    in = (in + 1) % size;
    count++;
    if (json)      emit_state("produce", item, slot);
    else if (text) emit_text("produced", item);

    pthread_mutex_unlock(&mutex);
    sem_post(&full);
    return 0;
}

int remove_item(buffer_item *item)
{
    if (sem_wait_traced(&full, "empty") != 0)
        return -1;
    pthread_mutex_lock(&mutex);

    int slot = out;
    *item = buffer[out];
    out = (out + 1) % size;
    count--;
    if (json)      emit_state("consume", *item, slot);
    else if (text) emit_text("consumed", *item);

    pthread_mutex_unlock(&mutex);
    sem_post(&empty);
    return 0;
}
