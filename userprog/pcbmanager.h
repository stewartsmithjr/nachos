#ifndef PCBMANAGER_H
#define PCBMANAGER_H

#include "bitmap.h"
#include "pcb.h"

class PCBManager{

    public: 
        PCBManager(int maxProcesses);
        ~PCBManager();

        ProcessControlBlock* AllocateProcessControllBlock();
        int DealloateProcessControlBlock(ProcessControlBlock* pcb);

        ProcessControlBlock* GetProcessControlBlock(int pid);
    private:
        BitMap* bitmap;
        ProcessControlBlock** pcbs;
        //need lock here





};










#endif