// exception.cc
//	Entry point into the Nachos kernel from user programs.
//	There are two kinds of things that can cause control to
//	transfer back to here from user code:
//
//	syscall -- The user code explicitly requests to call a procedure
//	in the Nachos kernel.  Right now, the only function we support is
//	"Halt".
//
//	exceptions -- The user code does something that the CPU can't handle.
//	For instance, accessing memory that doesn't exist, arithmetic errors,
//	etc.
//
//	Interrupts (which can also cause control to transfer from user
//	code into the Nachos kernel) are handled elsewhere.
//
// For now, this only handles the Halt() system call.
// Everything else core dumps.
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation
// of liability and disclaimer of warranty provisions.

#include "copyright.h"
#include "system.h"
#include "syscall.h"

//----------------------------------------------------------------------
// ExceptionHandler
// 	Entry point into the Nachos kernel.  Called when a user program
//	is executing, and either does a syscall, or generates an addressing
//	or arithmetic exception.
//
// 	For system calls, the following is the calling convention:
//
// 	system call code -- r2
//		arg1 -- r4
//		arg2 -- r5
//		arg3 -- r6
//		arg4 -- r7
//
//	The result of the system call, if any, must be put back into r2.
//
// And don't forget to increment the pc before returning. (Or else you'll
// loop making the same system call forever!
//
//	"which" is the kind of exception.  The list of possible exceptions
//	are in machine.h.
//----------------------------------------------------------------------
static void AdvancePC()
{
    int pc = machine->ReadRegister(PCReg);
    int nextPC = machine->ReadRegister(NextPCReg);

    machine->WriteRegister(PrevPCReg, pc);
    machine->WriteRegister(PCReg, nextPC);
    machine->WriteRegister(NextPCReg, nextPC + 4);
}

//Saves the parent's CPU registers so the child process
//can start with a copy of the parent's register state.
static void SaveRegisters(int registers[])
{
    for (int i = 0; i < NumTotalRegs; i++)
    {
        registers[i] = machine->ReadRegister(i);
    }
}

//Starts a forked child using its copied memory and saved registers
static void StartForkedChild(int unused)
{
    // Load the child's virtual-to-physical memory mapping
    currentThread->space->RestoreState();
    // Restore the CPU registers for the child process
    currentThread->RestoreUserState();
    // Start the child process
    machine->Run();
    // Machine should never return from Run()
    ASSERT(FALSE);
}

char* translate(int virtAddr){

    unsigned int pageNumber = virtAddr/128;
    unsigned int pageOffset = virtAddr  % 128;

    unsigned int frameNum = machine-> pageTable[pageNumber].physicalPage;

	unsigned physicalAddr = frameNum*128 + pageOffset;

	char* fileName = &(machine->mainMemory[physicalAddr]);

	return fileName;


}

//Removes a process's PCB when it exits or is killed (course steps for Exit and Kill):
//its children lose their parent, its parent stops tracking it, a parent waiting
//on it in Join gets its exit status, and its pid is freed for reuse
static void RemoveProcess(ProcessControlBlock* pcb, int status){

	//if this process has children, set their parent pointers to NULL
	while(!pcb->children->IsEmpty()){
		ProcessControlBlock* child = (ProcessControlBlock*) pcb->children->Remove();
		child->parent = NULL;
	}

	//if this process has a parent, remove it from the parent's children list
	if(pcb->parent != NULL){
		pcb->parent->RemoveChild(pcb);

		//if the parent is waiting on this process in Join, give it the exit status
		if(pcb->parent->joinPid == pcb->getPid()){
			pcb->parent->joinStatus = status;
			pcb->parent->joinPid = -1; //tells Join the child is done
		}
	}

	//remove it from the pcb manager, which frees its pid
	pcbManager->DealloateProcessControlBlock(pcb);
}

