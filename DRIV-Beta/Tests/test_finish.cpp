#include "../Source/DrivOslo/DrivDock.h"
#include <cassert>
#include <cstdio>

int main()
{
    FDrivDock dock;
    using Action=FDrivDock::EAction;
    dock.Update(1,0,0,false,false,false,false);
    assert(!dock.bShown);
    dock.Update(2,0,0,false,false,false,false,true);
    assert(dock.bShown);
    dock.Update(3,0,0,false,false,false,false);
    assert(!dock.bShown);
    dock.Update(4,380,30,true,false,false,false);
    assert(dock.bShown);
    dock.Update(5,380,30,true,true,false,false);
    assert(dock.Asking());
    assert(dock.Update(6,380,30,true,true,false,false)==Action::Cancel);
    assert(!dock.Asking());
    dock.Update(12,0,0,false,false,false,true);
    assert(dock.bShown);
    dock.Update(13,450,30,true,true,false,true);
    assert(dock.Asking());
    assert(dock.Update(14,90,30,true,true,false,true)==Action::Finish);
    puts("PASS stop, resume, mouse, double click protection, pause and confirmation");
}
