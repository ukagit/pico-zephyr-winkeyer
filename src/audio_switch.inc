/* Keep the selected route even while the local master switch is off. */
static unsigned effective_route(void)
{
    return atomic_get(&quiet_audio) ? OUT_OFF : atomic_get(&audio_route);
}
static void apply_quiet(bool off)
{
    unsigned int lock=irq_lock();
    atomic_set(&quiet_audio,off);
    if(off) {
        gate=false;
        sys_write32(0,HAM_REG(CH6_CC));
    }
    if(center10 && !dma_running)
        sys_write32(idle_level(effective_route(),center10),HAM_REG(CH5_CC));
    irq_unlock(lock);
}
