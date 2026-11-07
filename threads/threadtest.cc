// threadtest.cc 
//	Simple test case for the threads assignment.
//
//	Create two threads, and have them context switch
//	back and forth between themselves by calling Thread::Yield, 
//	to illustratethe inner workings of the thread system.
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation 
// of liability and disclaimer of warranty provisions.

#include "copyright.h"
#include "system.h"
#include "synch.h"

// testnum is set in main.cc
int testnum = 1;
int SharedVariable = 0;

#ifdef HW1_SEMAPHORES
Semaphore *sharedLock;
Semaphore *barrierLock;
Semaphore *barrierSem;

int threadsArrived = 0;
int totalThreads = 0;
#endif

//----------------------------------------------------------------------
// SimpleThread
// 	Loop 5 times, yielding the CPU to another ready thread 
//	each iteration.
//
//	"which" is simply a number identifying the thread, for debugging
//	purposes.
//----------------------------------------------------------------------

void
SimpleThread(int which)
{
   int num, val;

    for (num = 0; num < 5; num++) {

#ifdef HW1_SEMAPHORES
        sharedLock->P();
#endif

        val = SharedVariable;

        printf("*** thread %d sees value %d\n", which, val);

          currentThread->Yield();
        SharedVariable = val + 1;

#ifdef HW1_SEMAPHORES
        sharedLock->V();
#endif

        currentThread->Yield();
    }

#ifdef HW1_SEMAPHORES
    // Barrier: wait until every thread has completed the loop.
    barrierLock->P();
    threadsArrived++;

    if (threadsArrived == totalThreads) {
        for (int i = 0; i < totalThreads; i++) {
            barrierSem->V();
        }
    }

    barrierLock->V();
    barrierSem->P();

    sharedLock->P();
#endif

    val = SharedVariable;
    printf("Thread %d sees final value %d\n", which, val);

#ifdef HW1_SEMAPHORES
    sharedLock->V();
#endif
    
}


//----------------------------------------------------------------------
// ThreadTest1
// 	Set up a ping-pong between two threads, by forking a thread 
//	to call SimpleThread, and then calling SimpleThread ourselves.
//----------------------------------------------------------------------

void
ThreadTest1()
{
    DEBUG('t', "Entering ThreadTest1");

    Thread *t = new Thread("forked thread");

    t->Fork(SimpleThread, 1);
    SimpleThread(0);
}


#ifdef HW1_ELEVATOR

#define MAX_ELEVATOR_PEOPLE 100
#define ELEVATOR_CAPACITY 5

struct Person {
    int id;
    int atFloor;
    int toFloor;
    int state;              // 0 = waiting, 1 = inside, 2 = finished
    Condition *condition;
};

struct ElevatorInfo {
    int numFloors;
    int currentFloor;
    int direction;
    int peopleInside;
};

Lock *elevatorLock;
Condition *elevatorCondition;
ElevatorInfo elevator;

Person *people[MAX_ELEVATOR_PEOPLE];
int numberOfPeople = 0;
int nextPersonId = 1;

bool
WaitingPeople()
{
    for (int i = 0; i < numberOfPeople; i++) {
        if (people[i]->state == 0)
            return true;
    }
    return false;
}

bool
PeopleInside()
{
    for (int i = 0; i < numberOfPeople; i++) {
        if (people[i]->state == 1)
            return true;
    }
    return false;
}

void
PersonThread(int id)
{
    elevatorLock->Acquire();

    Person *person = 0;

    for (int i = 0; i < numberOfPeople; i++) {
        if (people[i]->id == id) {
            person = people[i];
            break;
        }
    }

    person->state = 0;
    printf("Person %d wants to go to floor %d from floor %d.\n",
           person->id, person->toFloor, person->atFloor);

    elevatorCondition->Signal(elevatorLock);
    while (person->state == 0)
        person->condition->Wait(elevatorLock);

    printf("Person %d got into the elevator.\n", person->id);

    while (person->state == 1)
        person->condition->Wait(elevatorLock);

    printf("Person %d got out of the elevator.\n", person->id);

    elevatorLock->Release();
}

void
ElevatorThread(int)
{
    while (true) {
        elevatorLock->Acquire();

        while (!WaitingPeople() && !PeopleInside())
            elevatorCondition->Wait(elevatorLock);

        // Let passengers leave.
        for (int i = 0; i < numberOfPeople; i++) {
            Person *person = people[i];

            if (person->state == 1 &&
                person->toFloor == elevator.currentFloor) {

                person->state = 2;
                elevator.peopleInside--;
                person->condition->Signal(elevatorLock);
            }
        }

        // Let waiting passengers enter.
        for (int i = 0; i < numberOfPeople &&
                        elevator.peopleInside < ELEVATOR_CAPACITY; i++) {
            Person *person = people[i];

            if (person->state == 0 &&
                person->atFloor == elevator.currentFloor) {

                person->state = 1;
                elevator.peopleInside++;
                person->condition->Signal(elevatorLock);
            }
        }

        if (!WaitingPeople() && !PeopleInside()) {
            elevatorLock->Release();
            continue;
        }

        if (elevator.currentFloor == elevator.numFloors)
            elevator.direction = -1;
        else if (elevator.currentFloor == 1)
            elevator.direction = 1;

        int nextFloor = elevator.currentFloor + elevator.direction;

        elevatorLock->Release();

        currentThread->Yield();

        // Travel time: 50 ticks per floor.
        for (int i = 0; i < 50; i++)
            ;

        elevatorLock->Acquire();

        elevator.currentFloor = nextFloor;

        printf("Elevator arrives on floor %d.\n",
               elevator.currentFloor);

        elevatorCondition->Broadcast(elevatorLock);
        elevatorLock->Release();
    }
}

void
Elevator(int numFloors)
{
    elevatorLock = new Lock("elevator lock");
    elevatorCondition = new Condition("elevator condition");

    elevator.numFloors = numFloors;
    elevator.currentFloor = 1;
    elevator.direction = 1;
    elevator.peopleInside = 0;

    Thread *thread = new Thread("elevator");
    thread->Fork(ElevatorThread, 0);
}

void
ArrivingGoingFromTo(int atFloor, int toFloor)
{
    Person *person = new Person;

    elevatorLock->Acquire();

    person->id = nextPersonId++;
    person->atFloor = atFloor;
    person->toFloor = toFloor;
    person->state = -1;
    person->condition = new Condition("person condition");

    people[numberOfPeople++] = person;

    Thread *thread = new Thread("person");
    thread->Fork(PersonThread, person->id);

    elevatorLock->Release();
}
#endif


//----------------------------------------------------------------------
// ThreadTest
// 	Invoke a test routine.
//----------------------------------------------------------------------

void
ThreadTest(int n){
 DEBUG('t', "Entering ThreadTest");
 if (n <= 0)
  return;

#ifdef HW1_SEMAPHORES
    totalThreads = n;

    sharedLock = new Semaphore("shared lock", 1);
    barrierLock = new Semaphore("barrier lock", 1);
    barrierSem = new Semaphore("barrier semaphore", 0);
#endif

    for (int i = 0; i < n - 1; i++) {
        Thread *newThread = new Thread("SimpleThread");
        newThread->Fork(SimpleThread, i + 1);
    }

    // The original thread is also one of the participating threads.
    SimpleThread(0);

    }

