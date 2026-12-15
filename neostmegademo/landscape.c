/* Construction des plans du relief dans la mémoire des illustrations du journal.
   Chaque segment est déjà projeté et découpé aux limites de l'écran. */
typedef unsigned short U;
typedef signed short I;
void decale(U *,const U *);
static void developpe(I *matrices){
    for(I i=383;i>=0;i--){
        I *src=matrices+(long)i*20,*dst=matrices+(long)i*62;
        U xy[8],x[8],y[8];
        for(I k=0;k<8;k++){
            xy[k]=(U)src[k+10];x[k]=xy[k]%320;y[k]=xy[k]/320;
        }
        dst[61]=src[19];dst[60]=src[18];
        for(I k=9;k>=0;k--) dst[k]=src[k];
        I *out=dst+10;
        for(I pass=0;pass<2;pass++){
            I *n=out++;
            *n=0;
            for(I j=0;j<8;j++){
                I vis=0;
                for(I k=0;k<3;k++){
                    I z=dst[k*3+2];
                    if((j&(1<<k)?-z:z)>92)vis|=1<<k;
                }
                for(I k=1;k<=4;k*=2){
                    if(j&k || !!(vis&~k)!=pass)continue;
                    I a=j,b=j+k;
                    if(x[a]>x[b]){a=j+k;b=j;}
                    /* Un bord de silhouette ne peut pas traverser une sphère intérieure.
                       Réserver le masquage aux arêtes communes à deux faces visibles. */
                    I faces=vis&~k;
                    I contour=faces && !(faces&(faces-1));
                    *out++=y[a]; *out++=y[b]; *out++=x[a]|(contour?512:0); *out++=x[b];
                    (*n)++;
                }
            }
        }
    }
}
__attribute__((section(".entree"))) void paysage(U *e,const U *liste,U *cache,const U *source,I *matrices) {
    if(matrices)developpe(matrices);
    decale(cache,source);

    const U *soleil=liste+180,*sol=soleil;
    while(*sol!=65535)sol+=2;
    sol++;
    for(I i=0;i<28;i++){
        for(I j=0;j<3600;j++) e[j]=0;
        I dxEtoiles=(I)*sol++;
        for(I k=0;k<180;k+=2){
            I x=(I)liste[k]+dxEtoiles;
            if(x<0)x+=320;
            if(x>=320)x-=320;
            U pt=liste[k+1]+x;
            e[pt>>4]|=(U)32768>>(pt&15);
        }
        for(const U *p=soleil;*p!=65535;p+=2)
            for(U pt=p[0];pt<=p[1];pt++)e[pt>>4]|=(U)32768>>(pt&15);
        while(*sol!=65535){
            U a=*sol++,b=*sol++;
            I x=a%320,y=a/320,dx=b%320-x,dy=b/320-y;
            I sx=dx<0?-1:1, sy=dy<0?-20:20;
            if(dx<0)dx=-dx;
            if(dy<0)dy=-dy;
            I err=dx-dy;
            U *p=e+(a>>4);
            U m=(U)32768>>(a&15);
            I count=dx>dy?dx:dy;
            do{
                *p|=m;
                I t=err+err;
                if(t > -dy){
                    err-=dy;
                    if(sx>0){m>>=1; if(!m){m=32768;p++;}}
                    else {m+=m; if(!m){m=1;p--;}}
                }
                if(t<dx){err+=dx;p+=sy;}
            }while(--count>=0);
        }
        sol++;
        e+=3600;
    }
}

/* Produire chaque phase de sprite une fois. Les couleurs restent indépendantes du fond. */
void decale(U *cache,const U *source){
    for(I r=5;r<=14;r++){
        for(I s=0;s<16;s++){
            const U *p=source;
            for(I y=0;y<2*r;y++){
                for(I k=0;k<5;k++){
                    unsigned long val=((unsigned long)p[0]<<16)|p[1];
                    U a=val>>(16+s),b=val>>s,c=(unsigned long)p[1]<<(16-s);
                    if(k){
                        cache[k+1]=a;
                        cache[k+7]=b;
                        cache[k+13]=c;
                    }else{
                        cache[0]=cache[1]=~a;
                        cache[6]=cache[7]=~b;
                        cache[12]=cache[13]=~c;
                    }
                    p+=2;
                }
                cache+=18;
            }
        }
        source+=20*r;
    }
}
