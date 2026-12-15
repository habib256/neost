/* Horloge en VBL PAL. Les quatre plans servent aussi de couches pour les traits. */
typedef unsigned short U;
typedef signed short I;
typedef signed long L;
typedef struct { I x,y; } Point;
/* Boucles de poly.s, atteintes par un appel relatif. */
void projection(const I *,Point *,I *,const I *,const U *,I,I,I,I,I);
#include "ligne.h"
#include "sprite.h"
typedef struct {I x,y,z;} Sommet;
typedef struct {
    I sin[256],font[96][8];
    unsigned char text[24][40];
    Sommet forme[6][320];
    U ciel[94][80],tube[220][80],etoiles[5][16][56];
} Tables;
_Static_assert(__builtin_offsetof(Tables,ciel)==14528,"CIEL dans Kinetic.s");
#define S(x) (g->sin[(x)&255])
/* Contenu connu de chacune des trois pages, pour ne reprendre que les écarts. */
typedef struct {
    U *ecran;
    I scene,a,b,c,d,parite;
    I ligne[180];
} Page;
typedef struct {Page page[3];} Memoire;
/* Liste de lignes à copier, sous les 200 lignes visibles de la page en cours. */
#define LISTE(e) ((const void **)((e)+16640))
_Static_assert(sizeof(Page)==376,"PAGE dans Kinetic.s");
/* Lignes complètes : couples source, destination, puis zéro. */
void lignes(const void **);
void triples(I *,const I *,I,I);
void vide(U *,I);
/* Cube du lac : bornes d'une arête, remplissage sombre, trait sur trois plans. */
void enveloppe(I *,I *,I,I,I);
void fonce(U *,const I *,const I *,I);
void fil3(U *,Point,Point);
I torsion(const void **,I *,U *,const I *,const U *,I,I,I,I);
/* Reflet : liste des lignes à reprendre, copie directe de celles du seul cube. */
void reflet(const void **,I *,U *,const I *,I,I,I,I,I,I);
/* Rend la page et dit si la scène y est nouvelle. */
static Page *page(Memoire *m,U *e,I scene,I *neuve){
    Page *p=m->page;
    for(I i=0;i<2&&p->ecran&&p->ecran!=e;i++)p++;
    *neuve=p->ecran!=e||p->scene!=scene;
    p->ecran=e;p->scene=scene;
    return p;
}
/* Bloc de n lignes sur g groupes de seize pixels. */
static void bloc(U *e,const U *q,I n,I g){
    I saut=160-8*g;
    if(n<=0||g<=0)return;
    I compte=n-1;
    if(g==4||g==5){
        /* Largeurs courantes du cube. */
        if(g==4)__asm__ volatile("1: movem.l (%0)+,%%d0-%%d6/%%a2\n movem.l %%d0-%%d6/%%a2,(%1)\n"
            "lea 128(%0),%0\n lea 160(%1),%1\n dbra %2,1b":"+a"(q),"+a"(e),"+d"(compte)
            ::"d0","d1","d2","d3","d4","d5","d6","a2","cc","memory");
        else __asm__ volatile("1: movem.l (%0)+,%%d0-%%d6/%%a2-%%a4\n movem.l %%d0-%%d6/%%a2-%%a4,(%1)\n"
            "lea 120(%0),%0\n lea 160(%1),%1\n dbra %2,1b":"+a"(q),"+a"(e),"+d"(compte)
            ::"d0","d1","d2","d3","d4","d5","d6","a2","a3","a4","cc","memory");
        return;
    }
    __asm__ volatile("1: move.w %3,%%d0\n2: move.l (%0)+,(%1)+\n move.l (%0)+,(%1)+\n"
        "dbra %%d0,2b\n adda.w %4,%0\n adda.w %4,%1\n dbra %2,1b"
        :"+a"(q),"+a"(e),"+d"(compte):"d"((I)(g-1)),"d"(saut):"d0","cc","memory");
}
/* Le code binaire autonome ne peut pas appeler une routine à adresse absolue. */
/* Le bloc est compilé pour la taille, sauf les fonctions marquées. */
#define RAPIDE __attribute__((noinline,optimize("O2","no-tree-loop-distribute-patterns")))
static inline I fois(I a,I b){return ((L)a*b)>>7;}
static inline void pixel(U *e,I x,I y){
    e[y*80+(x>>4)*4]|=32768U>>(x&15);
}
static void trait(U *e,Point a,Point b,I plan){
    if(a.x>b.x){Point t=b;b=a;a=t;}
    if(a.x<0||b.x>=320||(U)a.y>=180||(U)b.y>=180)return;
    fil(e+plan,a,b,2);
}
static RAPIDE void texte(U *e,const Tables *g,I ligne,I y,I plan){
    for(I i=0;i<40;i++){
        const I *src=g->font[g->text[ligne][i]-32];
        unsigned char *p=(unsigned char *)(e+plan+y*80+(i>>1)*4)+(i&1);
        for(I j=0;j<8;j++,p+=160)*p=src[j];
    }
}
static inline void copie(U *p,const U *q){
    __asm__ volatile(".rept 40\nmove.l (%0)+,(%1)+\n.endr"
           :"+a"(q),"+a"(p)::"memory");
}
/* Lever de soleil. La réflexion est échantillonnée après le dessin du cube. */
static void lac(U *e,const Tables *g,I t,Memoire *mem){
    I neuve;
    Page *pg=page(mem,e,2,&neuve);
    /* a,b : lignes du cube précédent. c,d : ses colonnes de seize pixels. */
    if(neuve){
        for(I i=0;i<94;i++)copie(e+80*i,g->ciel[i]);
        vide(e+180*80,20);
        for(I i=0;i<86;i++)pg->ligne[i]=-1;
        pg->a=pg->b=0;pg->c=20;pg->d=0;
    }else bloc(e+80*pg->a+4*pg->c,g->ciel[pg->a]+4*pg->c,pg->b-pg->a,pg->d-pg->c);
    Point v[8];
    I a=t,b=t/2;
    I x=160+fois(S(t/3),87),y=51+fois(S(t/2),8);
    I r=t<100?4+t/8:16;
    Point vect[3]={{fois(S(a+64),r),fois(fois(S(a),S(b)),r)},
                   {0,fois(S(b+64),r)},
                   {fois(S(a),r),-fois(fois(S(a+64),S(b)),r)}};
    for(I i=0;i<8;i++){
        v[i]=(Point){x,y};
        for(I j=0;j<3;j++){
            I s=i&(1<<j)?1:-1;
            v[i].x+=s*vect[j].x;
            v[i].y+=s*vect[j].y;
        }
    }
    I y0=94,y1=0,x0=320,x1=0;
    for(I i=0;i<8;i++){
        if(v[i].y<y0)y0=v[i].y;
        if(v[i].y>y1)y1=v[i].y;
        if(v[i].x<x0)x0=v[i].x;
        if(v[i].x>x1)x1=v[i].x;
    }
    if(y0<0)y0=0;
    y1=y1>=93?94:y1+1;x0>>=4;x1=(x1>>4)+1;
    /* Enveloppe opaque : seules les six arêtes de la silhouette la bornent. */
    I gauche[95],droite[95];
    for(I i=y0;i<y1;i++){gauche[i]=320;droite[i]=0;}
    I z[3]={-fois(S(a),S(b+64)),S(b),fois(S(a+64),S(b+64))};
    I genre[12];
    I *q=genre;
    for(I i=0;i<8;i++)for(I j=1;j<=4;j*=2)if(i&j){
        I vues=0;
        for(I k=0;k<3;k++)if((1<<k)!=j && ((i&(1<<k))?z[k]:-z[k])>0)vues++;
        *q++=vues;
        if(vues!=1)continue;
        Point l=v[i],h=v[i-j];
        if(l.y>h.y){Point p=h;h=l;l=p;}
        I n=h.y-l.y;
        enveloppe(gauche+l.y,droite+l.y,l.x*64,n?(h.x-l.x)*64/n:0,n);
    }
    fonce(e+y0*80,gauche+y0,droite+y0,y1-y0);
    q=genre;
    for(I i=0;i<8;i++)for(I j=1;j<=4;j*=2)if(i&j){
        Point l=v[i],h=v[i-j];
        if(l.x>h.x){Point p=h;h=l;l=p;}
        if(*q++)fil3(e,l,h);
        else fil(e,l,h,2);
    }
    /* Le reflet change là où l'ancien ou le nouveau cube s'y projette. */
    I haut=y0<pg->a||neuve?y0:pg->a,bas=y1>pg->b?y1:pg->b;
    I g0=x0<pg->c?x0:pg->c,g1=x1>pg->d?x1:pg->d;
    pg->a=y0;pg->b=y1;pg->c=x0;pg->d=x1;
    reflet(LISTE(e),pg->ligne,e,g->sin,t,haut,bas,g0,g1-g0,pg->parite^=-1);
    lignes(LISTE(e));
}
/* Projection de 320 billes lumineuses. Loin : un point, près : une croix à halo. */
static inline void etoile(U *e,const Tables *g,I u,I v,I level){
        const U *q=&g->etoiles[level][u&15][0];
        U *p=e+(v-3)*80+((u-3)>>4)*4;
        __asm__ volatile(".rept 7\n"
             "move.l (%0)+,%%d0\n or.l %%d0,(%1)+\n"
             "move.l (%0)+,%%d0\n or.l %%d0,(%1)+\n"
             "move.l (%0)+,%%d0\n or.l %%d0,(%1)+\n"
             "move.l (%0)+,%%d0\n or.l %%d0,(%1)+\n"
             "lea 144(%1),%1\n.endr" :"+a"(q),"+a"(p)::"d0","memory","cc");
}
#include "faune.h"
static void morph(U *e,const Tables *g,I t,B *bloc,Memoire *mem){
    Faune *w=(Faune *)(bloc+32768L);
    if(!bloc[0])prepare(bloc,w,g);
    if(t>=1000){faune(e,g,t-1000,bloc);return;}
    I n=t/200,f=t%200,neuve;
    /* Demi-hauteur atteinte par chaque figure, halo compris. */
    static const B portee[6]={73,86,84,82,82,78},largeur[6]={14,16,18,10,16,16};
    Page *pg=page(mem,e,3,&neuve);
    if(neuve)vide(e,200);
    else efface(e+pg->a*80+(20-pg->b)*2,180-2*pg->a,pg->b);
    pg->b=largeur[n]>largeur[n+1]?largeur[n]:largeur[n+1];
    pg->a=90-(portee[n]>portee[n+1]?portee[n]:portee[n+1]);
    I k=f<114?0:f>182?128:((f-114)*128/68);
    I angle=t;
    if(t>=800){
        k=f<38?0:f<94?(f-38)*128/56:128;
        angle=f<94?32-f*32/94:0;
    }
    I sa=S(angle),ca=S(angle+64),sb=S(angle*2)>>2,cb=127-(sb*sb>>8);
    /* Produits par les six termes de la rotation, une table par axe. */
    produits(w->tx[0],ca,sa,256,2);
    produits(w->tz[0],-sa,ca,256,2);
    produits(w->ty,cb,0,256,1);
    produits(w->td,sb,0,512,1);
    const void *src=g->forme[n];
    if(k){
        produits(w->tk,k,0,512,1);
        fond(src,g->forme[n+1],w->fondu[0],w->tk);
        src=w->fondu[0];
    }
    tourne(src,w->lumieres[0],w,t>=894?96:-1);
    semis(e,w->lumieres[0],320,w);
}
static void tunnel(U *e,const Tables *g,I t,Memoire *mem){
    I neuve;
    Page *pg=page(mem,e,4,&neuve);
    if(neuve){
        vide(e+180*80,20);
        for(I y=0;y<180;y++)pg->ligne[y]=-1;
        pg->a=0;
    }
    /* La torsion est lente : une page garde une bonne part de ses lignes. */
    I base=20+(S(t/2)*14>>7);
    pg->a=torsion(LISTE(e),pg->ligne,e,g->sin,g->tube[0],t,base,pg->a,neuve?180:116);
    lignes(LISTE(e));
}
/* Transfert direct de colonnes planaires. Les déplacements constants
   dispensent de recalculer la destination pour chaque ligne. */
