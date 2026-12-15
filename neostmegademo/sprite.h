static void sprite(U *e,const U *formes,Point pos,I r){
    I x=pos.x-r,y=pos.y-r;
    U *dest=e+y*80+(x>>4)*4;
    /* Formes décalées une fois au démarrage, trois groupes de seize pixels. */
    const U *src=formes+(L)(r-5)*(r+4)*288+(L)(x&15)*36*r;
    I h=2*r-1;
    if((x&15)+2*r<=32){
        __asm__ volatile(
          "1: .rept 2\n"
          "move.l (%0)+,%%d0\n"
          ".rept 2\n"
          "move.l (%1),%%d1\n and.l %%d0,%%d1\n or.l (%0)+,%%d1\n move.l %%d1,(%1)+\n"
          ".endr\n .endr\n"
          "lea 12(%0),%0\n lea 144(%1),%1\n dbra %2,1b"
          : "+a"(src),"+a"(dest),"+d"(h) : : "d0","d1","memory","cc");
        return;
    }
    __asm__ volatile(
      "1: .rept 3\n"
      "move.l (%0)+,%%d0\n"
      ".rept 2\n"
      "move.l (%1),%%d1\n and.l %%d0,%%d1\n or.l (%0)+,%%d1\n move.l %%d1,(%1)+\n"
      ".endr\n .endr\n"
      "lea 136(%1),%1\n dbra %2,1b"
      : "+a"(src),"+a"(dest),"+d"(h) : : "d0","d1","memory","cc");
}
