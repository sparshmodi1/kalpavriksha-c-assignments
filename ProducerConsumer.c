#include<stdio.h>
#include<stdlib.h>
#include<pthread.h>

typedef struct{
    int start;
    int end;
}producerArg;

int *buffer;
int *arr;
int capacity;
int front=0,rear=0,count=0;

int N,P,C;

int producers_remaining;

long long total_sum=0;
int total_consumed=0;

pthread_mutex_t mutex;
pthread_cond_t not_full;
pthread_cond_t not_empty;

void initializeBuffer(int size){
    capacity=size;
    buffer=malloc(capacity*sizeof(int));

    pthread_mutex_init(&mutex,NULL);
    pthread_cond_init(&not_full,NULL);
    pthread_cond_init(&not_empty,NULL);
}

void insert(int value){
    pthread_mutex_lock(&mutex);

    while(count==capacity){
        pthread_cond_wait(&not_full,&mutex);
    }

    buffer[rear]=value;
    rear=(rear+1)%capacity;
    count++;

    pthread_cond_signal(&not_empty);

    pthread_mutex_unlock(&mutex);
}

int removeItem(int *value){
    pthread_mutex_lock(&mutex);

    while(count==0 && producers_remaining>0){
        pthread_cond_wait(&not_empty,&mutex);
    }

    if(count==0 && producers_remaining==0){
        pthread_mutex_unlock(&mutex);
        return 0;
    }

    *value=buffer[front];
    front=(front+1)%capacity;
    count--;

    pthread_cond_signal(&not_full);

    pthread_mutex_unlock(&mutex);

    return 1;
}

void *produce(void *arg){
    producerArg *data=(producerArg*)arg;

    for(int i=data->start;i<data->end;i++){
        insert(arr[i]);
    }

    pthread_mutex_lock(&mutex);

    producers_remaining--;

    pthread_cond_broadcast(&not_empty);

    pthread_mutex_unlock(&mutex);

    return NULL;
}

void *consume(void *arg){
    int value;

    while(removeItem(&value)){
        pthread_mutex_lock(&mutex);

        total_consumed++;
        total_sum+=value;

        pthread_mutex_unlock(&mutex);
    }

    return NULL;
}

void destroyBuffer(){
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&not_full);
    pthread_cond_destroy(&not_empty);

    free(buffer);
    free(arr);
}

int main(){
    scanf("%d%d%d%d",&N,&P,&C,&capacity);

    if(N<1 || N>100000 || P<1 || P>10 || C<1 || C>10 || capacity<1 || capacity>1000){
        printf("Invalid input\n");
        return 1;
    }

    arr=malloc(N*sizeof(int));

    if(arr==NULL){
        printf("Memory allocation failed\n");
        return 1;
    }

    for(int i=0;i<N;i++){
        scanf("%d",&arr[i]);

        if(arr[i]<=0){
            printf("Invalid input\n");
            free(arr);
            return 1;
        }
    }

    initializeBuffer(capacity);

    if(buffer==NULL){
        free(arr);
        return 1;
    }

    pthread_t producers[P],consumers[C];
    producerArg args[P];

    producers_remaining=P;

    for(int i=0;i<C;i++){
        pthread_create(&consumers[i],NULL,consume,NULL);
    }

    for(int i=0;i<P;i++){
        args[i].start=(i*N)/P;
        args[i].end=((i+1)*N)/P;

        pthread_create(&producers[i],NULL,produce,&args[i]);
    }

    for(int i=0;i<P;i++){
        pthread_join(producers[i],NULL);
    }

    for(int i=0;i<C;i++){
        pthread_join(consumers[i],NULL);
    }

    printf("Total elements consumed: %d\n",total_consumed);
    printf("Sum of elements: %lld\n",total_sum);

    destroyBuffer();

    return 0;
}