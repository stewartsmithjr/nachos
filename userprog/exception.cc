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
void ExitProcess(int status){


	int pid = 99;
	printf("System Call: [%d] invoked [Exit]\n",pid);
	printf("Process [%d] exits with [%d]\n", pid, status);

	delete currentThread-> space;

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
	//create new addrspace
	space = new AddrSpace(executable);

	//check addrspace
	if(space->valid){
		//create new pcb
		ProcessControlBlock* pcb = pcbManager->AllocateProcessControllBlock();

		int pid = pcb->getPid();
		pcb->thread = currentThread;//assign thread to pcb
		space->pcb = pcb;//assign pcb to addrspace


		//delete address space of process invoking exec
		int status = machine->ReadRegister(4);
		delete currentThread-> space;

		//load into address space
		currentThread->space = space;

		printf("System Call: [%d] invoked [Exec]\n",pid);
		printf("Process [%d] created\n", pid);
		delete executable;

    	space->InitRegisters();		// set the initial register values
    	space->RestoreState();		// load page table register

    	machine->Run();			// jump to the user progam
    	ASSERT(FALSE);			// machine->Run never returns;

		return 0;

	}
	else{
		printf("Could not create AddrSpace");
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

    //create an independent copy of the parent's memory
    AddrSpace *childSpace = new AddrSpace(currentThread->space);
    if (!childSpace->valid) {
        delete childSpace;
        machine->WriteRegister(2, -1);
        AdvancePC();
        break;
    }

    //allocate the child process's PCB and PID
    ProcessControlBlock* childPCB = pcbManager->AllocateProcessControllBlock();
    childPID = childPCB->getPid();

    //create the kernel thread used by the child process
    Thread* childThread = new Thread("forked process");

    //connect the child's thread, PCB, and address space
    childThread->space = childSpace;
    childSpace->pcb = childPCB;
    childPCB->thread = childThread;

    //record the parent process when a parent PCB exists
    if (currentThread->space->pcb != NULL) {
        childPCB->parent = currentThread->space->pcb;
    }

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
    childThread->Fork(StartForkedProcess, 0);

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
	case SC_Exit: {
		int status = machine->ReadRegister(4);
		// Record status and clean up here.
		ExitProcess(status);
		break;
	}

	default:
		printf("Unexpected system call %d\n", type);
		ASSERT(FALSE);
	}
}
