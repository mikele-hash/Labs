#ifndef CHAT_H
#define CHAT_H
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <semaphore.h>
#include <time.h>

#define WORLD_NAME "/chat_world"
#define MAX_CLIENTS 8
#define LOGIN_LEN 32
#define TEXT_LEN 256
#define INBOX_CAP 16
#define REQ_CAP 16
#define DEFER_CAP 64
#define LOBBY_CAP 8

#define CMD_SEND 1
#define CMD_LATER 2
#define CMD_LOGOUT 3

typedef struct { char from[LOGIN_LEN]; char text[TEXT_LEN]; long when; } Message;
typedef struct { int type; char to[LOGIN_LEN]; char text[TEXT_LEN]; long when; } Request;

typedef struct { Message m[INBOX_CAP]; int head, tail, count; } MsgRing;
typedef struct { Request r[REQ_CAP]; int head, tail, count; } ReqRing;

typedef struct {
    char login[LOGIN_LEN];
    int used, online;
    MsgRing inbox;      // сервер -> клиент
    ReqRing req;        // клиент -> сервер
    sem_t inbox_sem, req_sem;
} Slot;

typedef struct { Message m[DEFER_CAP]; int count; } Defer;

typedef struct {
    Slot slots[MAX_CLIENTS];
    Defer defer;
    char lobby[LOBBY_CAP][LOGIN_LEN];
    int lhead, ltail, lcount;
    sem_t lobby_sem, lobby_mutex;
} World;

/* ---- маленькие хелперы вывода (без stdio) ---- */
static void out(const char* s){ write(STDOUT_FILENO, s, strlen(s)); }
static void out_line(const char* s){ out(s); out("\n"); }
static void print_long(long v){
    char b[32]; int i=31; b[i]=0; int neg=v<0; if(neg)v=-v;
    do{ b[--i]='0'+v%10; v/=10; }while(v);
    if(neg)b[--i]='-'; out(b+i);
}
static int read_line(char* buf,int max){
    int n=0; char c;
    while(n<max-1 && read(STDIN_FILENO,&c,1)==1){ if(c=='\n')break; buf[n++]=c; }
    buf[n]=0; return n;
}
#endif