void ExitProcess(int status, int pid){

	printf("System Call: [%d] invoked Exit.\n",pid);
	printf("Process [%d] exits with [%d]\n", pid, status);

	//unlink it from its parent and children, and free its pid
	RemoveProcess(currentThread->space->pcb, status);
	currentThread->space->pcb = NULL;

	//free its memory
	delete currentThread-> space;
	currentThread->space = NULL;

	currentThread->Finish();


}
//open file
//read file
//create new addrspace

//check addrspace
//create new pcb

//delete address space of process invoking exec
//load into address space
int Exec(char* fileName){


	//open file and check
	OpenFile *executable = fileSystem->Open(fileName);
	AddrSpace *space;

	  if (executable == NULL) {
		printf("Unable to open file %s\n", fileName);
		return -1;
    }

	//copy the name, since the caller's memory is about to be freed
	char name[128];
	strncpy(name, fileName, 127);
	name[127] = '\0';

	//keep the caller's pcb so the process keeps its pid
	ProcessControlBlock* pcb = currentThread->space->pcb;
	int pid = pcb->getPid();
	printf("Syscall Call: [%d] invoked Exec.\n", pid);

	//delete address space of process invoking exec (first, so the new program has room)
	delete currentThread->space;
	currentThread->space = NULL;

	//create new addrspace
	space = new AddrSpace(executable);
	delete executable;

	pcb->thread = currentThread;//assign thread to pcb
	space->pcb = pcb;//assign pcb to addrspace

	//load into address space
	currentThread->space = space;

	//check addrspace
	if(space->valid){

		printf("Exec Program: [%d] loading [%s]\n", pid, name);

    	space->InitRegisters();		// set the initial register values
    	space->RestoreState();		// load page table register

    	machine->Run();			// jump to the user progam
    	ASSERT(FALSE);			// machine->Run never returns;

		return 1;

	}
	else{
		printf("Could not create AddrSpace\n");
		//the old program is already gone, so end the process
		ExitProcess(-1, pid);
		return -1;
	}

}

