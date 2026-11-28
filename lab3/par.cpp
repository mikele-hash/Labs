#include <string>
#include <cstring>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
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

static std::string read_line() {
    std::string line; char c;
    while (read(STDIN_FILENO, &c, 1) == 1) {
        if (c == '\n') break;
        line += c;
    }
    return line;
}

int main() {
    std::string id = std::to_string(getpid());
    std::string shm1n = "/lab3_shm_"  + id + "_1";
    std::string shm2n = "/lab3_shm_"  + id + "_2";
    std::string d1n   = "/lab3_data_" + id + "_1";
    std::string a1n   = "/lab3_ack_"  + id + "_1";
    std::string d2n   = "/lab3_data_" + id + "_2";
    std::string a2n   = "/lab3_ack_"  + id + "_2";

    int fd1 = shm_open(shm1n.c_str(), O_CREAT | O_RDWR, 0666);
    int fd2 = shm_open(shm2n.c_str(), O_CREAT | O_RDWR, 0666);
    if (fd1 == -1 || fd2 == -1) { err_line("shm_open failed"); return 1; }
    ftruncate(fd1, sizeof(SharedData));
    ftruncate(fd2, sizeof(SharedData));

    SharedData* shm1 = (SharedData*)mmap(NULL, sizeof(SharedData),
                                         PROT_READ | PROT_WRITE, MAP_SHARED, fd1, 0);
    SharedData* shm2 = (SharedData*)mmap(NULL, sizeof(SharedData),
                                         PROT_READ | PROT_WRITE, MAP_SHARED, fd2, 0);
    if (shm1 == MAP_FAILED || shm2 == MAP_FAILED) { err_line("mmap failed"); return 1; }
    shm1->done = 0; shm1->buffer[0] = '\0';
    shm2->done = 0; shm2->buffer[0] = '\0';

    sem_t* d1 = sem_open(d1n.c_str(), O_CREAT, 0666, 0);
    sem_t* a1 = sem_open(a1n.c_str(), O_CREAT, 0666, 1);
    sem_t* d2 = sem_open(d2n.c_str(), O_CREAT, 0666, 0);
    sem_t* a2 = sem_open(a2n.c_str(), O_CREAT, 0666, 1);
    if (d1==SEM_FAILED || a1==SEM_FAILED || d2==SEM_FAILED || a2==SEM_FAILED) {
        err_line("sem_open failed"); return 1;
    }

    pid_t c1 = fork();
    if (c1 < 0) { err_line("fork failed"); return 1; }
    if (c1 == 0) {
        char* args[] = { (char*)"./child", (char*)"1",
                         (char*)shm1n.c_str(), (char*)d1n.c_str(), (char*)a1n.c_str(), NULL };
        execv("./child", args);
        err_line("exec failed"); _exit(1);
    }

    pid_t c2 = fork();
    if (c2 < 0) { err_line("fork failed"); return 1; }
    if (c2 == 0) {
        char* args[] = { (char*)"./child", (char*)"2",
                         (char*)shm2n.c_str(), (char*)d2n.c_str(), (char*)a2n.c_str(), NULL };
        execv("./child", args);
        err_line("exec failed"); _exit(1);
    }

    out_line("Введите строки (пустая строка — выход):");
    while (true) {
        write(STDOUT_FILENO, "> ", 2);
        std::string line = read_line();
        if (line.empty()) break;
        if (line.size() >= MAX_STR_LEN) { err_line("строка слишком длинная"); continue; }

        if (line.size() > 10) {          // длинные → child2
            sem_wait(a2);                // ждём, пока буфер свободен
            strncpy(shm2->buffer, line.c_str(), MAX_STR_LEN - 1);
            shm2->buffer[MAX_STR_LEN - 1] = '\0';
            shm2->done = 0;
            sem_post(d2);                // сигнал: данные готовы
        } else {                          // короткие → child1
            sem_wait(a1);
            strncpy(shm1->buffer, line.c_str(), MAX_STR_LEN - 1);
            shm1->buffer[MAX_STR_LEN - 1] = '\0';
            shm1->done = 0;
            sem_post(d1);
        }
    }

    sem_wait(a1); shm1->done = 1; sem_post(d1);
    sem_wait(a2); shm2->done = 1; sem_post(d2);
    wait(NULL); wait(NULL);

    sem_close(d1);
    sem_close(a1); 
    sem_close(d2); 
    sem_close(a2);
    sem_unlink(d1n.c_str()); 
    sem_unlink(a1n.c_str());
    sem_unlink(d2n.c_str()); 
    sem_unlink(a2n.c_str());
    munmap(shm1, sizeof(SharedData)); 
    munmap(shm2, sizeof(SharedData));
    close(fd1); 
    close(fd2);
    shm_unlink(shm1n.c_str()); 
    shm_unlink(shm2n.c_str());

    return 0;
}
