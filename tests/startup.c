#include <assert.h>
#include "../src/local.h"
#include "../src/panel.h"
int main(void)
{
    for(unsigned i=0;i<16;i++){
        bool down=i&1, tx=i&2, menu=i&4, tune=i&8;
        assert(key_level(down,tx,menu,tune)==(i==3 || i==11 || i==15));
    }
    char text[17];
    assert(boot_line(text,0) && !strncmp(text,"HAMLAB WINKEYER",15));
    assert(boot_line(text,4000) && strstr(text,"73 DE DL2DBG"));
    assert(!boot_line(text,5000));
}
