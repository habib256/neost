/* Déroulement vertical. Le cache de la corniche devient une bande de 512
   lignes et un atlas de 32 motifs, avec huit décalages et masque de détourage. */
typedef unsigned short U;
typedef signed short I;
typedef unsigned long L;
/* Masques sur deux mots identiques. haut, bas : lignes utiles. seul : un groupe suffit. */
typedef struct {U sol[512][80]; U atlas[32][8][16][12]; I haut[32],bas[32],seul[32][8];} Cache;
typedef struct {unsigned char map[32][20]; U tuile[56][16][4];} Source;
void transfert(const U *,U *,I);
static void init(Cache *m,const Source *s){
    for(I i=0;i<32;i++)for(I j=0;j<20;j++){
        const U *a=s->tuile[s->map[i][j]][0];
        U *p=m->sol[16*i]+j*4;
        for(I y=0;y<16;y++,p+=80){
            __asm__ volatile("move.l (%0)+,(%1)\nmove.l (%0)+,4(%1)":"+a"(a):"a"(p):"memory");
        }
    }
    for(I k=0;k<32;k++)for(I b=0;b<8;b++)for(I y=0;y<16;y++){
        U *p=m->atlas[k][b][y];
        L v=0;
        for(I i=0;i<4;i++){
            L t=(L)s->tuile[24+k][y][i]<<(16-b*2);
            p[i+2]=t>>16;p[i+8]=t;v|=t;
        }
        p[0]=p[1]=~(v>>16);p[6]=p[7]=~v;
    }
    for(I k=0;k<32;k++){
        I h=16,l=0;
        for(I b=0;b<8;b++){
            I seul=1;
            for(I y=0;y<16;y++){
                const U *p=m->atlas[k][b][y];
                if(p[0]!=65535||p[6]!=65535){if(y<h)h=y;l=y+1;}
                if(p[6]!=65535)seul=0;
            }
            m->seul[k][b]=seul;
        }
        m->haut[k]=h;m->bas[k]=l;
    }
}
static void objet(U *e,Cache *m,I k,I x,I y){
    if(x<0||x>=304||y<=-16||y>=180)return;
    I top=m->haut[k],n=m->bas[k];
    if(top+y<0)top=-y;
    if(n+y>180)n=180-y;
    if(n<=top)return;
    U *p=e+(y+top)*80+(x>>4)*4;
    x=(x>>1)&7;
    const U *a=m->atlas[k][x][top];
    I r=n-top-1;
#define MOITIE "move.l (%0)+,%%d0\n move.l (%1),%%d1\n and.l %%d0,%%d1\n or.l (%0)+,%%d1\n move.l %%d1,(%1)+\n" \
      "move.l (%1),%%d1\n and.l %%d0,%%d1\n or.l (%0)+,%%d1\n move.l %%d1,(%1)+\n"
    if(m->seul[k][x])__asm__ volatile("1:\n" MOITIE "lea 12(%0),%0\n lea 152(%1),%1\n dbra %2,1b"
        :"+a"(a),"+a"(p),"+d"(r)::"d0","d1","memory","cc");
    else __asm__ volatile("1:\n" MOITIE MOITIE "lea 144(%1),%1\n dbra %2,1b"
        :"+a"(a),"+a"(p),"+d"(r)::"d0","d1","memory","cc");
}
#define S(a) sin[(a)&255]
#define B(k,x,y) objet(e,m,k,x,y)
/* Les trajectoires sont échantillonnées à la date du tir. Un projectile
   déjà lancé ne suit plus son émetteur. Coordonnées au centre du motif. */
