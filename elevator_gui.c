#include "raylib.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <math.h>
#include <time.h>
#define ELEVATOR_AMOUNT 2
#define FLOORS 32
#define RESIDENT_AMOUNT 6

pthread_mutex_t elevator_mutex[ELEVATOR_AMOUNT];
pthread_mutex_t call_mutex;
pthread_mutex_t finish_mutex;
float awt = 0.0f;
int finish = 0;
int tactic = 0;
int total_rounds = 0;
int playagain[ELEVATOR_AMOUNT];
enum elevator_status
{
    DOOR_OPEN,
    DOOR_CLOSED,
    MOVING,
    BROKEN
};

enum resident_status
{
    SLEEPING,
    WAITING,
    RIDING
};

char* elevator_status_print[4] = {"Elevator is open","Elevator is closed","Elevator is moving","Elevator is (heart)broken"};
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

void getoff(int elevator_index, int resident_index)
{
    elevator_list[elevator_index].status = 0;
    resident_list[resident_index].status = 0;
    elevator_list[elevator_index].current_load--;
    sleep(2);
    printf("I got off person:%d elevator:%d load:%d\n", resident_index, elevator_index,elevator_list[elevator_index].current_load);
}
int queue(int elevator, int dest)
{
    for (int i = 0; i < 4; i++)
    {
        if (elevator_list[elevator].path[i] == -1)
        {
            elevator_list[elevator].path[i] = dest;
            return i;
        }
    }
    return -1;
}
int call_elevator(int current_floor)
{
    int shortest = FLOORS;
    int f = -1;
label:
    for (int i = 0; i < ELEVATOR_AMOUNT; i++)
    {
        if (shortest > abs(current_floor - elevator_list[i].current_floor) && elevator_list[i].current_load < 4)
        {
            shortest = abs(current_floor - elevator_list[i].current_floor);
            f = i;
        }
    }
    if (f == -1)
    {
        sleep(1);
        goto label;
    }
    pthread_mutex_lock(&elevator_mutex[f]);
    queue(f, current_floor);
    elevator_list[f].current_load++;
    pthread_mutex_unlock(&elevator_mutex[f]);
    return f;
}

