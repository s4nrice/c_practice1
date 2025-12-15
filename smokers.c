#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>
#include <stdint.h>

#define TOBACCO 1
#define PAPER   2
#define MATCHES 4

sem_t smoker_sem[3];
pthread_mutex_t table_mutex = PTHREAD_MUTEX_INITIALIZER;
sem_t table_empty;
int table = 0;

void *bartender(void *arg) {
    (void)arg;
    while (1) {
        sem_wait(&table_empty);

        int choice = rand() % 3;
        int items;
        const char *items_str;

        if (choice == 0) {
            items = TOBACCO | PAPER;
            items_str = "Табак + Бумага";
        } else if (choice == 1) {
            items = PAPER | MATCHES;
            items_str = "Бумага + Спички";
        } else {
            items = TOBACCO | MATCHES;
            items_str = "Табак + Спички";
        }

        pthread_mutex_lock(&table_mutex);
        table = items;
        pthread_mutex_unlock(&table_mutex);

        printf("\n=== Бармен кладёт на стол: %s ===\n", items_str);

        sleep(1);

        if (items == (PAPER | MATCHES)) {
            sem_post(&smoker_sem[0]); // у кого есть табак — берёт бумагу+спички
        } else if (items == (TOBACCO | MATCHES)) {
            sem_post(&smoker_sem[1]); // у кого есть бумага
        } else if (items == (TOBACCO | PAPER)) {
            sem_post(&smoker_sem[2]); // у кого есть спички
    }
    return NULL;
}

void *smoker(void *arg) {
    intptr_t id = (intptr_t)arg;
    const char *names[3] = {"Табачник", "Бумажник", "Спичечник"};

    while (1) {
        sem_wait(&smoker_sem[id]);

        pthread_mutex_lock(&table_mutex);
        int items_on_table = table;
        table = 0;
        pthread_mutex_unlock(&table_mutex);

        sem_post(&table_empty);

        printf("%s забирает ингредиенты (маска=%d) и крутит сигарету...\n",
               names[id], items_on_table);
        sleep(2); // скрутил
        printf("%s курит...\n", names[id]);
        sleep(2); // курит
    }
    return NULL;
}

int main() {
    srand((unsigned)time(NULL));

    pthread_t bartender_thread;
    pthread_t smokers[3];

    sem_init(&table_empty, 0, 1);
    for (int i = 0; i < 3; i++) {
        sem_init(&smoker_sem[i], 0, 0);
    }

    if (pthread_create(&bartender_thread, NULL, bartender, NULL) != 0) {
        perror("pthread_create bartender");
        return 1;
    }

    for (intptr_t i = 0; i < 3; i++) {
        if (pthread_create(&smokers[i], NULL, smoker, (void*)i) != 0) {
            perror("pthread_create smoker");
            return 1;
        }
    }

    pthread_join(bartender_thread, NULL);
    for (int i = 0; i < 3; i++) sem_destroy(&smoker_sem[i]);
    sem_destroy(&table_empty);
    pthread_mutex_destroy(&table_mutex);

    return 0;
}
