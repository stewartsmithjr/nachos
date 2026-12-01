// addrspace.cc 
//	Routines to manage address spaces (executing user programs).
//
//	In order to run a user program, you must:
//
//	1. link with the -N -T 0 option 
//	2. run coff2noff to convert the object file to Nachos format
//		(Nachos object code format is essentially just a simpler
//		version of the UNIX executable object code format)
//	3. load the NOFF file into the Nachos file system
//		(if you haven't implemented the file system yet, you
//		don't need to do this last step)
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation 
// of liability and disclaimer of warranty provisions.

#include "copyright.h"
#include "system.h"
#include "addrspace.h"
#include "noff.h"
#ifdef HOST_SPARC
#include <strings.h>
#endif
#include <string.h>

//----------------------------------------------------------------------
// SwapHeader
// 	Do little endian to big endian conversion on the bytes in the 
//	object file header, in case the file was generated on a little
//	endian machine, and we're now running on a big endian machine.
//----------------------------------------------------------------------

static void 
SwapHeader (NoffHeader *noffH)
{
	noffH->noffMagic = WordToHost(noffH->noffMagic);
	noffH->code.size = WordToHost(noffH->code.size);
	noffH->code.virtualAddr = WordToHost(noffH->code.virtualAddr);
	noffH->code.inFileAddr = WordToHost(noffH->code.inFileAddr);
	noffH->initData.size = WordToHost(noffH->initData.size);
	noffH->initData.virtualAddr = WordToHost(noffH->initData.virtualAddr);
	noffH->initData.inFileAddr = WordToHost(noffH->initData.inFileAddr);
	noffH->uninitData.size = WordToHost(noffH->uninitData.size);
	noffH->uninitData.virtualAddr = WordToHost(noffH->uninitData.virtualAddr);
	noffH->uninitData.inFileAddr = WordToHost(noffH->uninitData.inFileAddr);
}

//----------------------------------------------------------------------
// AddrSpace::AddrSpace
// 	Create an address space to run a user program.
//	Load the program from a file "executable", and set everything
//	up so that we can start executing user instructions.
//
//	Assumes that the object code file is in NOFF format.
//
//	First, set up the translation from program memory to physical 
//	memory.  For now, this is really simple (1:1), since we are
//	only uniprogramming, and we have a single unsegmented page table
//
//	"executable" is the file containing the object code to load into memory
//----------------------------------------------------------------------

