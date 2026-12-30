static int selected_volume(void);
static int local_number(char c)
{
    switch(c) {
    case 'F': return atomic_get(&pitch);
    case 'V': return (selected_volume()*30+50)/100;
    case 'R': return atomic_get(&ratio10);
    case 'L': return atomic_get(&weighting);
    default: return atomic_get(&speed);
    }
}
static void local_value(char *s,size_t size,char c)
{
    int n=local_number(c);
    if(c=='R') snprintk(s,size,"%d.%d",n/10,n%10);
    else snprintk(s,size,"%d",n);
}
