// consumer.cpp
// usage: ./consumer <buffer_size>
// example: ./consumer 40

#include <fcntl.h>
#include <semaphore.h>
#include <signal.h>
#include <sys/mman.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h>

// these definitions must be the same in producer.cpp
const char* shm_name  = "/pc_shm";
const char* sem_mutex = "/pc_mutex";
const char* sem_empty = "/pc_empty";
const char* sem_full  = "/pc_full";

struct entry {
    char name[11];
    double price;
};

struct shared_data {
    int in;
    int out;
};

// commodities in alphabetical order
const char* names[11] = {"ALUMINIUM", "COPPER", "COTTON", "CRUDEOIL", "GOLD", "LEAD",
                         "MENTHAOIL", "NATURALGAS", "NICKEL", "SILVER", "ZINC"};

struct stats {
    double last[5];   // last 5 readings (circular)
    int count;        // number of readings received so far
    double price;     // current price
    double avg;       // average of the current and past 4 readings
    int price_dir;    // 1 = up, -1 = down, 0 = no change
    int avg_dir;
};
stats table[11];      // global, so everything starts at 0

const char* red   = "\033[31m";
const char* green = "\033[32m";
const char* cyan  = "\033[36m";
const char* reset = "\033[0m";

// Ctrl+C: remove the shared memory and the semaphores, then exit
void cleanup(int) {
    sem_unlink(sem_mutex);
    sem_unlink(sem_empty);
    sem_unlink(sem_full);
    shm_unlink(shm_name);
    _exit(0);
}

void print_value(double value, int dir, int count) {
    const char* color = reset;
    if (dir > 0) color = green;
    else if (dir < 0) color = red;
    else if (count == 0) color = cyan;
    const char* arrow = " ";
    if (dir > 0) arrow = "\xE2\x86\x91";        // up arrow
    else if (dir < 0) arrow = "\xE2\x86\x93";   // down arrow
    printf("%s%7.2lf%s%s", color, value, arrow, reset);
}

void draw() {
    const char* line = "+-------------+----------+----------+\n";
    printf("\033[1;1H\033[2J");   // move cursor to top and clear the screen
    printf("%s", line);
    printf("| %-11s | %-8s | %-8s |\n", "Currency", "Price", "AvgPrice");
    printf("%s", line);
    for (int i = 0; i < 11; i++) {
        printf("| %-11s | ", names[i]);
        print_value(table[i].price, table[i].price_dir, table[i].count);
        printf(" | ");
        print_value(table[i].avg, table[i].avg_dir, table[i].count);
        printf(" |\n");
    }
    printf("%s", line);
    fflush(stdout);
}

void update(stats& s, double price) {
    double old_price = s.price;
    double old_avg = s.avg;

    s.price = price;
    s.last[s.count % 5] = price;
    s.count++;

    int k = s.count < 5 ? s.count : 5;   // how many readings we have (max 5)
    double sum = 0;
    for (int i = 0; i < k; i++) sum += s.last[i];
    s.avg = sum / k;

    s.price_dir = price > old_price ? 1 : (price < old_price ? -1 : 0);
    s.avg_dir = s.avg > old_avg ? 1 : (s.avg < old_avg ? -1 : 0);
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s <buffer_size>\n", argv[0]);
        return 1;
    }
    int n = atoi(argv[1]);
    if (n < 1) {
        fprintf(stderr, "invalid buffer size\n");
        return 1;
    }

    size_t size = sizeof(shared_data) + n * sizeof(entry);
    int fd = shm_open(shm_name, O_CREAT | O_RDWR, 0666);
    if (fd == -1) { perror("shm_open"); return 1; }
    if (ftruncate(fd, size) == -1) { perror("ftruncate"); return 1; }
    void* mem = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (mem == MAP_FAILED) { perror("mmap"); return 1; }
    shared_data* shm = (shared_data*)mem;
    entry* buffer = (entry*)(shm + 1);

    sem_t* mutex = sem_open(sem_mutex, O_CREAT, 0666, 1);
    sem_t* empty = sem_open(sem_empty, O_CREAT, 0666, n);
    sem_t* full  = sem_open(sem_full,  O_CREAT, 0666, 0);
    if (mutex == SEM_FAILED || empty == SEM_FAILED || full == SEM_FAILED) {
        perror("sem_open");
        return 1;
    }

    signal(SIGINT, cleanup);
    signal(SIGTERM, cleanup);
    setvbuf(stdout, NULL, _IOFBF, 1 << 16);   // draw each screen with one write (no flicker)

    draw();
    while (true) {
        sem_wait(full);    // wait for a filled slot
        sem_wait(mutex);

        entry e = buffer[shm->out];
        shm->out = (shm->out + 1) % n;

        sem_post(mutex);
        sem_post(empty);   // one more free slot

        for (int i = 0; i < 11; i++) {
            if (strcasecmp(e.name, names[i]) == 0) {
                update(table[i], e.price);
                break;
            }
        }
        draw();
    }
}
