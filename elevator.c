#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <math.h>
#define ELEVATOR_AMOUNT 2
#define FLOORS 32
#define RESIDENT_AMOUNT 2

pthread_mutex_t elevator_mutex[ELEVATOR_AMOUNT];
pthread_mutex_t call_mutex;

enum elevator_status{
DOOR_OPEN,
DOOR_CLOSED,
MOVING,
BROKEN
};

enum resident_status{
SLEEPING,
WAITING,
RIDING
};

struct Resident
{
int current_floor; 
int destination_floor;
enum resident_status status;
int priority;
};


struct Elevator
{
    int current_load;
    int current_floor;
    int path[4];
    enum elevator_status status;
};

struct Elevator elevator_list[ELEVATOR_AMOUNT];
struct Resident resident_list[RESIDENT_AMOUNT];

void getoff(int elevator_index,int resident_index){
    elevator_list[elevator_index].status = 0;
    resident_list[resident_index].status = 0;
    elevator_list[elevator_index].current_load--;
    printf("I got off person:%d elevator:%d\n",resident_index,elevator_index);
}
int queue(int elevator,int dest){
    for (int i = 0; i < 4; i++)
    {
        if (elevator_list[elevator].path[i]==-1)
        {
            elevator_list[elevator].path[i]=dest;
            return i;
        }
    }
    return -1;
}
int call_elevator(int current_floor){
    int shortest = FLOORS;
    int f = -1;
    label:
        for (int i = 0; i < ELEVATOR_AMOUNT; i++)
        {
            if (shortest>abs(current_floor-elevator_list[i].current_floor)&&elevator_list[i].current_load<5)
            {
                shortest = abs(current_floor-elevator_list[i].current_floor);
                f = i;
            }   
        }
    if (f==-1)
    {
        sleep(2);
        goto label;
    }
    pthread_mutex_lock(&elevator_mutex[f]);
    queue(f,current_floor);
    elevator_list[f].current_load++;
    pthread_mutex_unlock(&elevator_mutex[f]);
    return f;
}

