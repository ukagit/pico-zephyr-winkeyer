/* RP2040 only. This application owns DMA channels 10/11 and DMA IRQ 1.
 * Channel 10 streams 32 samples (repeated CC words) to PWM slice 5 (B is unused).
 * Channel 11 reloads its read address through the trigger alias, without
 * sharing the PWM DREQ. A null address ends the chain after the tail.
 */
#include <hardware/regs/dma.h>
#include <hardware/regs/resets.h>
#include <hardware/regs/dreq.h>
#include <hardware/regs/intctrl.h>
#if defined(CONFIG_DMA_RPI_PICO)
#error "Direct GP10 DMA requires exclusive DMA channels 10/11 and DMA_IRQ_1"
#endif
#define AUDIO_DATA_CH 10U
#define AUDIO_CTRL_CH 11U
#define AUDIO_CH_REG(ch,reg) (DMA_BASE+(ch)*DMA_CH1_READ_ADDR_OFFSET+DMA_CH0_##reg##_OFFSET)
#define AUDIO_DATA(reg) AUDIO_CH_REG(AUDIO_DATA_CH,reg)
#define AUDIO_CTRL(reg) AUDIO_CH_REG(AUDIO_CTRL_CH,reg)
#define AUDIO_DMA_IRQ_MASK BIT(AUDIO_CTRL_CH)
#define AUDIO_DMA_COMMON (DMA_CH0_CTRL_TRIG_EN_BITS | DMA_CH0_CTRL_TRIG_HIGH_PRIORITY_BITS | \
                          (2u << DMA_CH0_CTRL_TRIG_DATA_SIZE_LSB) | \
                          (AUDIO_CTRL_CH << DMA_CH0_CTRL_TRIG_CHAIN_TO_LSB))
static uint32_t sine_buf[2][SINE_WORDS] __aligned(4);
static volatile uint32_t next_addr;
static volatile bool dma_running, draining;
static volatile unsigned dma_restarts;

static inline void publish_block(unsigned index)
{
    __asm__ volatile ("dmb" ::: "memory");
    next_addr=(uint32_t)(uintptr_t)sine_buf[index];
    __asm__ volatile ("dmb" ::: "memory");
}

/* Begin with one silent block. The controller completion IRQ immediately
 * fills the other half. No interrupt runs while the oscillator is idle. */
static void sine_start(void)
{
    for(unsigned i=0;i<SINE_WORDS;i++) sine_buf[0][i]=center10;
    dma_running=true;
    draining=false;
    publish_block(0);
    sys_write32(AUDIO_DMA_IRQ_MASK,DMA_BASE+DMA_MULTI_CHAN_TRIGGER_OFFSET);
}

static void sine_dma_irq(const void *arg)
{
    (void)arg;
    if(!(sys_read32(DMA_BASE+DMA_INTS1_OFFSET)&AUDIO_DMA_IRQ_MASK)) return;
    sys_write32(AUDIO_DMA_IRQ_MASK,DMA_BASE+DMA_INTR_OFFSET);
    uint32_t current=next_addr;
    next_addr=0;
    if(!current || !sys_read32(AUDIO_DATA(READ_ADDR))) {
        sys_write32(BIT(AUDIO_DATA_CH),DMA_BASE+DMA_INTR_OFFSET);
        /* The control transfer wrote a null trigger. No data DMA active. */
        dma_running=false;
        if(!draining) dma_restarts++;
        if(gate || sine_osc.ramp) sine_start();
        else sys_write32(idle_level(atomic_get(&audio_route),center10),HAM_REG(CH5_CC));
        return;
    }
    if(measure_enabled)
        measure_sine(&sine_stats,sys_read32(TIMER_BASE+TIMER_TIMERAWL_OFFSET));
    if(!gate && !sine_osc.ramp) {
        draining=true;
        return;
    }
    unsigned dst=current==(uint32_t)(uintptr_t)sine_buf[0] ? 1U : 0U;
    render_sine(sine_buf[dst],&sine_osc,gate,dds_step,ramp_step,sine_gain,center10);
    /* If the controller already consumed the null trigger, its pending
     * interrupt must see zero. Never publish an unplayed buffer as active. */
    if(sys_read32(DMA_BASE+DMA_INTS1_OFFSET)&AUDIO_DMA_IRQ_MASK) return;
    publish_block(dst);
}

static int init_sine_dma(void)
{
    sys_write32(RESETS_RESET_DMA_BITS,RESETS_BASE+REG_ALIAS_CLR_BITS+RESETS_RESET_OFFSET);
    int retries=10000;
    while(!(sys_read32(RESETS_BASE+RESETS_RESET_DONE_OFFSET)&RESETS_RESET_DMA_BITS))
        if(--retries==0) return -ETIMEDOUT;
    if((sys_read32(AUDIO_DATA(CTRL_TRIG))|sys_read32(AUDIO_CTRL(CTRL_TRIG))) &
       (DMA_CH0_CTRL_TRIG_BUSY_BITS|DMA_CH0_CTRL_TRIG_EN_BITS)) return -EBUSY;
    if(sys_read32(DMA_BASE+DMA_INTE1_OFFSET)) return -EBUSY;
    sys_write32(HAM_REG(CH5_CC),AUDIO_DATA(WRITE_ADDR));
    sys_write32(SINE_WORDS,AUDIO_DATA(TRANS_COUNT));
    sys_write32(AUDIO_DMA_COMMON | DMA_CH0_CTRL_TRIG_INCR_READ_BITS |
                DMA_CH0_CTRL_TRIG_IRQ_QUIET_BITS |
                (DREQ_PWM_WRAP5 << DMA_CH0_CTRL_TRIG_TREQ_SEL_LSB),AUDIO_DATA(AL1_CTRL));
    sys_write32((uint32_t)(uintptr_t)&next_addr,AUDIO_CTRL(READ_ADDR));
    sys_write32(AUDIO_DATA(AL3_READ_ADDR_TRIG),AUDIO_CTRL(WRITE_ADDR));
    sys_write32(1,AUDIO_CTRL(TRANS_COUNT));
    sys_write32(AUDIO_DMA_COMMON | (DREQ_FORCE << DMA_CH0_CTRL_TRIG_TREQ_SEL_LSB),
                AUDIO_CTRL(AL1_CTRL));
    IRQ_CONNECT(DMA_IRQ_1,SINE_IRQ_PRIO,sine_dma_irq,NULL,0);
    sys_write32(AUDIO_DMA_IRQ_MASK|BIT(AUDIO_DATA_CH),DMA_BASE+DMA_INTR_OFFSET);
    sys_write32(AUDIO_DMA_IRQ_MASK,DMA_BASE+DMA_INTE1_OFFSET);
    irq_enable(DMA_IRQ_1);
    return 0;
}
