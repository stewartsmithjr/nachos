#include "pcbmanager.h"



PCBManager::PCBManager(int maxProcesses){

    bitmap = new BitMap(maxProcesses);
    pcbs = new ProcessControlBlock*[maxProcesses];

    for(int i = 0; i < maxProcesses; i++){
        pcbs[i] = NULL;
    }
}



PCBManager::~PCBManager(){

    delete bitmap;
    delete pcbs;
}


ProcessControlBlock* PCBManager::AllocateProcessControllBlock(){

    //get pcbmanagerlock

    int pid = bitmap->Find(); //finds first free bit and sets it, returns index of set bit
    //get pcbmanagerlock
    ASSERT(pid !=-1);

    pcbs[pid] = new ProcessControlBlock(pid);

    return pcbs[pid];
}


int PCBManager::DealloateProcessControlBlock(ProcessControlBlock* pcb){

    //check if pcb is valid -- check pcbs for pcb->pid
    bool exists = false;

   if(pcbs[pcb->getPid()] != NULL){
        exists = true;
    }
    else if(!exists){return -1;}



    //get pcbmanagerlock
    bitmap->Clear(pcb->getPid());
    //get pcbmanagerlock

    delete pcbs[pcb->getPid()];

    pcbs[pcb->getPid()] = NULL;
    return 0;
    
}

ProcessControlBlock* PCBManager::GetProcessControlBlock(int pid){

    //check if pcb is valid -- check pcbs for pcb->pid
    bool exists = false;

    if(pcbs[pid] != NULL){
        exists = true;
    }
    if(!exists){return NULL;}

    return pcbs[pid];
}
