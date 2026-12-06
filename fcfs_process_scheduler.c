#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<ctype.h>

#define SIZE 10

int total_processes = 0;
int total_events = 0;

int *process_order = NULL;

typedef struct KillEvent{
    int pid;
    int time;
}KillEvent;

KillEvent *events = NULL;

typedef struct PCB{
    int p_id;
    char *name;

    int cpu_burst;
    int cpu_remaining;

    int io_start;
    int io_duration;
    int io_remaining;

    int completion_time;
    int turnaround_time;
    int waiting_time;

    int is_killed;

    struct PCB *next;
}PCB;

PCB *hashmap[SIZE];

typedef struct qnode{
    int key;
    struct qnode *next;
}qnode;

qnode *r_front = NULL, *r_rear = NULL;
qnode *w_front = NULL, *w_rear = NULL;
qnode *t_front = NULL, *t_rear = NULL;


// HASHMAP

void initial(PCB *hashmap[]){
    for(int i = 0; i < SIZE; i++){
        hashmap[i] = NULL;
    }
}

int hashFunction(int key){
    return (key % SIZE + SIZE) % SIZE;
}

void put(PCB *hashmap[], int p_id, char *name,
         int cpu_burst, int cpu_remaining,
         int io_start, int io_duration, int io_remaining,
         int completion_time, int turnaround_time,
         int waiting_time, int is_killed){

    PCB *newNode = malloc(sizeof(PCB));

    if(newNode == NULL){
        return;
    }

    newNode->name = malloc(strlen(name) + 1);

    if(newNode->name == NULL){
        free(newNode);
        return;
    }

    strcpy(newNode->name, name);

    int index = hashFunction(p_id);

    newNode->p_id = p_id;
    newNode->cpu_burst = cpu_burst;
    newNode->cpu_remaining = cpu_remaining;
    newNode->io_start = io_start;
    newNode->io_duration = io_duration;
    newNode->io_remaining = io_remaining;
    newNode->completion_time = completion_time;
    newNode->turnaround_time = turnaround_time;
    newNode->waiting_time = waiting_time;
    newNode->is_killed = is_killed;

    newNode->next = hashmap[index];
    hashmap[index] = newNode;
}

PCB *get(PCB *hashmap[], int key){

    int index = hashFunction(key);
    PCB *temp = hashmap[index];

    while(temp != NULL){

        if(temp->p_id == key){
            return temp;
        }

        temp = temp->next;
    }

    return NULL;
}


// QUEUE OPERATIONS

void enqueue(qnode **front, qnode **rear, int key){

    qnode *newNode = malloc(sizeof(qnode));

    if(newNode == NULL){
        return;
    }

    newNode->key = key;
    newNode->next = NULL;

    if(*front == NULL){
        *front = newNode;
        *rear = newNode;
        return;
    }

    (*rear)->next = newNode;
    *rear = newNode;
}

void dequeue(qnode **front, qnode **rear){

    if(*front == NULL){
        return;
    }

    qnode *temp = *front;

    *front = (*front)->next;

    if(*front == NULL){
        *rear = NULL;
    }

    free(temp);
}

int removePID(qnode **front, qnode **rear, int pid){
    qnode *temp = *front;
    qnode *prev = NULL;

    while(temp != NULL){

        if(temp->key == pid){

            if(prev == NULL){
                *front = temp->next;
            }
            else{
                prev->next = temp->next;
            }

            if(*rear == temp){
                *rear = prev;
            }

            free(temp);
            return 1;
        }

        prev = temp;
        temp = temp->next;
    }

    return 0;
}


// SIMULATION

void simulate(PCB *hashmap[]){
    int current_time = 0;
    int completed = 0;

    while(completed < total_processes){
        for(int i = 0; i < total_events; i++){
            if(events[i].time == current_time){
                int pid = events[i].pid;
                int removed = removePID(&r_front, &r_rear, pid);
                if(!removed){
                    removed = removePID(&w_front, &w_rear, pid);
                }
                if(removed){
                    PCB *process = get(hashmap, pid);
                    if(process != NULL){
                        process->is_killed = 1;
                        process->completion_time = current_time;
                        enqueue(&t_front, &t_rear, pid);
                        completed++;
                    }
                }
                events[i].time = -1;
            }
        }

        // CPU EXECUTION
        int blocked_pid = -1;
        if(r_front != NULL){
            int pid = r_front->key;
            PCB *process = get(hashmap, pid);
            if(process != NULL){
                process->cpu_remaining--;                
                if(process->cpu_remaining == 0){
                    dequeue(&r_front, &r_rear);
                    process->completion_time = current_time + 1;
                    process->turnaround_time = current_time + 1;
                    process->waiting_time = process->turnaround_time - process->cpu_burst;
                    enqueue(&t_front, &t_rear, pid);
                    completed++;
                }
                // PROCESS NEEDS I/O
                else if(process->io_duration > 0 &&
                        process->io_start >= 0 &&
                        process->cpu_burst - process->cpu_remaining
                        == process->io_start){
                    blocked_pid = pid;
                    process->io_start = -1;
                    dequeue(&r_front, &r_rear);
                }
            }
        }
        // PROCESS EXISTING I/O OPERATIONS
        qnode *temp = w_front;
        qnode *prev = NULL;
        while(temp != NULL){
            PCB *process = get(hashmap, temp->key);
            process->io_remaining--;
            if(process->io_remaining == 0){
                qnode *del = temp;
                if(prev == NULL){
                    w_front = temp->next;
                }
                else{
                    prev->next = temp->next;
                }
                if(w_rear == temp){
                    w_rear = prev;
                }
                temp = temp->next;
                enqueue(&r_front, &r_rear, del->key);
                free(del);
            }
            else{
                prev = temp;
                temp = temp->next;
            }
        }
        if(blocked_pid != -1){
            enqueue(&w_front, &w_rear, blocked_pid);
        }
        current_time++;
    }
}