typedef struct {I x,y;} Pos;
static Pos pilote(const I *sin,I t){
    Pos p={160+(S(2*t)*5>>3)+(S(3*t)>>3),149+(S(3*t)>>4)};
    if(t>1098)p.y-=(t-1098)*4;
    return p;
}
static Pos patrouille(const I *sin,I vague,I j,I u){
    I signe=(j&1)?1:-1;
    Pos p;
    if(vague==0){
        /* File sinueuse qui se déploie sur les deux ailes. */
        p.x=160+(S(3*u+24*j)*5>>3)+signe*20;
        p.y=u-8;
    }else if(vague==1){
        /* Deux escadrilles se croisent en ciseaux. */
        p.x=160+signe*(137-u*2);
        p.y=23+u/2+(S(3*u+32*j)>>3);
    }else if(vague==2){
        /* Orbite elliptique autour du cratère. */
        I a=u*2+j*37;
        p.x=160+(S(a)*7>>3);
        p.y=61+(S(a+64)*5>>4);
    }else{
        /* Plongeon, ressource et retour par les flancs. */
        p.x=160+signe*(96-(S(2*u)>>1))+(S(j*47)>>3);
        p.y=4+(S(u+2)*7>>3);
    }
    return p;
}
static Pos amiral(const I *sin,I u){
    if(u>299)u=299;
    Pos p={160+(S(2*u)>>1)+(S(3*u)>>3),u<84?u-22:60+(S(u*3)>>3)};
    return p;
}
#define T(k,x,y) B(k,(x)-8,(y)-8)
static void choc(U *e,Cache *m,const I *sin,Pos p,I age,I style){
    if(age<0||age>=21)return;
    if(age<4)T(30,p.x,p.y);
    else if(age<20)T(6+((age-4)>>2),p.x,p.y);
    if(age<3)return;
    for(I i=0;i<5;i++){
        I a=i*51+style*29,r=age+((i&1)?age/2:0);
        I x=p.x+(S(a)*r>>7),y=p.y+(S(a+64)*r>>7)+age*age/64;
        T(age<10&&i%2==0?7:28+(style&1),x,y);
    }
}
static void salve(U *e,Cache *m,const I *sin,I t){
    I vague=t/192,a=t%192;
    for(I j=0;j<7;j++){
        I age=a-j*12,hit=96;
        if(age<0)continue;
        Pos p=patrouille(sin,vague,j,age<hit?age:hit);
        if(age<hit)T(vague==2?31:4+((vague+j)&1),p.x,p.y);
        else choc(e,m,sin,p,age-hit,j+vague);
        /* Départ, trajet et point d'impact du contre-tir de l'intercepteur. */
        if(age>=hit-16&&age<hit){
            Pos cible=patrouille(sin,vague,j,hit),depart=pilote(sin,t-age+hit-16);
            I r=age-hit+16;
            T((vague&1)?27:24,depart.x+((cible.x-depart.x)*r>>4),
              depart.y-12+((cible.y-depart.y+12)*r>>4));
        }
        I r=age-41;
        if(r<0||r>=70)continue;
        Pos f=patrouille(sin,vague,j,41);
        I dx=pilote(sin,t-r).x-f.x;
        if(vague==0)T(11,f.x+dx*r/48,f.y+6+r*2);
        if(vague==1)for(I k=-1;k<=1;k++)T(26,f.x+k*r,f.y+5+r*3);
        if(vague==2)T(25,f.x+(S(4*r+j*32)>>2),f.y+6+r*2);
        if(vague==3)for(I k=-1;k<=1;k+=2)T(11,f.x+dx*r/48+k*r/2,f.y+6+r*2);
    }
}
static void final(U *e,Cache *m,const I *sin,I t){
    I a=t-768;
    Pos b=amiral(sin,a);
    if(a<315)for(I j=0;j<12;j++)
        B(12+j,b.x-32+16*(j&3),b.y-24+16*(j>>2));
    /* Rafales en éventail puis spirale, depuis la position de départ. */
    for(I i=0;i<8;i++){
        I tir=56+i*32,r=a-tir;
        if(r<0||r>66)continue;
        Pos f=amiral(sin,tir);
        if(i<4){
            for(I j=-2;j<=2;j++)T(26,f.x+j*r,f.y+19+2*r);
        }else for(I j=0;j<10;j++){
            I angle=j*256/10+i*23;
            T(j&1?25:11,f.x+(S(angle)*r>>6),f.y+(S(angle+64)*r>>6));
        }
    }
    if(a>=60&&a<305){
        I r=a%12;
        Pos u=pilote(sin,t-r),v=amiral(sin,a-r+12);
        for(I i=-1;i<=1;i+=2)
            T(27,u.x+i*8+(v.x+i*9-u.x)*r/12,u.y-12+(v.y+24-u.y)*r/12);
        if(r<5)T(30,b.x+((a/12)&1?17:-17),b.y+9);
    }
    if(a>=266)for(I i=0;i<12;i++){
        I age=a-266-i*6;
        if(age<0||age>=21)continue;
        Pos f=amiral(sin,a-age);
        f.x+=S(i*79)>>2;f.y+=S(i*45)>>3;
        choc(e,m,sin,f,age,i);
    }
    if(a>=312&&a<353){
        I r=(a-312)*2;
        for(I i=0;i<12;i++){
            I theta=i*256/12;
            T(r<22?7:28,b.x+(S(theta)*r>>7),b.y+(S(theta+64)*r>>7));
        }
    }
}
__attribute__((section(".entree"))) void arcade(U *e,I t,const I *sin,Cache *m,const Source *s){
    if(t<0){init(m,s);return;}
    /* L'anneau se recopie en deux morceaux contigus au plus. */
    I ligne=(-2*t)&511,avant=512-ligne;
    if(avant>180)avant=180;
    transfert(m->sol[ligne],e,avant);
    if(avant<180)transfert(m->sol[0],e+avant*80,180-avant);
    if(t<768)salve(e,m,sin,t);
    else final(e,m,sin,t);
    Pos p=pilote(sin,t);
    for(I i=0;i<3;i++){
        I r=(t+6*i)%18;
        Pos f=pilote(sin,t-r);
        if(t<1080)T(10,f.x,f.y-14-r*7);
    }
    for(I i=0;i<4;i++)B(i,p.x-16+16*(i&1),p.y-16+16*(i>>1));
}
