#ifndef PCB_H
#define PCB_H

#include "list.h"


class Thread;
class ProcessControlBlock{


        public:

            ProcessControlBlock(int pid);
            ~ProcessControlBlock();
            ProcessControlBlock* parent;
            int getPid();
            void setPid(int pidNum);
            List* children;
            Thread* thread;

            int exitStatus;
            bool isExited;

        private:
           int pid;
           void AddChild(ProcessControlBlock* child);
            int RemoveChild(ProcessControlBlock* child);








};



#endif