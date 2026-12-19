#include "chat.h"
#include <stdlib.h>
#include <signal.h>

static World* w;
static volatile sig_atomic_t run = 1;
static void on_sig(int s){ (void)s; run = 0; }

static void ring_push_msg(MsgRing* r, Message* m){
    if(r->count>=INBOX_CAP) return;
    r->m[r->tail]=*m; r->tail=(r->tail+1)%INBOX_CAP; r->count++;
}
static int ring_pop_req(ReqRing* r, Request* q){
    if(r->count==0) return 0;
    *q=r->r[r->head]; r->head=(r->head+1)%REQ_CAP; r->count--; return 1;
}

static int find_slot(const char* login){
    for(int i=0;i<MAX_CLIENTS;i++) if(w->slots[i].used && strcmp(w->slots[i].login,login)==0) return i;
    return -1;
}
static int free_slot(void){
    for(int i=0;i<MAX_CLIENTS;i++) if(!w->slots[i].used) return i;
    return -1;
}
static void deliver(int idx, Message* m){
    ring_push_msg(&w->slots[idx].inbox, m);
    sem_post(&w->slots[idx].inbox_sem);
}
static void add_defer(Message* m){
    if(w->defer.count<DEFER_CAP) w->defer.m[w->defer.count++]=*m;
}
static void flush_due(const char* login, long now){
    for(int i=0;i<w->defer.count;){
        Message* d=&w->defer.m[i];
        if(strcmp(d->to,login)==0 && d->when<=now){
            int t=find_slot(login);
            if(t>=0 && w->slots[t].online){ deliver(t,d); }
            else { i++; continue; }
            w->defer.m[i]=w->defer.m[--w->defer.count];
        } else i++;
    }
}

static void handle_req(int idx, Request* q){
    Slot* s=&w->slots[idx];
    if(q->type==CMD_SEND){
        Message m; memset(&m,0,sizeof m);
        strncpy(m.from,s->login,LOGIN_LEN); strncpy(m.to,q->to,LOGIN_LEN);
        strncpy(m.text,q->text,TEXT_LEN); m.when=0;
        int t=find_slot(q->to);
        if(t>=0 && w->slots[t].online) deliver(t,&m);
        else { m.when=time(NULL); add_defer(&m); }
    }
    else if(q->type==CMD_LATER){
        Message m; memset(&m,0,sizeof m);
        strncpy(m.from,s->login,LOGIN_LEN); strncpy(m.to,q->to,LOGIN_LEN);
        strncpy(m.text,q->text,TEXT_LEN); m.when=q->when;
        add_defer(&m);
        out_line("[server] отложенное сообщение принято");
    }
    else if(q->type==CMD_LOGOUT){
        s->online=0;
        out("[server] вышел: "); out_line(s->login);
    }
}

int main(void){
    signal(SIGINT, on_sig);
    signal(SIGTERM, on_sig);

    int fd=shm_open(WORLD_NAME, O_CREAT|O_RDWR, 0666);
    if(fd==-1){ out_line("shm_open failed"); return 1; }
    ftruncate(fd, sizeof(World));
    w=(World*)mmap(NULL,sizeof(World),PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);
    if(w==MAP_FAILED){ out_line("mmap failed"); return 1; }
    memset(w,0,sizeof(World));
    for(int i=0;i<MAX_CLIENTS;i++){ sem_init(&w->slots[i].inbox_sem,1,0); sem_init(&w->slots[i].req_sem,1,0); }
    sem_init(&w->lobby_sem,1,0); sem_init(&w->lobby_mutex,1,1);
    out_line("[server] запущен, жду клиентов... (Ctrl+C — выход)");

    while(run){

        while(sem_trywait(&w->lobby_sem)==0){
            sem_wait(&w->lobby_mutex);
            char login[LOGIN_LEN]; strncpy(login,w->lobby[w->lhead],LOGIN_LEN);
            w->lhead=(w->lhead+1)%LOBBY_CAP; w->lcount--;
            sem_post(&w->lobby_mutex);
            int idx=find_slot(login);
            if(idx==-1) idx=free_slot();
            if(idx==-1){ out_line("[server] нет свободных слотов"); continue; }
            Slot* s=&w->slots[idx];
            strncpy(s->login,login,LOGIN_LEN); s->used=1; s->online=1;
            out("[server] вошёл: "); out_line(login);
            flush_due(login, time(NULL));
        }

        for(int i=0;i<MAX_CLIENTS;i++){
            if(!w->slots[i].used || !w->slots[i].online) continue;
            Request q;
            while(sem_trywait(&w->slots[i].req_sem)==0){
                if(ring_pop_req(&w->slots[i].req,&q)) handle_req(i,&q);
            }
        }

        long now=time(NULL);
        for(int i=0;i<w->defer.count;){
            Message* d=&w->defer.m[i];
            int t=find_slot(d->to);
            if(d->when<=now && t>=0 && w->slots[t].online){
                deliver(t,d);
                out("[server] доставлено отложенное для "); out_line(d->to);
                w->defer.m[i]=w->defer.m[--w->defer.count];
            } else i++;
        }
        usleep(10000);
    }

    munmap(w, sizeof(World));
    close(fd);
    shm_unlink(WORLD_NAME);
    out_line("[server] остановлен, память освобождена");
    return 0;
}