void dequeue(int elevator, int dest)
{
    for (int i = 0; i < 4; i++)
    {
        if (elevator_list[elevator].path[i] == dest)
        {
            elevator_list[elevator].path[i] = -1;
        }
    }
}
void go_to_dest(int elevator, int dest)
{
    printf("Elevator %d going to destination %d from %d\n", elevator, dest, elevator_list[elevator].current_floor);
    while (elevator_list[elevator].current_floor != dest)
    {
        if (elevator_list[elevator].current_floor > dest)
        {
            elevator_list[elevator].current_floor--;
        }
        else
        {
            elevator_list[elevator].current_floor++;
        }
        if (elevator_list[elevator].current_floor%4==0)
        {
            sleep(1);
        }
    }
    if (elevator_list[elevator].current_floor == dest)
    {
        elevator_list[elevator].status = 0;
        pthread_mutex_lock(&call_mutex);
        total_rounds++;
        pthread_mutex_unlock(&call_mutex);
        sleep(5);
    }
}
void *switch_on(void *i)
{
    int index = *(int *)i;
    elevator_list[index].current_load = 0;
    elevator_list[index].current_floor = (tactic > 1 ? (FLOORS / ELEVATOR_AMOUNT * index) : 0);
    elevator_list[index].status = 0;
    for (int i = 0; i < 4; i++)
    {
        elevator_list[index].path[i] = -1;
    }
    printf("Elevator %d is ready\n", index);
    while (1)
    {
        int a = 0;
        for (int i = 0; i < 4; i++)
        {
            if (elevator_list[index].path[i] == -1)
            {
                a++;
            }
        }
        elevator_list[index].status = ((rand() % 464 < 454) ? elevator_list[index].status : 3);
        switch (elevator_list[index].status)
        {
        case 0:
            if (a == 4)
            {
                elevator_list[index].status = 0;
                elevator_list[index].current_load = 0;
                if (elevator_list[index].current_floor != (tactic > 1 ? (FLOORS / ELEVATOR_AMOUNT * index) : 0))
                {
                    go_to_dest(index, (tactic > 1 ? (FLOORS / ELEVATOR_AMOUNT * index) : 0));
                }
                sleep(1);
            }
            else
            {
                sleep(1);
                elevator_list[index].status = 1;
            }

            break;
        case 1:
            for (int i = 0; i < 4; i++)
            {
                if (elevator_list[index].current_floor == elevator_list[index].path[i] || a == 4)
                {
                    elevator_list[index].status = 0;
                    break;
                }
                else
                {
                    elevator_list[index].status = 2;
                }
            }

            break;
        case 2:
            int shortest = 100;
            for (int i = 0; i < 4; i++)
            {
                if (abs(elevator_list[index].current_floor - elevator_list[index].path[i]) < shortest && elevator_list[index].path[i] != -1)
                    shortest = elevator_list[index].path[i];
            }
            if (shortest == 100)
            {
                elevator_list[index].status = 0;
                break;
            }
            go_to_dest(index, shortest);
            break;
        case 3:
            printf("Caution! a virus has been detected!\n");
            pthread_mutex_lock(&elevator_mutex[index]);
            printf("Currently fixing the elevator %d\n", index);
            sleep(10);
            pthread_mutex_unlock(&elevator_mutex[index]);
            printf("Elevator %d has been fixed\n", index);
            playagain[index] = 1;
            elevator_list[index].status = 1;
            break;
        default:
            break;
        }
    }
}
void *wakey_wakey(void *i)
{
    int index = *(int *)i;
    srand((unsigned int)time(NULL) ^ (unsigned int)index);
    pthread_mutex_lock(&finish_mutex);
    resident_list[index].current_floor = rand() % FLOORS;
    resident_list[index].status = 0;
    int i_am_feeling_lucky = rand() % 64;
    pthread_mutex_unlock(&finish_mutex);
    // choose a floor to go
    while (i_am_feeling_lucky > FLOORS - 1 || i_am_feeling_lucky == resident_list[index].current_floor)
    {
        sleep(5);
        i_am_feeling_lucky = rand() % 64;
    }
    // call the elevator
    resident_list[index].destination_floor = i_am_feeling_lucky;
    resident_list[index].status = 1;
    int data;
    time_t now = time(NULL);
    pthread_mutex_lock(&call_mutex);
    data = (call_elevator(resident_list[index].current_floor));
    pthread_mutex_unlock(&call_mutex);
    printf("I am waiting person:%d current floor:%d dest:%d elevator:%d\n", index, resident_list[index].current_floor, i_am_feeling_lucky, data);
    // wait for elevator
    while (elevator_list[data].current_floor != resident_list[index].current_floor || elevator_list[data].status != 0 || elevator_list[data].current_load == 4)
    {
        resident_list[index].status = 1;
        sleep(2);
    }
    time_t now2 = time(NULL);
    pthread_mutex_lock(&call_mutex);
    awt += ((float)(now2 - now));
    pthread_mutex_unlock(&call_mutex);
    // get in
    pthread_mutex_lock(&elevator_mutex[data]);
    dequeue(data, resident_list[index].current_floor);
    queue(data, i_am_feeling_lucky);
    printf("I am inside the elevator person:%d elevator:%d\n", index, data);
    pthread_mutex_unlock(&elevator_mutex[data]);
    // waiting for out floor
    while (elevator_list[data].current_floor != i_am_feeling_lucky || elevator_list[data].status != 0)
        ;
    {
        resident_list[index].status = 2;
        sleep(2);
    }
    // getting off
    pthread_mutex_lock(&elevator_mutex[data]);
    getoff(data, index);
    dequeue(data, i_am_feeling_lucky);
    resident_list[index].current_floor = i_am_feeling_lucky;
    pthread_mutex_unlock(&elevator_mutex[data]);
    // finish
    pthread_mutex_lock(&finish_mutex);
    finish++;
    if (finish == RESIDENT_AMOUNT)
    {
        printf("Average wait time is %lf\n", awt / (float)finish);
    }
    pthread_mutex_unlock(&finish_mutex);
    pthread_exit(0);
}
int main(void)
{
    const int screenWidth = 900;
    const int screenHeight = 450;
    int close = 1;

    InitWindow(screenWidth, screenHeight, "Elevator simulation");

    InitAudioDevice();
    Sound error_sound = LoadSound("avast-4-8-caution-a-virus-has-been-detected.ogg");
    SetSoundVolume(error_sound,1.5f);
    int selected = -1;
    int start_work = -1;
    for (int i = 0; i < ELEVATOR_AMOUNT; i++)
    {
        playagain[i] = 1;
    }
    
    SetTargetFPS(60);
    pthread_t elevators[ELEVATOR_AMOUNT];
    pthread_t residents[RESIDENT_AMOUNT];

    int elv[ELEVATOR_AMOUNT];
    int res[RESIDENT_AMOUNT];
    void *switch_on(void *i);
    void *wakey_wakey(void *i);
    pthread_mutex_init(&call_mutex, NULL);
    pthread_mutex_init(&finish_mutex, NULL);
    for (int i = 0; i < ELEVATOR_AMOUNT; i++)
    {
        pthread_mutex_init((elevator_mutex + i), NULL);
    }
    
    while (close>0)
    {
        Vector2 mouseposition = GetMousePosition();
        Rectangle a = {60,120,250,100};
        Rectangle a1 = {screenWidth/2+60,120,250,100};
        Color hover = {128, 150, 197, 80};
        int is_hovered = -1;
        if (finish==RESIDENT_AMOUNT)
        {
            FILE *fptr;
            fptr = fopen("data.txt", "a");
            fprintf(fptr, "Tactic: %s Awt: %f\n",tactic>1?"Uniform distribution":"Set all to 0",awt / (float)finish);
            fclose(fptr); 
            sleep(5);
            close = -1;
        }
        
        
        if (selected==-1 && start_work==-1)
        {
            if (CheckCollisionPointRec(mouseposition, a))
            {
                is_hovered = 0;
                SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
            }
            
            if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouseposition, a)) 
            {
                tactic = 1;
                selected = 1;
                start_work = 1;
            }     
            if (CheckCollisionPointRec(mouseposition, a1))
            {
                is_hovered = 1;
                SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
            }  
            if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouseposition, a1))
            {
                tactic = 2;
                selected = 1;
                start_work = 1;
            }
        }
        if (start_work ==1 && selected == 1)
        {        
            for (int i = 0; i < ELEVATOR_AMOUNT; i++)
            {
                elv[i] = i;
                pthread_create(elevators + i, NULL, switch_on, &elv[i]);
            }
            for (int i = 0; i < RESIDENT_AMOUNT; i++)
            {
                res[i] = i;
                pthread_create(residents + i, NULL, wakey_wakey, &res[i]);
            }
            start_work = -1;
        }
        if (selected == 1)
        {
            for (int i = 0; i < ELEVATOR_AMOUNT; i++)
            {
                if (elevator_list[i].status == 3 && playagain[i] == 1)
                {
                    PlaySound(error_sound);
                    playagain[i] = -1;
                }
            }
        }
        
        BeginDrawing();
            ClearBackground(RAYWHITE);

            DrawText("Elevator simulation", 20, 20, 20, MAROON);
            if(is_hovered<0){

        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
        }
            if (selected==-1)
            {
                DrawText("Please select a tactic", 20, 80, 20, MAROON);    
                for (int i = 0; i < 2; i++)
                {
                    DrawRectangle(screenWidth/2*i+60,120,250,100,is_hovered == i ? hover:WHITE);
                    DrawRectangleLines(screenWidth/2*i+60,120,250,100,BLACK);
                    DrawText((i<=0 ? "Start all from 0":"Distribute uniformly"),screenWidth/2*i+80,155,20,MAROON);
                }
                DrawText("Elevators will move to the floor that is neartest to their current floor",20,380,20,MAROON);
            }else
            {
                DrawText(TextFormat("AWT: %02.02f",finish>0 ? awt/(float)finish:0.0f),300,20,20,MAROON);
                DrawText(TextFormat("Total rounds: %01i",total_rounds),450,20,20,MAROON);
                
                DrawText("Current floor: ", 20, 130, 20, MAROON);

                DrawText("Elevator load: ", 20, 160, 20, MAROON);

                DrawText("Elevator status: ", 20, 360, 20, MAROON);
                for (int i = 0; i < ELEVATOR_AMOUNT; i++)
                {
                    DrawRectangleLines(screenWidth/3*i+280, 100, 120, 240, BLACK);
                    DrawText(TextFormat("%01i", elevator_list[i].current_floor), screenWidth/3*i+310, 130, 20, MAROON);
                    DrawText(TextFormat("%01i", elevator_list[i].current_load), screenWidth/3*i+310, 160, 20, MAROON);
                    DrawText(elevator_status_print[elevator_list[i].status], screenWidth/3*(i+1)-50, 360, 20, MAROON);
                }
            }
        EndDrawing();
    }
        for (int i = 0; i < RESIDENT_AMOUNT; i++)
    {
        pthread_join(*(residents + i), NULL);
    }
    UnloadSound(error_sound);
    CloseAudioDevice();
    CloseWindow();

    return 0;
}
