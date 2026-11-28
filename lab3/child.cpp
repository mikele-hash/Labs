#include <string>
#include <cstring>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <semaphore.h>

#define MAX_STR_LEN 1024

struct SharedData {
    char buffer[MAX_STR_LEN];
    int done;
};

static void out_line(const std::string& s) {
    write(STDOUT_FILENO, s.data(), s.size());
    write(STDOUT_FILENO, "\n", 1);
}

static void err_line(const char* s) {
    write(STDERR_FILENO, s, strlen(s));
    write(STDERR_FILENO, "\n", 1);
}

static bool isVowel(char c) {
    return c=='a'||c=='e'||c=='i'||c=='o'||c=='u'||c=='y'||
           c=='A'||c=='E'||c=='I'||c=='O'||c=='U'||c=='Y';
}

int main(int argc, char* argv[]) {
    if (argc < 5) {
        err_line("Usage: ./child3 <num> <shm_name> <sem_data> <sem_ack>");
        return 1;
    }

    int shm_fd = shm_open(argv[2], O_RDONLY, 0666);
    if (shm_fd == -1) { err_line("shm_open failed"); return 1; }

    SharedData* shared = (SharedData*)mmap(NULL, sizeof(SharedData),
                                           PROT_READ, MAP_SHARED, shm_fd, 0);
    if (shared == MAP_FAILED) {
        err_line("mmap failed"); close(shm_fd); return 1;
    }

    sem_t* sem_data = sem_open(argv[3], 0); 
    sem_t* sem_ack  = sem_open(argv[4], 0);
    if (sem_data == SEM_FAILED || sem_ack == SEM_FAILED) {
        err_line("sem_open failed");
        munmap(shared, sizeof(SharedData)); close(shm_fd);
        return 1;
    }

    while (true) {
        sem_wait(sem_data);          
        if (shared->done) break;     

        if (strlen(shared->buffer) == 0) {
            sem_post(sem_ack);       
            continue;
        }

        std::string result;
        for (const char* p = shared->buffer; *p; ++p)
            if (!isVowel(*p)) result += *p;

        std::string msg = "Child";
        msg += argv[1];
        msg += ": ";
        msg += result;
        out_line(msg);

        sem_post(sem_ack);           
    }

    sem_close(sem_data);
    sem_close(sem_ack);
    munmap(shared, sizeof(SharedData));
    close(shm_fd);
    return 0;
}
