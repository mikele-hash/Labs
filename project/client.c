#include "chat.h"
#include <stdlib.h>
#include <pthread.h>

static World* w;
static Slot* me;
static volatile int stop=0;

static void* receiver(void* arg){
    (void)arg;
    while(1){
        sem_wait(&me->inbox_sem);
        if(stop) break;
        if(me->inbox.count==0) continue;
        Message m=me->inbox.m[me->inbox.head];
        me->inbox.head=(me->inbox.head+1)%INBOX_CAP; me->inbox.count--;
        out("["); out(m.from); out("] "); out_line(m.text);
    }
    return NULL;
}

static void push_req(Request* q){
    ReqRing* r=&me->req;
    if(r->count>=REQ_CAP) return;
    r->r[r->tail]=*q; r->tail=(r->tail+1)%REQ_CAP; r->count++;
    sem_post(&me->req_sem);
}

int main(int argc,char** argv){
    char login[LOGIN_LEN];
    if(argc>1) strncpy(login,argv[1],LOGIN_LEN);
    else { out("login: "); read_line(login,LOGIN_LEN); }
    login[LOGIN_LEN-1]=0;

    int fd=shm_open(WORLD_NAME, O_RDWR, 0666);
    if(fd==-1){ out_line("нет сервера"); return 1; }
    w=(World*)mmap(NULL,sizeof(World),PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);
    if(w==MAP_FAILED){ out_line("mmap failed"); return 1; }

    // вход через lobby
    sem_wait(&w->lobby_mutex);
    strncpy(w->lobby[w->ltail],login,LOGIN_LEN);
    w->ltail=(w->ltail+1)%LOBBY_CAP; w->lcount++;
    sem_post(&w->lobby_mutex); sem_post(&w->lobby_sem);

    int idx=-1;
    while(idx==-1){
        for(int i=0;i<MAX_CLIENTS;i++)
            if(w->slots[i].used && strcmp(w->slots[i].login,login)==0){ idx=i; break; }
        if(idx==-1) usleep(10000);
    }
    me=&w->slots[idx];

    pthread_t th; pthread_create(&th,NULL,receiver,NULL);
    out_line("Команды: send <to> <text> | later <sec> <to> <text> | exit");

    char line[512];
    while(1){
        out("> ");
        if(read_line(line,sizeof line)==0) break;   // пустая строка / EOF = выход
        char* cmd=strtok(line," ");
        if(!cmd) continue;
        Request q; memset(&q,0,sizeof q);

        if(strcmp(cmd,"send")==0){
            char* to=strtok(NULL," "); if(!to) continue;
            char* text=to+strlen(to)+1;
            q.type=CMD_SEND; strncpy(q.to,to,LOGIN_LEN); strncpy(q.text,text,TEXT_LEN);
            push_req(&q);
        } else if(strcmp(cmd,"later")==0){
            char* sec=strtok(NULL," "); char* to=strtok(NULL," ");
            if(!sec||!to) continue;
            char* text=to+strlen(to)+1;
            q.type=CMD_LATER; q.when=time(NULL)+atoi(sec);
            strncpy(q.to,to,LOGIN_LEN); strncpy(q.text,text,TEXT_LEN);
            push_req(&q);
        } else if(strcmp(cmd,"exit")==0){
            q.type=CMD_LOGOUT; push_req(&q);
            stop=1; sem_post(&me->inbox_sem);
            pthread_join(th,NULL);
            break;
        }
    }
    munmap(w,sizeof(World)); close(fd);
    return 0;
}
