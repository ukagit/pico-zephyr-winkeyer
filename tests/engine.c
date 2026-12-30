#include "../src/engine.h"
#include <assert.h>
int main(void)
{
    assert(weight_ticks(50,18,10000)==0);
    assert(weight_ticks(55,20,10000)==60);
    assert(weight_ticks(45,20,10000)==-60);
    for (unsigned w=5;w<=60;w++) {
        struct timing t={0};
        unsigned total=0;
        for (unsigned i=0;i<1000;i++) {
            unsigned units=1+2*(i%4);
            advance_units(&t,units,w,10000);
            total+=units;
            assert(t.end == (int64_t)total*12000/w);
        }
    }
    for (unsigned mark=1; mark<=2; mark++) {
        unsigned other=3^mark;
        for (int b=0;b<=1;b++) {
            struct memory m={.mark=mark,.mode_b=b};
            assert(following(&m,mark)==mark);
            assert(!following(&m,0));
            sample_contact(&m,3);
            assert(following(&m,3)==other);
            sample_contact(&m,other);
            sample_contact(&m,0);
            assert(following(&m,0)==(b?other:0));
            m=(struct memory){.mark=mark,.mode_b=b};
            sample_contact(&m,other);
            sample_contact(&m,0);
            assert(following(&m,0)==other);
            m=(struct memory){.mark=other,.mode_b=b};
            assert(following(&m,0)==0);
        }
    }
}
