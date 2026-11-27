 

#include "memorymanager.h" 

#include "machine.h" 

  

  

MemoryManager::MemoryManager(){ 

    bitmap = new BitMap(NumPhysPages); //takes nitems argument (number of items is number of pages)in machine.h 

} 

  

  

  

MemoryManager::~MemoryManager(){ 

    delete bitmap; 

} 

  

int MemoryManager::AllocatePage(){ 

  
    return bitmap->Find(); //sets a page and returns the index of the set page 

} 

  

  

int MemoryManager::DeallocatePage(int which){ 

    if(bitmap->Test(which) == false){ 

  

        return -1; 

    } 

    else{ 

        bitmap->Clear(which); 

        return 0; 

    } 

 

} 

  

  

  

unsigned int MemoryManager::GetFreePageCount(){ 

  
    return bitmap->NumClear(); //returns the number of clear bits 

} 

 