AddrSpace::AddrSpace(OpenFile *executable)
{
    pageTable = NULL;
    numPages = 0;
    pcb = NULL;
    NoffHeader noffH;
    unsigned int i, size;

    executable->ReadAt((char *)&noffH, sizeof(noffH), 0);
    if ((noffH.noffMagic != NOFFMAGIC) && (WordToHost(noffH.noffMagic) == NOFFMAGIC)){
    	    SwapHeader(&noffH);
    }



    if(noffH.noffMagic != NOFFMAGIC){
        
        valid = false;
        return;
    }

    printf("Loaded Program: [%d] code | [%d] data | [%d] bss\n",
           noffH.code.size, noffH.initData.size, noffH.uninitData.size);

// how big is address space?
    size = noffH.code.size + noffH.initData.size + noffH.uninitData.size 
			+ UserStackSize;	// we need to increase the size
						// to leave room for the stack
    numPages = divRoundUp(size, PageSize);
    size = numPages * PageSize;

    
    if(numPages > mm->GetFreePageCount())	
    {
        numPages = 0;   // nothing was allocated, so the destructor has nothing to free
        valid = false;
        return;
    }

    
    //pcb->thread = currentThread; moving this to exec function in exception.cc so that the pcb is created before the address space is created

    
    DEBUG('a', "Initializing address space, num pages %d, size %d\n", 
					numPages, size);
// first, set up the translation 
    pageTable = new TranslationEntry[numPages];
    for (i = 0; i < numPages; i++) {
        pageTable[i].virtualPage = i;	// for now, virtual page # = phys page #
        pageTable[i].physicalPage = mm->AllocatePage();
        pageTable[i].valid = TRUE;
        pageTable[i].use = FALSE;
        pageTable[i].dirty = FALSE;
        pageTable[i].readOnly = FALSE;  // if the code segment was entirely on 
		// a separate page, we could set its 
	    int pageLocationSize= pageTable[i].physicalPage * PageSize;	
   
        bzero(&(machine->mainMemory[pageLocationSize]), PageSize);	// zero out the entire page
   
    
    
        // zero out the entire address space, to zero the unitialized data segment 
        // and the stack segment
            //bzero(machine->mainMemory, size);


    }
    
        int currentCodeVirtualAddress = noffH.code.virtualAddr; //get virtual address of code segment
        int currentCodeFilePosition = (noffH.code.inFileAddr);//get file position of code segment
        int currentCodeSize = (noffH.code.size);//get size of code segment

        
        while(currentCodeSize > 0){
            
            int virtualPageNum = currentCodeVirtualAddress / PageSize; //get virtual page number
            int offset = currentCodeVirtualAddress % PageSize; //get offset within page
            int physicalPageNum = pageTable[virtualPageNum].physicalPage; //get physical page number
            int physicalAddress = physicalPageNum * PageSize + offset; //get physical address

            int chunkSize = PageSize - offset; //calculate chunk size to copy
            if(chunkSize > currentCodeSize){ //if chunk size is greater than remaining size, adjust chunk size
                chunkSize = currentCodeSize;
            }
            executable->ReadAt(&(machine->mainMemory[physicalAddress]), chunkSize, currentCodeFilePosition);//copy chunk from file to memory
            currentCodeVirtualAddress += chunkSize; //update virtual address
            currentCodeFilePosition += chunkSize; //update file position
            currentCodeSize -= chunkSize; //update size

            DEBUG('a', "Copied %d bytes from file to memory at virtual address %d\n", chunkSize, currentCodeVirtualAddress - chunkSize);
            
        }

        int currentDataVirtualAddress = noffH.initData.virtualAddr; //get virtual address of data segment
        int currentDataFilePosition = (noffH.initData.inFileAddr);//get file position of data segment
        int currentDataSize = (noffH.initData.size);//get size of data segment

        while(currentDataSize > 0){
            
            int virtualPageNum = currentDataVirtualAddress / PageSize; //get virtual page number
            int offset = currentDataVirtualAddress % PageSize; //get offset within page
            int physicalPageNum = pageTable[virtualPageNum].physicalPage; //get physical page number
            int physicalAddress = physicalPageNum * PageSize + offset; //get physical address

            int chunkSize = PageSize - offset; //calculate chunk size to copy
            if(chunkSize > currentDataSize){ //if chunk size is greater than remaining size, adjust chunk size
                chunkSize = currentDataSize;
            }
            executable->ReadAt(&(machine->mainMemory[physicalAddress]), chunkSize, currentDataFilePosition);//copy chunk from file to memory
            currentDataVirtualAddress += chunkSize; //update virtual address
            currentDataFilePosition += chunkSize; //update file position
            currentDataSize -= chunkSize; //update size

            DEBUG('a', "Copied %d bytes from file to memory at virtual address %d\n", chunkSize, currentDataVirtualAddress - chunkSize);
            
        }


        // then, copy in the code and data segments into memory
        /*
        if (noffH.code.size > 0) {
            DEBUG('a', "Initializing code segment, at 0x%x, size %d\n", 
                noffH.code.virtualAddr, noffH.code.size);
            executable->ReadAt(&(machine->mainMemory[noffH.code.virtualAddr]),
                noffH.code.size, noffH.code.inFileAddr);
        }
        if (noffH.initData.size > 0) {
            DEBUG('a', "Initializing data segment, at 0x%x, size %d\n", 
                noffH.initData.virtualAddr, noffH.initData.size);
            executable->ReadAt(&(machine->mainMemory[noffH.initData.virtualAddr]),
                noffH.initData.size, noffH.initData.inFileAddr);
        }
    */
    
    
    valid = true;
}

