/* Aperçu natif des animaux : même calcul entier que la version 68000.
   apercu <faune.bin> <début> <fin> <pas> <préfixe> écrit des PPM 320 x 180
   et signale toute coordonnée sortie du cadre. Voir apercu.py. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned short U;
typedef signed short I;
typedef signed int L;
typedef struct {I x,y;} Point;
typedef struct {I x,y,z;} Sommet;
typedef struct {I sin[256];Sommet forme[6][320];} Tables;
#define S(x) (g->sin[(x)&255])
static inline I fois(I a,I b){return ((L)a*b)>>7;}
static void point(U *e,I x,I y,I c){
    if((U)x<320&&(U)y<180)for(I k=0;k<4;k++)if(c>>k&1)e[y*80+(x>>4)*4+k]|=32768U>>(x&15);
}
static void etoile(U *e,const Tables *g,I u,I v,I level){
    (void)g;
    for(I j=-2;j<=2;j++)for(I i=-2;i<=2;i++){
        I d=i*i+j*j;
        if(d<=level*1.35)point(e,u+i,v+j,d<=level*.56?6:2);
    }
    point(e,u,v,15);
}
static void trait(U *e,Point a,Point b,I plan){
    I n=abs(b.x-a.x)>abs(b.y-a.y)?abs(b.x-a.x):abs(b.y-a.y);
    for(I i=0;i<=n;i++)point(e,a.x+(n?(b.x-a.x)*i/n:0),a.y+(n?(b.y-a.y)*i/n:0),1<<plan);
}
#include "faune.h"
static U ecran[180*80+80];
static B bloc[400000];
int main(int n,char **a){
    static Tables g;
    FILE *f=fopen(a[1],"rb");
    if(n<6||!f||!fread(bloc,1,32768,f))return 1;
    fclose(f);
    for(I i=0;i<256;i++)g.sin[i]=(I)(127*__builtin_sin(i*3.14159265/128));
    for(I i=0;i<320;i++)g.forme[5][i]=(Sommet){(i%80-40)*3,(i/80-2)*12,0};
    Faune *w=(Faune *)(bloc+32768);
    prepare(bloc,w,&g);
    fprintf(stderr,"mémoire de travail : %ld octets\n",(long)((B *)(w->e[4].pts+96L*w->e[4].nh)-bloc));
    int sorties=0;
    for(int t=0;t<6000;t++){
        Vue v;I m[9];
        /* Au-delà des quatre tableaux, les deux satellites du dernier. */
        if(t>=4000)orbite(w,t%1000,t/1000-4,&v);
        else regarde(w,t/1000,t%1000,&v);
        matrice(w,&v,m);projette(w,w->e+(t<4000?t/1000:4),&v,m,w->p);
        Cadre c={320,180,0,0};
        cadre(w,w->e+(t<4000?t/1000:4),&v,m,&c);
        for(I i=0;i<w->e[t<4000?t/1000:4].nv;i++){
            Point p=w->p[i];
            if(p.x<c.x0||p.x>c.x1||p.y<c.y0||p.y>c.y1){fprintf(stderr,"hors rectangle t=%d\n",t);sorties++;break;}
            if(p.x<0||p.x>320||p.y<0||p.y>180){
                if(sorties++<12)fprintf(stderr,"hors cadre t=%d (%d,%d)\n",t,p.x,p.y);
                break;
            }
        }
    }
    fprintf(stderr,"%d images hors cadre\n",sorties);
    if(atoi(a[4])<=0)return sorties!=0;
    for(int t=atoi(a[2]);t<atoi(a[3]);t+=atoi(a[4])){
        memset(ecran,0,sizeof ecran);
        faune(ecran,&g,t,bloc);
        char nom[500];
        snprintf(nom,sizeof nom,"%s%05d.pgm",a[5],t);
        f=fopen(nom,"wb");fprintf(f,"P5\n320 180\n255\n");
        for(I y=0;y<180;y++)for(I x=0;x<320;x++){
            int c=0;
            for(I k=0;k<4;k++)c|=(ecran[y*80+(x>>4)*4+k]>>(15-(x&15))&1)<<k;
            fputc(c,f);
        }
        fclose(f);
    }
    return sorties!=0;
}
