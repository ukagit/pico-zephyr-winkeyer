#include "../src/paddle.h"
#include <assert.h>
int main(void)
{
    for (unsigned last=0; last<=2; last++) {
        assert(next_mark(0,last)==0);
        assert(next_mark(1,last)==DIT);
        assert(next_mark(2,last)==DAH);
        assert(next_mark(3,last)==(last==DIT ? DAH : DIT));
    }
}
