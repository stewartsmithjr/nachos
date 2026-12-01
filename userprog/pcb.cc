#include "pcb.h"


ProcessControlBlock::ProcessControlBlock(int pidNum){

    //assign a pid
    pid = pidNum;

    //init rest of pcb
    parent = NULL;
    children = new List();

    thread = NULL;

    exitStatus = -1;
    isExited = false;

    joinPid = -1;
    joinStatus = -1;
}


ProcessControlBlock::~ProcessControlBlock(){
    delete children;
}




void ProcessControlBlock::AddChild(ProcessControlBlock* pcb){
    children->Append(pcb);
}


int ProcessControlBlock::RemoveChild(ProcessControlBlock* pcb){
    return children->RemoveItem(pcb);
}


int ProcessControlBlock::getPid(){
    return pid;
}

void ProcessControlBlock::setPid(int pidNum){
    pid = pidNum;
}
