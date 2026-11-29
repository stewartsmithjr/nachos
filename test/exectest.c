#include "syscall.h"

int main()
{
    Exec("../test/halt");
    Exit(7);    /* only runs if Exec fails and returns */
}
