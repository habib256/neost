/* Simulation 68000 en virgule fixe. Coordonnées monde en 1/64, axes du cube en 1/256.
   Matrices du repère mobile tabulées, positions des billes intégrées sur l'Atari. */
typedef signed short I;
typedef unsigned short U;
typedef signed long L;
typedef unsigned long UL;
typedef struct { I p[3],v[3]; } Bille;
typedef struct { I x,y; } Point;
enum { N=12, Demi=56, Oeil=155, Focale=109 };
static inline I quotient(L a,I b) {
    __asm__("divs.w %1,%0":"+d"(a):"d"(b));
    return (I)a;
}
static inline L produit(I a,I b){
    L v=a;
    __asm__("muls.w %1,%0":"+d"(v):"d"(b));
    return v;
}
static inline L dot(const I *x,const I *y){
    return produit(x[0],y[0])+produit(x[1],y[1])+produit(x[2],y[2]);
}
static inline Point projection(const I *p){
    I d=Oeil*64+p[2];
    return (Point){160+quotient((L)p[0]*Focale,d),90+quotient((L)p[1]*Focale,d)};
}
static void physique(Bille *b,const I *axes,const I *avant);
static __attribute__((noinline)) void fil(U *e,Point a,Point b,I proche);
static void bille(U *e,const U *formes,const I *p,I centre,I rayon);

/* Seule entrée du bloc indépendant de son adresse, convention C de GCC. */
__attribute__((section(".entree")))
void cube(U *e,Bille *b,const I *axes,const I *avant,const U *formes){
    I ordre[N];
    physique(b,axes,avant);
    /* Les douze arêtes sont triées par visibilité dès la compilation. */
    const U *liste=(const U *)(axes+10);
    for(I passe=0;passe<=1;passe++){
        I compte=*liste++;
        while(compte--){
            U d=*liste++,f=*liste++;
            Point a={*liste++,d},b={*liste++,f};
            if(a.x&512){a.x-=512;fil(e,a,b,2);}
            else fil(e,a,b,passe);
        }
        if(passe)break;
        for(I i=0;i<N;i++){
            I j=i;
            while(j && b[ordre[j-1]].p[2]<b[i].p[2]){ordre[j]=ordre[j-1]; j--;}
            ordre[j]=i;
        }
        for(I i=0;i<N;i++) bille(e,formes,b[ordre[i]].p,(signed char)axes[9],10+2*(ordre[i]&1));
    }
}

static void physique(Bille *b,const I *axes,const I *avant){
    for(I i=0;i<N;i++){
        I *p=b[i].p,*v=b[i].v;
        /* Force d'inertie opposée à l'accélération du centre, sans
           dériver les coordonnées arrondies au pixel. */
        v[0]+=axes[9]>>8;
        v[1]+=10;
        for(I k=0;k<3;k++) p[k]+=v[k];
    }
    /* Six sphères de rayon 10 et six de rayon 12. Les grosses ont deux fois
       la masse des petites. Répartir déplacement et choc selon les masses inverses. */
    for(I i=0;i<N;i++) for(I j=i+1;j<N;j++){
        I n[3],rel[3];
        
        /* Éliminer les paires distantes avant les trois multiplications. */
        n[0]=b[j].p[0]-b[i].p[0];
        if((U)(n[0]+1536)>=3072) continue;
        n[1]=b[j].p[1]-b[i].p[1];
        if((U)(n[1]+1536)>=3072) continue;
        n[2]=b[j].p[2]-b[i].p[2];
        if((U)(n[2]+1536)>=3072) continue;
        for(I k=0;k<3;k++) n[k]>>=4;
        L r2=dot(n,n);
        I diam=80+8*((i&1)+(j&1));
        I diam2=diam*diam;
        if(!r2 || r2>=diam2) continue;
        I part=128+43*((j&1)-(i&1));
        for(I k=0;k<3;k++) rel[k]=b[i].v[k]-b[j].v[k];
        L approche=dot(rel,n);
        I impulsion=0;
        if(approche>0){
            /* Une division pour le vecteur entier, avec six bits fractionnaires. */
            I norme=(I)r2;
            if(norme<64)norme=64;
            impulsion=quotient(approche*64,norme);
            impulsion+=impulsion>>1;
        }
        I sep=quotient((diam2-r2)*4,diam);
        for(I k=0;k<3;k++){
            I d=produit(n[k],sep)>>5;
            I di=(produit(d,part)+128)>>8;
            b[i].p[k]-=di; b[j].p[k]+=d-di;
            if(approche>0){
                I dv=(produit(n[k],impulsion)+32)>>6;
                I vi=(produit(dv,part)+128)>>8;
                b[i].v[k]-=vi; b[j].v[k]+=dv-vi;
            }
        }
    }
    for(I i=0;i<N;i++){
        I *p=b[i].p,*v=b[i].v;
        I limite=(Demi-10-2*(i&1))*64;
        for(I j=0;j<9;j+=3){
            const I *n=axes+j;
            I q=dot(p,n)>>8;
            if(q>=-limite && q<=limite) continue;
            I dep=q>0?q-limite:q+limite;
            /* Vitesse normale de la paroi obtenue par différence des deux orientations.
               L'impulsion se calcule dans son repère, uniquement en cas de contact. */
            I mur=(dot(p,avant+j)>>8)-q;
            I vitesse=(dot(v,n)>>8)-mur;
            if((q>0)!=(vitesse>0)) vitesse=0;
            I choc=vitesse+((produit(vitesse,104))>>8);
            for(I k=0;k<3;k++){
                p[k]-=(produit(dep,n[k])+128)>>8;
                v[k]-=(produit(choc,n[k])+128)>>8;
            }
        }
    }
}

#include "ligne.h"
#include "sprite.h"
static void bille(U *e,const U *formes,const I *p,I centre,I rayon){
    Point pos=projection(p);
    pos.x+=centre;
    I r=quotient((L)rayon*Focale*64,Oeil*64+p[2]);
    if(r<5)r=5;
    if(r>14)r=14;
    sprite(e,formes,pos,r);
}
