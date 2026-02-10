#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define BUFFER_SIZE 10

// Structure to hold factors for the Consumer
typedef struct
{
    long number;
    long *factors;
    int count;
} Result;

// Shared Buffer Structure
typedef struct
{
    void *items[BUFFER_SIZE];
    int count;
    int in;
    int out;
    pthread_mutex_t mutex;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
    int done; // Flag to signal no more data
} Buffer;

// Initialize buffer
void init_buffer(Buffer *b)
{
    b->count = b->in = b->out = 0;
    b->done = 0;
    pthread_mutex_init(&b->mutex, NULL);
    pthread_cond_init(&b->not_full, NULL);
    pthread_cond_init(&b->not_empty, NULL);
}

// Thread-safe push
void push(Buffer *b, void *item)
{
    pthread_mutex_lock(&b->mutex);
    while (b->count == BUFFER_SIZE)
    {
        pthread_cond_wait(&b->not_full, &b->mutex);
    }
    b->items[b->in] = item;
    b->in = (b->in + 1) % BUFFER_SIZE;
    b->count++;
    pthread_cond_signal(&b->not_empty);
    pthread_mutex_unlock(&b->mutex);
}

// Thread-safe pop
void *pop(Buffer *b)
{
    pthread_mutex_lock(&b->mutex);
    while (b->count == 0 && !b->done)
    {
        pthread_cond_wait(&b->not_empty, &b->mutex);
    }
    if (b->count == 0 && b->done)
    {
        pthread_mutex_unlock(&b->mutex);
        return NULL;
    }
    void *item = b->items[b->out];
    b->out = (b->out + 1) % BUFFER_SIZE;
    b->count--;
    pthread_cond_signal(&b->not_full);
    pthread_mutex_unlock(&b->mutex);
    return item;
}

Buffer main_to_prod;
Buffer prod_to_cons;

void *producer_func(void *arg)
{
    while (1)
    {
        long *num_ptr = (long *)pop(&main_to_prod);
        if (num_ptr == NULL)
            break;

        long n = *num_ptr;
        Result *res = malloc(sizeof(Result));
        res->number = n;
        res->factors = malloc(sizeof(long) * 64); // Sufficient for long
        res->count = 0;

        // Simple factorization
        long temp = n;
        for (long i = 2; i <= temp; i++)
        {
            while (temp % i == 0)
            {
                res->factors[res->count++] = i;
                temp /= i;
            }
        }

        push(&prod_to_cons, res);
        free(num_ptr);
    }

    pthread_mutex_lock(&prod_to_cons.mutex);
    prod_to_cons.done = 1;
    pthread_cond_broadcast(&prod_to_cons.not_empty);
    pthread_mutex_unlock(&prod_to_cons.mutex);
    return NULL;
}

void *consumer_func(void *arg)
{
    while (1)
    {
        Result *res = (Result *)pop(&prod_to_cons);
        if (res == NULL)
            break;

        printf("%ld: ", res->number);
        for (int i = 0; i < res->count; i++)
        {
            printf("%ld%s", res->factors[i], (i == res->count - 1) ? "" : " ");
        }
        printf("\n");

        free(res->factors);
        free(res);
    }
    return NULL;
}

int main(int argc, char *argv[])
{
    if (argc < 2)
        return 0;

    init_buffer(&main_to_prod);
    init_buffer(&prod_to_cons);

    pthread_t prod_tid, cons_tid;
    pthread_create(&prod_tid, NULL, producer_func, NULL);
    pthread_create(&cons_tid, NULL, consumer_func, NULL);

    for (int i = 1; i < argc; i++)
    {
        long *n = malloc(sizeof(long));
        *n = atol(argv[i]);
        push(&main_to_prod, n);
    }

    pthread_mutex_lock(&main_to_prod.mutex);
    main_to_prod.done = 1;
    pthread_cond_broadcast(&main_to_prod.not_empty);
    pthread_mutex_unlock(&main_to_prod.mutex);

    pthread_join(prod_tid, NULL);
    pthread_join(cons_tid, NULL);

    return 0;
}