static inline void colonne(const unsigned char *src,unsigned char *dest){
    __asm__ volatile(
        ".set decal,0\n.rept 40\n"
        "move.l (%0)+,%%d0\n"
        "movep.l %%d0,decal(%1)\n movep.l %%d0,decal+160(%1)\n movep.l %%d0,decal+320(%1)\n"
        ".set decal,decal+480\n.endr"
        :"+&a"(src):"a"(dest):"d0","memory","cc");
}
/* Tangage. À chaque quart de tour la face du dessus devient frontale.
   La hauteur des deux projections suit le sinus et le cosinus. */
static void rangs(U *dest,const unsigned char *src,I n,I face,I t,const Tables *g){
    if(n<=0)return;
    I pas=16384/n,z=pas/2;
    for(I i=0;i<n;i++,z+=pas){
        const unsigned char *q=src+(z>>8)*56;
        U *p=dest;
        __asm__ volatile(".rept 14\nmove.l (%0)+,(%1)+\n.endr"
              :"+a"(q),"+a"(p)::"memory");
        I ligne=z>>8;
        if(face==3 && ligne>=11 && ligne<28){
            /* Oscilloscope animé dans la dalle du moniteur. */
            I pic=19+fois(S(t*5+ligne*4),5);
            if(ligne==pic||ligne==pic+1){
                dest[8]=dest[12]=dest[9]=dest[13]=65535;
                dest[10]=dest[14]=dest[11]=dest[15]=0;
            }else if(ligne==11+((t>>1)&15)){
                dest[9]|=0xaaaa;dest[13]|=0xaaaa;
            }
        }
        if(face==1 && ligne>=49){
            /* La chaussée reflète les feux en s’éloignant du bolide. */
            I r=(ligne*2-t)&15;
            if(r<3){dest[1]|=0x7fe0;dest[8]|=0x1ffc;dest[10]|=0x1ffc;}
        }
        if(face==1 && ligne>=34 && ligne<39 && (t&16)){
            dest[4]|=0xff00;dest[5]|=0xff00;dest[13]|=0xf000;
        }
        if(i==0||i==n-1){
            for(I j=0;j<28;j+=4){
                dest[j]=dest[j+1]=65535;dest[j+2]=dest[j+3]=0;
            }
        }
        dest+=80;
    }
}
/* Effacer les lignes y0 à y1 exclue d'une colonne de huit pixels. */
static void efface8(U *e,I c,I y0,I y1){
    unsigned char *p=(unsigned char *)e+160*y0+(c>>1)*8+(c&1);
    L zero=0;
    for(I n=y1-y0;n>0;n--,p+=160)__asm__ volatile("movep.l %1,0(%0)"::"a"(p),"d"(zero):"memory");
}
static void rase(U *e,I n){
    for(;n>0;n--,e+=80){
        L *p=(L *)e;
        for(I i=0;i<14;i++)*p++=0;
    }
}
static RAPIDE void souvenir(U *e,const Tables *g,I t,const unsigned char *images,Memoire *mem){
    I cycle=t%500,neuve;
    Page *pg=page(mem,e,cycle<250?5:6,&neuve);
    I a=cycle%250; a+=a*6/250; I frame=(a>>6)&3;
    I b=(128-S(64+2*(a&63)))>>2;
    I w=(S(b+64)*14+64)>>7,v=(S(b)*14+64)>>7;
    I x=21-((w+v)>>1),y=30;
    I inclinaison=S((a&63)*2);
    I d=v*inclinaison>>7,h=w*inclinaison>>7;
    /* Les étoiles latérales sont fixes et communes aux trois pages. */
    if(neuve){
        vide(e,200);
        pg->a=pg->b=0;
        for(I i=0;i<40;i++)pg->ligne[i]=0;
    }
    if(neuve)for(I i=0;i<32;i++){
        I xx=(i*41)&63,yy=(i*37)%180;
        pixel(e+(i&3),xx,yy);
        pixel(e+((i+1)&3),319-xx,179-yy);
    }
    const unsigned char *plans=images+67200L;
    if(cycle>=250){
        I bas=fois(S(b+64),120),haut=fois(S(b),120);
        I ligne=90-(haut+bas)/2,fin=ligne+(haut>0?haut:0)+(bas>0?bas:0);
        U *origine=e+ligne*80+28;
        /* Chaque rangée est opaque : n'effacer que ce qui dépasse. */
        rase(e+pg->a*80+28,(ligne<pg->b?ligne:pg->b)-pg->a);
        I reste=fin>pg->a?fin:pg->a;
        rase(e+reste*80+28,pg->b-reste);
        pg->a=ligne;pg->b=fin;
        rangs(origine,plans+((frame+1)&3)*3584,haut,(frame+1)&3,t,g);
        rangs(origine+haut*80,plans+frame*3584,bas,frame,t,g);
        return;
    }
    const unsigned char *src=images+(L)frame*16800+(L)w*(w-1)*80;
    I c0=x<pg->a||pg->b==pg->a?x:pg->a,c1=x+w+v>pg->b?x+w+v:pg->b;
    for(I c=c0;c<c1;c++)if(c<x||c>=x+w+v){
        U q=pg->ligne[c];
        if(q)efface8(e,c,q>>8,(q&255)+1);
        pg->ligne[c]=0;
    }
    pg->a=x;pg->b=x+w+v;
    I pas=w?d*256/w:0,retour=v?h*256/v:0;
    for(I j=0;j<w+v;j++){
        if(j==w)src=images+(L)((frame+1)&3)*16800+(L)v*(v-1)*80;
        I haut=j<w?((2*j+1)*pas)>>9:d-(((2*(j-w)+1)*retour)>>9);
        I fond=j<v?-(((2*j+1)*retour)>>9):(((2*(j-v)+1)*pas)>>9)-h;
        unsigned char *dest=(unsigned char *)e+160*(y+haut)+((x+j)>>1)*8+((x+j)&1);
        /* Lignes occupées par cette colonne, toit compris. */
        I ch=y+(fond<haut?fond:haut),cb=y+haut+120;
        U q=pg->ligne[x+j];
        if(q){
            efface8(e,x+j,q>>8,ch);
            efface8(e,x+j,cb+1,(q&255)+1);
        }
        pg->ligne[x+j]=ch<<8|cb;
        I face=(frame+(j>=w))&3,col=j<w?j:j-w,largeur=j<w?w:v;
        I phase=(t/4)%6;
        if(face==2 && phase && largeur>=10){
            I uv=(col*14+7)/largeur;
            colonne(images+81536L+(phase-1)*2240+uv*160,dest);
        }else colonne(src,dest);
        if(face==1){
            /* Échantillonner le reflet à des profondeurs variables sous le quai. */
            for(I r=22;r<39;r+=2){
                I l=r+(S(17*r-t*5)>>7);
                const unsigned char *source=src+l*4;
                unsigned char *cible=dest+r*480;
                __asm__ volatile("move.l (%0),%%d0\n movep.l %%d0,0(%1)\n movep.l %%d0,160(%1)\n movep.l %%d0,320(%1)"
                     ::"a"(source),"a"(cible):"d0","memory","cc");
            }
        }else if(face==3){
            /* Un éclat diagonal parcourt seulement les pixels du lettrage. */
            I r=((t*2-col*2)&63);
            if(r<39){
                for(I l=0;l<2;l++){
                    const unsigned char *q=src+4*(r+l);
                    unsigned char mask=q[0]|q[1]|q[2]|q[3];
                    for(I k=0;k<3;k++){
                        unsigned char *u=dest+(r+l)*480+k*160;
                        u[0]|=mask;u[2]|=mask;u[4]&=~mask;u[6]&=~mask;
                    }
                }
            }
        }else if(face==0){
            I r=3+((col*17+t/3)&31);
            if(S(t*5+col*41)>55){
                unsigned char *u=dest+r*480;
                u[0]|=28;u[2]|=28;u[4]&=~28;u[6]&=~28;
                u[-160]|=8;u[160]|=8;
            }
        }
        src+=160;
        /* Liseré en haut et en bas, puis reflet sur le dessus du volume. */
        L blanc=0xffff0000UL;
        __asm__ volatile("movep.l %1,0(%0)\nmovep.l %1,19200(%0)"::"a"(dest),"d"(blanc):"memory");
        if(haut>fond){
            I uv=14*j/(w+v),stride=(64/(haut-fond))*56;
            const unsigned char *toit=plans+3584+(uv>>1)*8+(uv&1);
            for(I r=haut;r>fond;r--){
                dest-=160;
                __asm__ volatile("movep.l 0(%0),%%d0\nmovep.l %%d0,0(%1)"
                  ::"a"(toit),"a"(dest):"d0","memory");
                toit+=stride;
            }
        }
        __asm__ volatile("movep.l %1,0(%0)"::"a"(dest),"d"(blanc):"memory");
    }
}
/* Points du portrait : les poser, ou remettre l'image dessous. */
static void lueurs(U *e,const Tables *g,I t,const U *pic,I pose){
    for(I j=0;j<34;j++){
        I y=3+(j*31)%73;
        if(y>=22&&y<=65)continue;
        I x=8+(j*47+t/3)%140,o=y*80+(x>>4)*4;
        U *p=e+o;
        if(pose){
            U m=32768U>>(x&15);
            if(S(t*2+j*13)>75){p[0]|=m;p[1]|=m;p[2]&=~m;p[3]&=~m;}
        }else{
            ((L *)p)[0]=((const L *)(pic+o))[0];
            ((L *)p)[1]=((const L *)(pic+o))[1];
        }
    }
    I a=(t*2)%480-50;
    if(a>=5&&a<145){
        if(pose)for(I j=0;j<5;j++){
            pixel(e+1,a,12+j);pixel(e+1,a+j-2,14);
        }else{
            I o=12*80+((a-2)>>4)*4;
            bloc(e+o,pic+o,5,2);
        }
    }
}
static void pilote(U *e,const Tables *g,I t,const U *pic,Memoire *mem){
    I neuve;
    Page *pg=page(mem,e,1,&neuve);
    if(neuve){
        for(I y=0;y<180;y++)copie(e+80*y,pic+80*y);
        vide(e+180*80,20);
    }else lueurs(e,g,pg->a,pic,0);
    pg->a=t;
    lueurs(e,g,t,pic,1);
}
/* Générique : le logo reste en place, seules trois bandes bougent. */
static void generique(U *e,const U *logo,Memoire *mem){
    I neuve;
    page(mem,e,7,&neuve);
    if(neuve){
        for(I y=0;y<180;y++)copie(e+80*y,logo+80*y);
        vide(e+180*80,20);
        return;
    }
    const void **l=LISTE(e);
    for(I y=4;y<179;y++){
        if(y==16)y=146;
        if(y==154)y=174;
        *l++=logo+80*y;*l++=e+80*y;
    }
    *l=0;
    lignes(LISTE(e));
}
static RAPIDE void etincelles(U *e,I t){
    for(I i=0;i<64;i++){
        I x=(t*(1+(i&3))+i*123)%320;
        pixel(e+3,x,4+(i*43)%12);
        pixel(e+1,319-x,174+i%5);
    }
}
__attribute__((section(".entree"))) void spectacle(U *e,I t,const Tables *g,const U *pic,const unsigned char *images,Memoire *mem){
    if(t>=21800){t-=21800;faune(e,g,3000+(t<999?t:999),(B *)images);return;}
    if(t>=7274)t-=3024;
    if(t<750||t>=16568){
        I n=t<750?t/250:3+(t-16568)/112;
        if(t>=750)generique(e,(const U *)images,mem);
        texte(e,g,n,146,0);
        etincelles(e,t);
    }else if(t<4250)lac(e,g,t-3000,mem);
    else if(t<5250)pilote(e,g,t-4250,pic,mem);
    else if(t<9250){
        morph(e,g,t-5250,(B *)images,mem);
    }
    else if(t<10500)tunnel(e,g,t-9250,mem);
    else souvenir(e,g,t-14500,images,mem);
}