void dequeue(int elevator,int dest){
    for (int i = 0; i < 4; i++)
    {
        if (elevator_list[elevator].path[i]==dest)
        {
            elevator_list[elevator].path[i]=-1;
        }
    }
}
void go_to_dest(int elevator,int dest){
    printf("Elevator %d going to destination %d from %d\n",elevator,dest,elevator_list[elevator].current_floor);
    while (elevator_list[elevator].current_floor!=dest)
    { 
        if (elevator_list[elevator].current_floor>dest)
        {
            elevator_list[elevator].current_floor--;
        }else{
            elevator_list[elevator].current_floor++;
        }
    }
    if (elevator_list[elevator].current_floor==dest)
    {
        elevator_list[elevator].status = 0;
        sleep(5);
    }
    
}
int main(){
    pthread_t elevators[ELEVATOR_AMOUNT];
    pthread_t residents[RESIDENT_AMOUNT];
    
    int elv[ELEVATOR_AMOUNT];
    int res[RESIDENT_AMOUNT];
    void* switch_on(void* i);
    void* wakey_wakey(void* i);
    pthread_mutex_init(&call_mutex,NULL);
    for (int i = 0; i < ELEVATOR_AMOUNT; i++)
    {
        pthread_mutex_init((elevator_mutex+i),NULL);
    }
    for (int i = 0; i < ELEVATOR_AMOUNT; i++)
    {
        elv[i] = i;
        pthread_create(elevators+i,NULL,switch_on,&elv[i]);
    }
    for (int i = 0; i < RESIDENT_AMOUNT; i++)
    {
        res[i] = i;
        pthread_create(residents+i,NULL,wakey_wakey,&res[i]);
    }
    for (int i = 0; i < RESIDENT_AMOUNT; i++)
    {
        pthread_join(*(residents+i),NULL);
    }
    pthread_exit(0);
}
void* switch_on(void* i){
    int index = *(int*)i;
    elevator_list[index].current_load = 0;
    elevator_list[index].current_floor = FLOORS/ELEVATOR_AMOUNT * index;
    elevator_list[index].status = 0;
    for (int i = 0; i < 4; i++)
    {
        elevator_list[index].path[i] = -1;
    }
    printf("Elevator %d is ready\n",index);
    while (1)
    {
        int a = 0;
        for (int i = 0; i < 4; i++)
        {
            printf("%d ",elevator_list[index].path[i]);
            if (elevator_list[index].path[i]==-1)
            {
                a++;
            }
        }
        printf("Elevator %d current floor: %d\n",index,elevator_list[index].current_floor);
        elevator_list[index].status = ((rand() % 464 < 460) ? elevator_list[index].status : 3);
        switch (elevator_list[index].status)
        {
        case 0:
            if (a==4)
            {
                elevator_list[index].status = 0;
                if (elevator_list[index].current_floor!=FLOORS/ELEVATOR_AMOUNT * index)
                {
                    go_to_dest(index,FLOORS/ELEVATOR_AMOUNT * index);
                }
                sleep(1);
            }else{
                sleep(1);
                elevator_list[index].status = 1;
            }
            
            break;
        case 1:
            for (int i = 0; i < 4; i++)
            {
                if (elevator_list[index].current_floor==elevator_list[index].path[i]||a==4)
                {
                    elevator_list[index].status = 0;
                    break;
                }else{
                    elevator_list[index].status = 2;
                }
            }
            
            break;
        case 2:
            int shortest = 100;
            for (int i = 0;i<4;i++){
                if (abs(elevator_list[index].current_floor-elevator_list[index].path[i])<shortest&&elevator_list[index].path[i]!=-1&&shortest!=elevator_list[index].current_floor)
                shortest = elevator_list[index].path[i];
            }
            if (shortest==100)
            {
                elevator_list[index].status = 0;
                break;
            }
            go_to_dest(index,shortest);
            break;
        case 3:
            printf("Caution! a virus has been detected!\n");
            pthread_mutex_lock(&elevator_mutex[index]);
            printf("Currently fixing the elevator\n");
            sleep(15);
            pthread_mutex_unlock(&elevator_mutex[index]);
            printf("Elevator has been fixed\n");
            elevator_list[index].status = 1;
            break;
        default:
            break;
        }
    }
}
void* wakey_wakey(void* i){
    int index = *(int*)i;
    resident_list[index].current_floor = rand()%FLOORS;
    resident_list[index].status = 0;
    int i_am_feeling_lucky = rand() % 64;
    // choose a floor to go
    while (i_am_feeling_lucky>FLOORS-1||i_am_feeling_lucky==resident_list[index].current_floor)
    {
        sleep(5);
        i_am_feeling_lucky = rand() % 64;
    }
    // call the elevator
    resident_list[index].destination_floor = i_am_feeling_lucky;
    resident_list[index].status = 1;
    int data;
    pthread_mutex_lock(&call_mutex);
    data = (call_elevator(resident_list[index].current_floor));
    pthread_mutex_unlock(&call_mutex);
    printf("I am waiting person:%d current floor:%d dest:%d elevator:%d\n",index,resident_list[index].current_floor,i_am_feeling_lucky,data);
    // wait for elevator
    while (elevator_list[data].current_floor!=resident_list[index].current_floor||elevator_list[data].status!=0||elevator_list[data].current_load==4) 
    {
        resident_list[index].status = 1;
    }
    // get in
    pthread_mutex_lock(&elevator_mutex[data]);
    dequeue(data,resident_list[index].current_floor);
    queue(data,i_am_feeling_lucky);
    printf("I am inside the elevator person:%d elevator:%d\n",index,data);
    pthread_mutex_unlock(&elevator_mutex[data]);
    // waiting for out floor
    while (elevator_list[data].current_floor!=i_am_feeling_lucky||elevator_list[data].status!=0);
    {
        resident_list[index].status = 2;
    }
    // getting off
    pthread_mutex_lock(&elevator_mutex[data]);
    getoff(data,index);
    dequeue(data,i_am_feeling_lucky);
    resident_list[index].current_floor = i_am_feeling_lucky;
    pthread_mutex_unlock(&elevator_mutex[data]);
    // finish
    pthread_exit(0);
}
