#pragma bank 33
#include "studio.h"
#include "bass.h"
#include "custom_patch.h"
void personal(uint8_t op){
    if(!op)patch_open();else if(op==1)patch_view();else patch_edit(op==2?1:op==3?-1:0);
}
