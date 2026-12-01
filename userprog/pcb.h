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

            // Join bookkeeping: which child this process is waiting on (-1 = none),
            // and the exit status that child left behind when it exited
            int joinPid;
            int joinStatus;

            void AddChild(ProcessControlBlock* child);
            int RemoveChild(ProcessControlBlock* child);

        private:
           int pid;








};



#endif