void ExceptionHandler(ExceptionType which)
{
	if (which != SyscallException) {
		printf("Unexpected user mode exception %d\n", which);
		ASSERT(FALSE);
		return;
	}
	int type = machine->ReadRegister(2);
	switch (type) {
	case SC_Halt:
		interrupt->Halt();
		break;

	case SC_Yield:
		printf("System Call: [%d] invoked Yield.\n", currentThread->space->pcb->getPid());
		AdvancePC();
		currentThread->Yield();
		break;
	case SC_Fork: {
    //Get the function address where the child should start
    int function = machine->ReadRegister(4);

    //Save the parent's registers for the child process
    int parentRegisters[NumTotalRegs];
    SaveRegisters(parentRegisters);

    //return -1 until Fork is fully implemented
    int childPID = -1;

    // Make sure the parent has a usable address space
    if (currentThread->space == NULL || !currentThread->space->valid) {
        machine->WriteRegister(2, -1);
        AdvancePC();
        break;
    }

    ProcessControlBlock* parentPCB = currentThread->space->pcb;
    printf("System Call: [%d] invoked Fork.\n", parentPCB->getPid());

    //allocate the child process's PCB and PID
    ProcessControlBlock* childPCB = pcbManager->AllocateProcessControllBlock();
    childPID = childPCB->getPid();

    //create an independent copy of the parent's memory
    AddrSpace *childSpace = new AddrSpace(currentThread->space);
    if (!childSpace->valid) {
        printf("Not Enough Memory for Child Process %d\n", childPID);
        delete childSpace;
        pcbManager->DealloateProcessControlBlock(childPCB); //give the pid back
        machine->WriteRegister(2, -1);
        AdvancePC();
        break;
    }

    //create the kernel thread used by the child process
    Thread* childThread = new Thread("forked process");

    //connect the child's thread, PCB, and address space
    childThread->space = childSpace;
    childSpace->pcb = childPCB;
    childPCB->thread = childThread;

    //record the parent process, and add the child to the parent's children list
    childPCB->parent = parentPCB;
    parentPCB->AddChild(childPCB);

    //Start with a copy of the parent's register values
    int childRegisters[NumTotalRegs];
    for (int i = 0; i < NumTotalRegs; i++) {
        childRegisters[i] = parentRegisters[i];
    }

    //the child begins at the function passed to Fork
    childRegisters[PCReg] = function;
    childRegisters[NextPCReg] = function + 4;
    childRegisters[PrevPCReg] = function - 4;

    //give the child's fork return register its own value
    childRegisters[2] = 0;

    //store the child's registers independently
    childThread->setForkRegisters(childRegisters);

    //Queue the child for execution
    childThread->Fork(StartForkedChild, 0);

    printf("Process [%d] Fork: start at address [0x%x] with [%d] pages memory\n",
           parentPCB->getPid(), function, childSpace->GetNumPages());

    //return the child's PID to the parent
    machine->WriteRegister(2, childPID);

    //Move the parent to the instruction after Fork
    AdvancePC();
    break;
}
    case SC_Exec:{

        int virtAddr = machine->ReadRegister(4);

        char*  fileName= translate(virtAddr);
        int ret_value = Exec(fileName);
        machine->WriteRegister(2,ret_value);
        AdvancePC();
		break;
    }
	case SC_Join:{

		int pid = machine->ReadRegister(4); //get pid of process to join
		ProcessControlBlock* myPCB = currentThread->space->pcb;
		printf("System Call: [%d] invoked Join.\n", myPCB->getPid());

		ProcessControlBlock* pcb = pcbManager->GetProcessControlBlock(pid);//get pcb from pcbmanager

		//the process must exist and be a child of the current process
		//(a child that already exited has freed its pcb, so it ends up here too)
		if(pcb == NULL || pcb->parent != myPCB){
			machine->WriteRegister(2,-1); //return -1 to indicate error
			AdvancePC();//advance the program counter
			break;
		}

		//wait for the child to finish. When it exits (or is killed),
		//RemoveProcess sets joinPid back to -1 and leaves its status in joinStatus
		myPCB->joinPid = pid;
		while(myPCB->joinPid == pid){
			currentThread->Yield(); //yield the CPU to allow the process to finish
		}
		machine->WriteRegister(2,myPCB->joinStatus); //return the exit status of the process
		AdvancePC(); //advance the program counter
		break;
	}
	case SC_Kill:{
		int pid = machine->ReadRegister(4);
		int myPid = currentThread->space->pcb->getPid();
		printf("System Call: [%d] invoked Kill.\n", myPid);

		ProcessControlBlock* pcb = pcbManager->GetProcessControlBlock(pid); //get pcb from pcbmanager
		if(pcb == NULL){ //no such process (or it already exited)
			printf("Process [%d] cannot kill process [%d]: it does not exist\n", myPid, pid);
			machine->WriteRegister(2,-1); // return -1 to indicate error
			AdvancePC(); // advance the program counter
			break;
		}

		if(pid == myPid){ // if the process is trying to kill itself, call ExitProcess
			ExitProcess(-1,pid);
			break; // never reached
		}

		Thread* targetThread = pcb->thread;//get thread from pcb

		//unlink it from its parent and children, and free its pid
		RemoveProcess(pcb, -1);
		targetThread->space->pcb = NULL;

		//free its memory
		delete targetThread->space;
		targetThread->space = NULL;

		//take it off the ready list, then delete the thread
		scheduler->RemoveItem(targetThread);
		delete targetThread;

		printf("Process [%d] killed process [%d]\n", myPid, pid);
		machine->WriteRegister(2,0); // return 0 to indicate success
		AdvancePC();
		break;
	}

	case SC_Exit: {
		int status = machine->ReadRegister(4);
		int pid = currentThread->space->pcb->getPid();
		// Record status and clean up here.
		ExitProcess(status, pid);
		break;
	}

	default:
		printf("Unexpected system call %d\n", type);
		ASSERT(FALSE);
	}
}
