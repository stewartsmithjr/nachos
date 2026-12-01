#include "pcbmanager.h"



PCBManager::PCBManager(int maxProcesses){

    bitmap = new BitMap(maxProcesses);
    pcbs = new ProcessControlBlock*[maxProcesses];
    maxPids = maxProcesses;

    for(int i = 0; i < maxProcesses; i++){
        pcbs[i] = NULL;
    }

    bitmap->Mark(0); //reserve pid 0 so the first process gets pid 1
}



PCBManager::~PCBManager(){

    delete bitmap;
    delete [] pcbs;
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
    if(pcb == NULL){return -1;}

    int pid = pcb->getPid();
    if(pid < 0 || pid >= maxPids || pcbs[pid] != pcb){
        return -1;
    }

    //get pcbmanagerlock
    bitmap->Clear(pid);
    //get pcbmanagerlock

    delete pcbs[pid];

    pcbs[pid] = NULL;
    return 0;

}

ProcessControlBlock* PCBManager::GetProcessControlBlock(int pid){

    //reject pids outside the array (for example -1 from a failed Fork)
    if(pid < 0 || pid >= maxPids){
        return NULL;
    }

    return pcbs[pid]; //NULL if no process has this pid
}
