static __attribute__((noinline)) void fil(U *e,Point a,Point b,I proche){
    /* Toujours avancer vers la droite. Le report de ROR passe au mot suivant. */
    I dx=b.x-a.x,dy=b.y-a.y;
    I pas=160;
    if(dy<0){dy=-dy;pas=-160;}
    U *p=e+a.y*80+(a.x>>4)*4+(proche?0:1);
    proche&=1;
    U m=(U)0x8000>>(a.x&15);
    I err=(dx>dy?dx:dy)>>1;
    I compte=dx>dy?dx:dy;
    __asm__ volatile(
      "tst.w %[near]\n beq 5f\n"
      "cmp.w %[dy],%[dx]\n blt 3f\n"
      "1: or.w %[m],(%[p])\n not.w %[m]\n and.w %[m],6(%[p])\n not.w %[m]\n"
      "ror.w #1,%[m]\n bcc 2f\n addq.l #8,%[p]\n"
      "2: sub.w %[dy],%[err]\n bpl 9f\n add.w %[dx],%[err]\n adda.w %[pas],%[p]\n"
      "9: dbra %[i],1b\n bra 0f\n"
      "3: or.w %[m],(%[p])\n not.w %[m]\n and.w %[m],6(%[p])\n not.w %[m]\n"
      "adda.w %[pas],%[p]\n sub.w %[dx],%[err]\n bpl 4f\n add.w %[dy],%[err]\n"
      "ror.w #1,%[m]\n bcc 4f\n addq.l #8,%[p]\n"
      "4: dbra %[i],3b\n bra 0f\n"
      "5: cmp.w %[dy],%[dx]\n blt 7f\n"
      "1: or.w %[m],(%[p])\n ror.w #1,%[m]\n bcc 2f\n addq.l #8,%[p]\n"
      "2: sub.w %[dy],%[err]\n bpl 9f\n add.w %[dx],%[err]\n adda.w %[pas],%[p]\n"
      "9: dbra %[i],1b\n bra 0f\n"
      "7: or.w %[m],(%[p])\n adda.w %[pas],%[p]\n sub.w %[dx],%[err]\n bpl 8f\n"
      "add.w %[dy],%[err]\n ror.w #1,%[m]\n bcc 8f\n addq.l #8,%[p]\n"
      "8: dbra %[i],7b\n 0:"
      : [p]"+&a"(p),[m]"+&d"(m),[err]"+&d"(err),[i]"+&d"(compte)
      : [pas]"d"(pas),[dx]"d"(dx),[dy]"d"(dy),[near]"d"(proche)
      : "cc","memory");
}