// FINAL OUTPUT
void displayTerminatedProcesses(PCB *hashmap[]){
    if(total_events > 0){
        printf("%-8s %-15s %-10s %-10s %-15s %-12s %-12s\n",
               "PID", "Name", "CPU", "IO", "Status",
               "Turnaround", "Waiting");
    }
    else{
        printf("%-8s %-15s %-10s %-10s %-12s %-12s\n",
               "PID", "Name", "CPU", "IO",
               "Turnaround", "Waiting");
    }

    // Display in original input order
    for(int i = 0; i < total_processes; i++){
        PCB *process = get(hashmap, process_order[i]);
        if(process == NULL){
            continue;
        }
        if(total_events > 0){
            if(process->is_killed){
                char status[40];
                sprintf(status, "KILLED at %d",
                        process->completion_time);
                printf("%-8d %-15s %-10d %-10d %-15s %-12s %-12s\n",
                       process->p_id,
                       process->name,
                       process->cpu_burst,
                       process->io_duration,
                       status,
                       "-",
                       "-");
            }
            else{
                printf("%-8d %-15s %-10d %-10d %-15s %-12d %-12d\n",
                       process->p_id,
                       process->name,
                       process->cpu_burst,
                       process->io_duration,
                       "OK",
                       process->turnaround_time,
                       process->waiting_time);
            }
        }
        else{
            printf("%-8d %-15s %-10d %-10d %-12d %-12d\n",
                   process->p_id,
                   process->name,
                   process->cpu_burst,
                   process->io_duration,
                   process->turnaround_time,
                   process->waiting_time);
        }
    }
}


// MEMORY CLEANUP
void freeAll(PCB *hashmap[]){
    for(int i = 0; i < SIZE; i++){
        PCB *temp = hashmap[i];
        while(temp != NULL){
            PCB *del = temp;
            temp = temp->next;
            free(del->name);
            free(del);
        }
        hashmap[i] = NULL;
    }
    qnode *temp;
    while(r_front != NULL){
        temp = r_front;
        r_front = r_front->next;
        free(temp);
    }
    while(w_front != NULL){
        temp = w_front;
        w_front = w_front->next;
        free(temp);
    }
    while(t_front != NULL){
        temp = t_front;
        t_front = t_front->next;
        free(temp);
    }
    free(events);
    free(process_order);
}


// MAIN

int main(){
    initial(hashmap);

    char line[100];
    char name[50];
    char io_start_str[10];
    char io_duration_str[10];

    int pid, burst, io_start, io_duration;
    while(fgets(line, sizeof(line), stdin)){
        if(line[0] == '\n' || line[0] == '\r'){
            break;
        }
        char command[50];
        if(sscanf(line, "%49s", command) != 1){
            continue;
        }
        for(int i = 0; command[i] != '\0'; i++){
            command[i] = toupper((unsigned char)command[i]);
        }
        // KILL EVENT
        if(strcmp(command, "KILL") == 0){
            int kill_pid, kill_time;
            if(sscanf(line, "%*s %d %d",&kill_pid, &kill_time) != 2){
                continue;
            }
            KillEvent *newEvents = realloc(
                events,
                (total_events + 1) * sizeof(KillEvent)
            );
            if(newEvents == NULL){
                freeAll(hashmap);
                return 1;
            }
            events = newEvents;
            events[total_events].pid = kill_pid;
            events[total_events].time = kill_time;
            total_events++;
        }
        // PROCESS INPUT
        else{
            if(sscanf(line, "%49s %d %d %9s %9s",name, &pid, &burst,io_start_str, io_duration_str) != 5){
                continue;
            }
            io_start = strcmp(io_start_str, "-") == 0? -1 : atoi(io_start_str);
            io_duration = strcmp(io_duration_str, "-") == 0? 0 : atoi(io_duration_str);
            int *newOrder = realloc(
                process_order,
                (total_processes + 1) * sizeof(int)
            );
            if(newOrder == NULL){
                freeAll(hashmap);
                return 1;
            }
            process_order = newOrder;
            put(hashmap, pid, name, burst, burst,io_start, io_duration, io_duration,0, 0, 0, 0);
            process_order[total_processes] = pid;
            enqueue(&r_front, &r_rear, pid);
            total_processes++;
        }
    }
    if(total_processes > 0){
        simulate(hashmap);
        displayTerminatedProcesses(hashmap);
    }
    freeAll(hashmap);
    
    return 0;
}