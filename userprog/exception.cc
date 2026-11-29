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


char* translate(int virtAddr){

    unsigned int pageNumber = virtAddr/128; 
    unsigned int pageOffset = virtAddr  % 128;

    unsigned int frameNum = machine-> pageTable[pageNumber].physicalPage;

	unsigned physicalAddr = frameNum*128 + pageOffset;

	char* fileName = &(machine->mainMemory[physicalAddr]);

	return fileName;


}
void ExitProcess(int status, int pid){
	

	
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
		int function = machine->ReadRegister(4);
		// Create and start the user thread here.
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
