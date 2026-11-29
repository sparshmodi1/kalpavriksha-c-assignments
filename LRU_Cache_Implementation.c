#include<stdio.h>
#include<stdlib.h>
#include<string.h>

#define TABLE 2003

typedef struct hashnode{
    int key;
    char *data;
    struct hashnode *prev;
    struct hashnode *next;
    struct hashnode *hnext;
}hashnode;

typedef struct Cache{
    int cap,size;
    hashnode *head,*tail;
    hashnode *hashmap[TABLE];
}Cache;

Cache *createCache(int capacity){
    Cache *cache=calloc(1,sizeof(Cache));
    cache->cap=capacity;
    return cache;
}

int hashFunction(int key){
    return (unsigned)key%TABLE;
}

hashnode *find(Cache *cache,int key){
    int index=hashFunction(key);
    hashnode *temp=cache->hashmap[index];

    while(temp!=NULL){
        if(temp->key==key){
            return temp;
        }
        temp=temp->hnext;
    }

    return NULL;
}

void insert(Cache *cache,hashnode *newNode){
    int index=hashFunction(newNode->key);
    newNode->hnext=cache->hashmap[index];
    cache->hashmap[index]=newNode;
}

void remove(Cache *cache,hashnode *del){
    int index=hashFunction(del->key);

    hashnode *temp=cache->hashmap[index];
    hashnode *prev=NULL;
    while(temp!=NULL){
        if(temp==del){
            if(prev==NULL){
                cache->hashmap[index]=temp->hnext;
            }
            else{
                prev->hnext=temp->hnext;
            }
            return;
        }
        prev=temp;
        temp=temp->hnext;
    }
}

void detach(Cache *cache,hashnode *temp){
    if(temp->prev!=NULL){
        temp->prev->next=temp->next;
    }
    else{
        cache->head=temp->next;
    }
    if(temp->next!=NULL){
        temp->next->prev=temp->prev;
    }
    else{
        cache->tail=temp->prev;
    }
    temp->prev=NULL;
    temp->next=NULL;
}

void pushFront(Cache *cache,hashnode *newNode){
    newNode->prev=NULL;
    newNode->next=cache->head;
    if(cache->head!=NULL){
        cache->head->prev=newNode;
    }
    cache->head=newNode;
    if(cache->tail==NULL){
        cache->tail=newNode;
    }
}

char *get(Cache *cache,int key){
    hashnode *temp=find(cache,key);
    if(temp==NULL){
        return NULL;
    }

    detach(cache,temp);
    pushFront(cache,temp);

    return temp->data;
}

void put(Cache *cache,int key,const char *value){
    hashnode *temp=find(cache,key);
    if(temp!=NULL){
        free(temp->data);
        temp->data=strdup(value);
        detach(cache,temp);
        pushFront(cache,temp);
        return;
    }
    if(cache->size==cache->cap){
        hashnode *del=cache->tail;
        detach(cache,del);
        remove(cache,del);
        free(del->data);
        free(del);

        cache->size--;
    }
    hashnode *newNode=calloc(1,sizeof(hashnode));
    newNode->key=key;
    newNode->data=strdup(value);

    pushFront(cache,newNode);
    insert(cache,newNode);

    cache->size++;
}

void freeCache(Cache *cache){
    hashnode *temp=cache->head;
    while(temp!=NULL){
        hashnode *del=temp;
        temp=temp->next;
        free(del->data);
        free(del);
    }
    free(cache);
}

int main(){
    Cache *cache=NULL;
    char cmd[32],buf[1024];
    int key,size;
    while(scanf("%31s",cmd)==1){
        if(strcmp(cmd,"createCache")==0){
            scanf("%d",&size);
            if(cache!=NULL){
                freeCache(cache);
            }
            cache=createCache(size);
        }
        else if(strcmp(cmd,"put")==0){
            scanf("%d %1023s",&key,buf);
            put(cache,key,buf);
        }
        else if(strcmp(cmd,"get")==0){
            scanf("%d", &key);
            char *res=get(cache,key);
            printf("%s\n", res!=NULL?res:"NULL");
        }
        else if(strcmp(cmd, "exit")==0){
            break;
        }
    }
    if(cache!=NULL){
        freeCache(cache);
    }
    return 0;
}