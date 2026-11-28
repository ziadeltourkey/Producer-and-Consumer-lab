// hona yrkod elproducer.cpp
// usage: ./producer <comodity> <mean> <stddev> <sleep_ms> <buffer_size>
// mmkn n48l dh: ./producer NATURALGAS 7.1 0.5 200 40

#include <fcntl.h>
#include <semaphore.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>

const char* shm_name  = "/pc_shm";
const char* sem_mutex = "/pc_mutex";   
const char* sem_empty = "/pc_empty";   
const char* sem_full  = "/pc_full";    

struct entry {
    char name[11];
    double price; };

struct shared_data {
    int in;    // elslot elgaya 34an nktb feeha
    int out; };  // elslot elgaya 34an n2ra 

// h prents log line wa7d to stderr b elw2t el7ali sa3tha "ms rsolutoin"
void write_log(const char* name, const char* format, ...) {
    timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    tm t;
    localtime_r(&ts.tv_sec, &t);
    char when[32];
    strftime(when, sizeof when, "%Y/%m/%d %H:%M:%S", &t);

    char text[200];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof text, format, args);
    va_end(args);

    fprintf(stderr, "[%s.%03ld] %s: %s\n", when, ts.tv_nsec / 1000000, name, text); }

int main(int argc, char* argv[]) {
    if (argc != 6) {
        fprintf(stderr, "usage: %s <commodity> <mean> <stddev> <sleep_ms> <buffer_size>\n", argv[0]);
        return 1; }
    const char* name = argv[1];
    double mean = atof(argv[2]);
    double stddev = atof(argv[3]);
    int sleep_ms = atoi(argv[4]);
    int n = atoi(argv[5]);
    if (strlen(name) > 10 || stddev < 0 || sleep_ms < 0 || n < 1) {
        fprintf(stderr, "invalid arguments\n");
        return 1; }


    // l el shard mmory
    size_t size = sizeof(shared_data) + n * sizeof(entry);
    int fd = shm_open(shm_name, O_CREAT | O_RDWR, 0666);
    if (fd == -1) { perror("shm_open"); return 1; }
    if (ftruncate(fd, size) == -1) { perror("ftruncate"); return 1; }
    void* mem = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (mem == MAP_FAILED) { perror("mmap"); return 1; }
    shared_data* shm = (shared_data*)mem;
    entry* buffer = (entry*)(shm + 1);

    // hna trkod elsmaphors
    sem_t* mutex = sem_open(sem_mutex, O_CREAT, 0666, 1);
    sem_t* empty = sem_open(sem_empty, O_CREAT, 0666, n);
    sem_t* full  = sem_open(sem_full,  O_CREAT, 0666, 0);
    if (mutex == SEM_FAILED || empty == SEM_FAILED || full == SEM_FAILED) {
        perror("sem_open");
        return 1; }

    std::mt19937 gen(std::random_device{}());
    std::normal_distribution<double> dist(mean, stddev);

    while (true) {
        double price = dist(gen);
        if (price < 0) price = 0;
        write_log(name, "generating a new value %.2f", price);

        sem_wait(empty);   // bystna elslot elfady
        write_log(name, "trying to get mutex on shared buffer");
        sem_wait(mutex);

        write_log(name, "placing %.2f on shared buffer", price);
        strcpy(buffer[shm->in].name, name);
        buffer[shm->in].price = price;
        shm->in = (shm->in + 1) % n;

        sem_post(mutex);
        sem_post(full);    

        write_log(name, "sleeping for %d ms", sleep_ms);
        timespec delay = {sleep_ms / 1000, (sleep_ms % 1000) * 1000000L};
        nanosleep(&delay, NULL);
    }
}
