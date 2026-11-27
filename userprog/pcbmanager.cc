#include "pcbmanager.h"



PCBManager::PCBManager(int maxProcesses){

    bitmap = new BitMap(maxProcesses);
    pcbs = new ProcessControlBlock*[maxProcesses];
}



PCBManager::~PCBManager(){

    delete bitmap;
    delete pcbs;
}


ProcessControlBlock* PCBManager::AllocateProcessControllBlock(){

    //get pcbmanagerlock

    int pid = bitmap->Find();

    //get pcbmanagerlock
    ASSERT(pid !=-1);

    pcbs[pid] = new ProcessControlBlock(pid);

    return pcbs[pid];
}


int PCBManager::DealloateProcessControlBlock(ProcessControlBlock* pcb){

    //check if pcb is valid -- check pcbs for pcb->pid
    bool exists = false;

    for(unsigned int i = 0; i < sizeof(pcbs); i++){
        if(pcbs[i]->getPid() == pcb->getPid()){
            exists = true;
        }
    }
    if(!exists){return -1;}



    //get pcbmanagerlock
    bitmap->Clear(pcb->getPid());
    //get pcbmanagerlock

    delete pcbs[pcb->getPid()];

    return 0;
    
}