//creates a separate copy of the parent's address space for Fork
//each virtual page receives its own physical page with copied contents

AddrSpace::AddrSpace(AddrSpace *parent)
{
    pageTable = NULL;
    numPages = 0;
    pcb = NULL;
    valid = false;

    //Make sure the parent address space is valid
    if (parent == NULL || !parent->valid) {
        return;
    }

    unsigned int pagesNeeded = parent->numPages;

    // Fork cannot succeed if there is insufficient physical memory
    if (pagesNeeded > mm->GetFreePageCount()) {
        return;
    }

    numPages = pagesNeeded;
    pageTable = new TranslationEntry[numPages];

    unsigned int allocatedPages = 0;

    for (unsigned int i = 0; i < numPages; i++) {

        //Allocate a new physical page for the child
        int newPhysicalPage = mm->AllocatePage();

        if (newPhysicalPage == -1) {
            //release pages allocated before the failure
            for (unsigned int j = 0; j < allocatedPages; j++) {
                mm->DeallocatePage(pageTable[j].physicalPage);
            }
            delete []pageTable;
            pageTable = NULL;
            numPages = 0;
            return;
        }

        //Copy the parent's page table information
        pageTable[i] = parent->pageTable[i];
        pageTable[i].physicalPage = newPhysicalPage;
        allocatedPages++;

        //find the source and destination positions in physical memory
        int parentAddress = parent->pageTable[i].physicalPage * PageSize;
        int childAddress = newPhysicalPage * PageSize;

        //Copy the parent's page contents into the child's page
        memcpy(&(machine->mainMemory[childAddress]),
               &(machine->mainMemory[parentAddress]),
               PageSize);
    }
    valid = true;
}

//----------------------------------------------------------------------
// AddrSpace::~AddrSpace
// 	Dealloate an address space.  Nothing for now!
//----------------------------------------------------------------------

AddrSpace::~AddrSpace()
{
    for (unsigned int i = 0; i < numPages; i++) {
        mm->DeallocatePage(pageTable[i].physicalPage);//deallocate physical page

    }
   
    delete []pageTable;
}

//----------------------------------------------------------------------
// AddrSpace::InitRegisters
// 	Set the initial values for the user-level register set.
//
// 	We write these directly into the "machine" registers, so
//	that we can immediately jump to user code.  Note that these
//	will be saved/restored into the currentThread->userRegisters
//	when this thread is context switched out.
//----------------------------------------------------------------------

void
AddrSpace::InitRegisters()
{
    int i;

    for (i = 0; i < NumTotalRegs; i++)
	machine->WriteRegister(i, 0);

    // Initial program counter -- must be location of "Start"
    machine->WriteRegister(PCReg, 0);	

    // Need to also tell MIPS where next instruction is, because
    // of branch delay possibility
    machine->WriteRegister(NextPCReg, 4);

   // Set the stack register to the end of the address space, where we
   // allocated the stack; but subtract off a bit, to make sure we don't
   // accidentally reference off the end!
    machine->WriteRegister(StackReg, numPages * PageSize - 16);
    DEBUG('a', "Initializing stack register to %d\n", numPages * PageSize - 16);
}

//----------------------------------------------------------------------
// AddrSpace::SaveState
// 	On a context switch, save any machine state, specific
//	to this address space, that needs saving.
//
//	For now, nothing!
//----------------------------------------------------------------------

void AddrSpace::SaveState() 
{}

//----------------------------------------------------------------------
// AddrSpace::RestoreState
// 	On a context switch, restore the machine state so that
//	this address space can run.
//
//      For now, tell the machine where to find the page table.
//----------------------------------------------------------------------

void AddrSpace::RestoreState() 
{
    machine->pageTable = pageTable;
    machine->pageTableSize = numPages;
}
