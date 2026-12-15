/* Animaux en polygones pleins. Le bloc compact de faune3d.py est développé une
   fois en mémoire libre : miroirs, 32 poses interpolées, trames et tables. */
typedef unsigned long UL;
typedef unsigned char B;
typedef struct {U off,pad,m0,m1;} Bord;
/* Sommets en décalages d'octets dans les tables de points et de profondeurs. */
typedef struct {U s[4];B mat,revers,drapeaux;signed char biais;} Face;
typedef struct {
    I nv,nf,nh,ns,plein,reserve;
    const Face *faces;
    const B *normales,*lum;
    const signed char *boites;
    I *pts;
    U *motifs;
} Espece;
/* Paramètres de l'image, lus par poly.s. */
typedef struct {
    U *ecran;
    const Face *faces;
    const B *normales;
    const signed char *directions;
    const U *motifs;
    I nf,front,lumiere[3],haut,bas,reserve;
} Tableau;
typedef struct {
    Tableau t;
    I sinus[1280],inverse[182];
    U rec[1024];
    Bord bord[321];
    Espece e[5];
    /* Zone de travail de l'image courante. */
    Point p[240],q[240];
    I z[240][2],gauche[182],droite[182];
    I tete[128],suivant[201],reserve;
    /* Lignes à effacer dans chacune des trois pages. */
    struct {U *ecran;I n,nr;struct {I x,y,l,h;} zones[3],tirets[10];} pages[3];
    /* Lumières : halos compilés, tables de produits et liste à tracer. */
    U *semis;
    I saut[5][16],rangee[180],niveau[512];
    I tx[256][2],tz[256][2],ty[256],td[512],tk[512];
    I lumieres[320][3],fondu[320][3];
    I prod[3][256][4];
} Faune;
/* Rotation, distance et position à l'écran, en fonction de l'horloge. */
typedef struct {
    I lacet,tangage,roulis,distance,x,y,pose;
} Vue;
enum {POINT=1,DOUBLE=2,TRAIT=4};
#define SIN(a) (w->sinus[(a)&1023])
#define COS(a) (w->sinus[((a)&1023)+256])
static inline I mul14(I a,I b){return ((L)a*b)>>14;}
/* Quotient de seize bits : DIVS suffit et libgcc reste hors du bloc déplaçable. */
static inline I quot(L a,I b){
#ifdef __m68k__
    __asm__("divs.w %1,%0":"+d"(a):"d"(b):"cc");
    return a;
#else
    return a/b;
#endif
}
static inline I borne(I v,I a,I b){return v<a?a:v>b?b:v;}

static void prepare(B *bloc,Faune *w,const Tables *g){
    const B *s=bloc+2;
    signed char *libre=(signed char *)(w+1);
    for(I i=0;i<=256;i++,s+=2){
        I v=s[0]<<8|s[1];
        w->sinus[i]=w->sinus[512-i]=w->sinus[1024+(i&255)]=v;
        w->sinus[512+i]=-v;
        if(i)w->sinus[1024-i]=-v;
    }
    w->sinus[1024]=0;
    for(I i=0;i<1024;i++){
        U d=i<8?16:2*i;
        w->rec[i]=quot(204800L,d);
    }
    w->inverse[0]=0;
    for(I i=1;i<182;i++)w->inverse[i]=i<3?32767:quot(65536L,i);
    for(I x=0;x<=320;x++){
        Bord *b=w->bord+x;
        b->off=(x>>4)*8;b->pad=0;
        b->m0=b->m1=~(65535U>>(x&15));
    }
    w->t.directions=(const signed char *)s;
    for(I i=0;i<3;i++)w->pages[i].ecran=0;
    s+=768;
    for(I n=0;n<5;n++){
        Espece *e=w->e+n;
        e->boites=(const signed char *)s;s+=96;
        I nh=s[1],ns=s[2],nm=s[5];
        e->nv=s[0];e->nf=s[3];e->plein=s[4];
        s+=6;
        Face *fa=(Face *)libre;
        e->faces=fa;
        for(I i=0;i<e->nf;i++,fa++){
            for(I k=0;k<4;k++)fa->s[k]=4**s++;
            fa->mat=*s++;fa->revers=*s++;fa->drapeaux=*s++;fa->biais=*s++;
        }
        libre=(signed char *)fa;
        /* Seize éclairements par matière, tramés entre deux encres voisines. */
        U *m=(U *)libre;
        e->motifs=m;
        for(I i=0;i<nm;i++,s+=8){
            I teintes=2*(s[0]-1);
            for(I c=0;c<16;c++){
                I k=(2*c*teintes+15)/30;
                I a=s[1+(k>>1)],b=s[1+((k+1)>>1)];
                U t=0xaaaa;
                for(I l=0;l<2;l++,t=~t)for(I p=0;p<4;p++)
                    *m++=((a>>p&1)?t:0)|((b>>p&1)?(U)~t:0);
            }
        }
        e->pts=(I *)m;
        I pas=3*nh;
        e->nh=nh;e->ns=ns;
        for(I i=0;i<nh;i++)for(I c=0;c<3;c++){
            I *d=e->pts+3*i+c,*debut=d;
            I v=0,avant=0;
            for(I p=0;p<16;p++){
                v=(signed char)(v+*s++);
                if(p){d[0]=((v+avant)>>1)*8;d+=pas;}
                d[0]=v*8;d+=pas;
                avant=v;
            }
            d[0]=((v+(debut[0]>>3))>>1)*8;
        }
        libre=(signed char *)(e->pts+(L)32*pas);
        e->normales=s;s+=16*e->nf;
        e->lum=s;s+=960;
    }
#ifdef __m68k__
    /* Un halo devient une suite de ORI vers l'écran, sans mot nul. */
    U *c=(U *)libre;
    w->semis=c;
    for(I n=0;n<5;n++)for(I x=0;x<16;x++){
        const U *q=&g->etoiles[n][x][0];
        w->saut[n][x]=(I)((c-w->semis)*2);
        for(I r=-3;r<4;r++)for(I k=0;k<8;k+=2,q+=2){
            I d=r*160+k*2;
            if(q[0]&&q[1]){*c++=0x00a9;*c++=q[0];*c++=q[1];*c++=d;}
            else if(q[0]){*c++=0x0069;*c++=q[0];*c++=d;}
            else if(q[1]){*c++=0x0069;*c++=q[1];*c++=d+2;}
        }
        *c++=0x4e75;
    }
#endif
    for(I i=0;i<180;i++)w->rangee[i]=(i+4)*160;
    /* Taille du halo selon la profondeur, déjà multipliée pour la table saut. */
    for(I i=0;i<512;i++){
        I p=i-256;
        w->niveau[i]=32*(p< -38?0:p< -10?1:p<18?2:p<48?3:4);
    }
    bloc[0]=1;
}

/* Chorégraphie. f va de 0 à 999, soit vingt secondes par animal. */
static void regarde(const Faune *w,I n,I f,Vue *v){
    if(n==0){
        /* Vol battu de face, plané dos puis ventre, départ vers le couchant. */
        I plane=borne(f-400,0,340);
        v->pose=(f<400?f*2/3+6:f<740?16+(SIN(f*12)>>14):(f-740)*2/3+16)&31;
        v->lacet=330+(I)((L)f*9>>4);
        v->roulis=plane?mul14(SIN(quot((L)plane*1024,340)),150):0;
        v->tangage=40+mul14(SIN(f+200),110);
        v->distance=760-mul14(SIN(borne(f,0,1000)/2),170);
        v->x=160+mul14(SIN(f*2),24);
        v->y=97+mul14(SIN(f*3+300),5);
    }else if(n==1){
        /* Trois quarts face, profil au ras du sol, puis éloignement. */
        v->pose=(f*2/3)&31;
        v->lacet=f<250?-190+quot((L)f*f>>2,82):f<520?0:quot((L)(f-520)*150,480);
        if(f>=250&&f<520)v->lacet=mul14(SIN((f-250)*2),10);
        I loin=borne(f-560,0,440);
        v->distance=560-mul14(SIN(borne(f,0,512)),40)+loin+(loin>>2);
        v->roulis=0;v->tangage=15;
        v->x=160-mul14(SIN(f),12);
        v->y=60+19000/v->distance;
    }else if(n==2){
        /* Spirale resserrée vers la caméra, deux tours sur soi. */
        I r=borne(900-f,0,900)/9;
        v->pose=(f*3/4)&31;
        v->distance=560+quot((L)r*r,13);
        v->lacet=200+f+(f>>1);
        v->roulis=mul14(SIN(f*3),70);
        v->tangage=150+mul14(SIN(f*2),150);
        v->x=160+mul14(COS(f*3),r);
        v->y=96+mul14(SIN(f*3),r*3>>3);
    }else{
        /* Quatre métamorphoses, une pause sur chaque figure, puis la dalle de face. */
        I g=borne(f-190,0,480),i=g/120,h=borne(g-i*120,0,56);
        static const B cles[5]={0,8,16,24,30};
        v->pose=cles[i]+(i<4?(cles[i+1]-cles[i])*h/56:0);
        I reste=borne(730-f,0,730);
        v->lacet=768+reste+(reste>>1)+mul14(SIN(f*3),30);
        v->roulis=mul14(SIN(reste*2),110);
        v->tangage=20+mul14(SIN(reste),130);
        v->distance=530+mul14(COS(f*2),20);
        v->x=160+mul14(SIN(reste),34);
        v->y=90+mul14(SIN(f*5),5);
    }
}
static void matrice(const Faune *w,const Vue *v,I *m){
    I sy=SIN(v->lacet),cy=COS(v->lacet),sx=SIN(v->tangage),cx=COS(v->tangage);
    I sz=SIN(v->roulis),cz=COS(v->roulis);
    /* Roulis dans l'axe du corps, lacet, puis inclinaison de la caméra. */
    I a[9]={cy,-mul14(sy,sz),-mul14(sy,cz),
            0,cz,-sz,
            sy,mul14(cy,sz),mul14(cy,cz)};
    for(I i=0;i<3;i++){
        m[i]=(a[i]+64)>>7;
        m[3+i]=(mul14(a[3+i],cx)-mul14(a[6+i],sx)+64)>>7;
        m[6+i]=(mul14(a[3+i],sx)+mul14(a[6+i],cx)+64)>>7;
    }
}
/* Les ns premiers sommets ont un reflet en z, rangé nh places plus loin.
   Les deux partagent leurs produits en x et y. */
static void projette(Faune *w,const Espece *e,const Vue *v,const I *m,Point *p){
    const I *s=e->pts+v->pose*(3*e->nh);
#ifdef __m68k__
    /* Produits limités à l'étendue de la pose sur chaque axe. */
    const signed char *b=e->boites+(v->pose>>1)*6,*d=e->boites+((v->pose+1)>>1&15)*6;
    if(e->nh<9){
        /* Trop peu de sommets pour remplir les tables : les seules cases lues. */
        const I *q=s;
        for(I k=0;k<e->nh;k++)for(I i=0;i<3;i++){
            I c=*q++;
            I *r=(I *)((B *)w->prod[i][128]+c);
            c>>=3;
            r[0]=c*m[i];r[1]=c*m[3+i];r[2]=c*m[6+i];
        }
    }else for(I i=0;i<3;i++){
        I a=b[2*i]<d[2*i]?b[2*i]:d[2*i],o=b[2*i+1]>d[2*i+1]?b[2*i+1]:d[2*i+1];
        triples(w->prod[i][a+128],m+i,a,o-a+1);
    }
    projection(s,p,w->z[0],w->prod[1][128],w->rec,e->ns,v->distance,v->x,v->y,e->nh);
#else
    for(I i=0;i<e->nh;i++,s+=3)for(I k=0;k<(i<e->ns?2:1);k++){
        I a=s[0]>>3,b=s[1]>>3,c=k?-(s[2]>>3):s[2]>>3,j=k?i+e->nh:i;
        I x=a*m[0]+b*m[1]+c*m[2];
        I y=a*m[3]+b*m[4]+c*m[5];
        I z=a*m[6]+b*m[7]+c*m[8];
        w->z[j][0]=z>>2;
        U r=w->rec[((z>>7)+v->distance)>>1];
        p[j].x=v->x+(((int)x*r)>>16);
        p[j].y=v->y+(((int)y*r)>>16);
    }
#endif
}
#ifdef __m68k__
/* poly.s lit la zone de travail par des décalages que compile.sh extrait d'ici. */
void facettes(Faune *);
void efface(U *,I,I);
#else
/* Bord d'un polygone. Deux faces voisines suivent exactement la même arête. */
static void arete(const Faune *w,Point a,Point b,I *cote){
    I h=b.y-a.y;
    int x=a.x*65536+0x8000,pas=(L)(b.x-a.x)*w->inverse[h];
    cote+=a.y;
    while(h--){*cote++=x>>16;x+=pas;}
}
static void facette(U *e,Faune *w,const Face *f,I envers,const U *motif){
    I *bas=envers?w->gauche:w->droite,*haut=envers?w->droite:w->gauche;
    I y0=180,y1=0;
    Point a=w->p[f->s[3]>>2];
    for(I i=0;i<4;i++){
        Point b=w->p[f->s[i]>>2];
        if(b.y<y0)y0=b.y;
        if(b.y>y1)y1=b.y;
        if(a.y<b.y)arete(w,a,b,bas);
        else if(a.y>b.y)arete(w,b,a,haut);
        a=b;
    }
    for(I y=y0;y<y1;y++)for(I x=w->gauche[y];x<w->droite[y];x++)for(I k=0;k<4;k++){
        U b=32768U>>(x&15),*q=e+y*80+(x>>4)*4+k;
        *q=(*q&~b)|(motif[(y&1)*4+k]&b);
    }
}
#endif
#ifdef __m68k__
void semis(U *,const I *,I,const Faune *);
void tourne(const void *,I *,const Faune *,I);
void fond(const void *,const void *,I *,const I *);
void aretes(const B *,const Point *,I *,const I *,I,I);
void melange(I *,const I *,I);
void produits(I *,I,I,I,I);
#endif
#ifndef __m68k__
static void facettes(Faune *w){
    const Tableau *t=&w->t;
    const Point *p=w->p;
    for(I i=0;i<128;i++)w->tete[i]=0;
    const Face *f=t->faces;
#define Z(k) w->z[f->s[k]>>2][0]
    /* Éliminer les faces cachées avant le tri. Une face vue à l'envers est
       chaînée par son numéro négatif. */
    for(I i=1;i<=t->nf;i++,f++){
        Point a=p[f->s[0]>>2],b=p[f->s[1]>>2],c=p[f->s[2]>>2],d=p[f->s[3]>>2];
        if(a.x>t->front)continue;
        L aire=(L)(c.x-a.x)*(d.y-b.y)-(L)(c.y-a.y)*(d.x-b.x);
        /* Deux fois la surface : moins de quatre pixels ne se voient pas. */
        if((aire<8&&aire>-8)||(aire<0&&!f->drapeaux))continue;
        I k=borne(64+((I)(Z(0)+Z(1)+Z(2)+Z(3))>>8)+f->biais,0,127);
        w->suivant[i]=w->tete[k];
        w->tete[k]=aire<0?-i:i;
    }
    for(I k=127;k>=0;k--)for(I j=w->tete[k],i;j;j=w->suivant[i]){
        i=j<0?-j:j;
        f=t->faces+i-1;
        const signed char *o=t->directions+3*t->normales[(i-1)*16];
        I eclat=o[0]*t->lumiere[0]+o[1]*t->lumiere[1]+o[2]*t->lumiere[2];
        if(j<0)eclat=-eclat;
        eclat=borne(5+(eclat>>9),0,15);
        facette(t->ecran,w,f,j<0,t->motifs+128*(j<0?f->revers:f->mat)+8*eclat);
    }
}
static void efface(U *e,I h,I l){
    for(;h>0;h--,e+=80)for(I i=0;i<l*4;i++)e[i]=0;
}
#endif
/* Rectangle d'écran de l'objet, en lignes et en groupes de seize pixels. La boîte
   de la pose est projetée à sa profondeur la plus proche, donc par excès. */
typedef struct {I x0,y0,x1,y1;} Cadre;
static void cadre(const Faune *w,const Espece *s,const Vue *v,const I *m,Cadre *c){
    const signed char *b=s->boites+(v->pose>>1)*6,*d=s->boites+((v->pose+1)>>1&15)*6;
    I o[3],r[3],x=0,y=0,hx=0,hy=0,hz=0,z=0;
    for(I i=0;i<3;i++){
        I a=b[2*i]<d[2*i]?b[2*i]:d[2*i],e=b[2*i+1]>d[2*i+1]?b[2*i+1]:d[2*i+1];
        o[i]=(a+e)>>1;r[i]=((e-a)>>1)+1;
        I p=m[i],q=m[3+i],u=m[6+i];
        x+=o[i]*p;y+=o[i]*q;z+=o[i]*u;
        hx+=r[i]*(p<0?-p:p);hy+=r[i]*(q<0?-q:q);hz+=r[i]*(u<0?-u:u);
    }
    I k=w->rec[(((z-hz)>>7)+v->distance)>>1];
    /* L'écart entre profondeurs extrêmes s'applique aussi au centre. */
    I k2=w->rec[(((z+hz)>>7)+v->distance)>>1];
    I xa=((L)x*k)>>16,xb=((L)x*k2)>>16,ya=((L)y*k)>>16,yb=((L)y*k2)>>16;
    hx=((L)hx*k)>>16;hy=((L)hy*k)>>16;
    I g=v->x+(xa<xb?xa:xb)-hx-2,dr=v->x+(xa>xb?xa:xb)+hx+4;
    I h=v->y+(ya<yb?ya:yb)-hy-2,ba=v->y+(ya>yb?ya:yb)+hy+4;
    if(g<c->x0)c->x0=g;
    if(dr>c->x1)c->x1=dr;
    if(h<c->y0)c->y0=h;
    if(ba>c->y1)c->y1=ba;
}
/* Filets d'air, touffes du sol ou poussières, déplacés vers l'arrière. */
static void souffle(U *e,Faune *w,const Vue *v,const I *m,I n,I f,I j){
    I vitesse=n<2?5:1,l=n>1?3:26;
    for(I i=0;i<10;i++){
        I x=((i*205-f*vitesse)&1023)-512;
        I y=n==1?60:((i*89)&255)-128;
        I z=((i*331)&511)-256;
        /* Au pas de quatre unités, les sommes de produits tiennent sur un mot. */
        x>>=2;y>>=2;z>>=2;
        I d=((I)(x*m[6]+y*m[7]+z*m[8])>>5)+v->distance;
        if(d<160||d>2040)continue;
        U r=w->rec[d>>1];
        I u=(I)(x*m[0]+y*m[1]+z*m[2])>>5;
        I h=(I)(x*m[3]+y*m[4]+z*m[5])>>5;
        Point a,b;
        a.x=v->x+(((L)u*(I)r)>>9);
        a.y=v->y+(((L)h*(I)r)>>9);
        if((U)a.x>319||(U)a.y>179)continue;
        b.x=a.x+(((L)(I)(l*m[0])*(I)r)>>16);
        b.y=a.y+(((L)(I)(l*m[3])*(I)r)>>16);
        if((U)b.x>319||(U)b.y>179)continue;
        /* Noter l'emplacement : il s'effacera seul, sans élargir le rectangle. */
        I k=w->pages[j].n++;
        I x0=a.x<b.x?a.x:b.x,x1=a.x^b.x^x0,y0=a.y<b.y?a.y:b.y;
        w->pages[j].tirets[k].x=x0>>4;w->pages[j].tirets[k].l=(x1>>4)-(x0>>4)+1;
        w->pages[j].tirets[k].y=y0;w->pages[j].tirets[k].h=(a.y^b.y^y0)-y0+1;
        trait(e,a,b,n==1?3:1);
    }
}
/* Les surfaces situées à gauche du front sont pleines, le reste est en lumières. */
static void surfaces(U *e,Faune *w,const Espece *s,const Vue *v,const I *m,I front){
    const Point *p=w->p;
    Tableau *t=&w->t;
    t->ecran=e;t->faces=s->faces;t->motifs=s->motifs;
    t->normales=s->normales+(v->pose>>1);
    t->nf=s->plein;t->front=front;
    /* Lumière fixe à l'écran, ramenée dans le repère de l'animal. */
    for(I i=0;i<3;i++)t->lumiere[i]=(-m[i]*2-m[3+i]*4-m[6+i]*3)>>4;
#define P(k) (*(const Point *)((const B *)p+f->s[k]))
    const Face *f=s->faces+s->plein;
    for(I i=s->plein;i<s->nf;i++,f++)if((f->drapeaux&TRAIT)&&P(0).x<=front){
        trait(e,P(0),P(1),1);trait(e,P(0),P(1),2);
    }
    facettes(w);
    f=s->faces+s->plein;
    for(I i=s->plein;i<s->nf;i++,f++)if(f->drapeaux&POINT){
        Point a=P(0),b=P(1),c=P(2),d=P(3);
        if(a.x>front||(U)a.x>318||(U)a.y>178)continue;
        c.x-=b.x;c.y-=b.y;d.x-=b.x;d.y-=b.y;
        if((L)c.x*d.y<=(L)c.y*d.x)continue;
        for(I j=0;j<4;j++){
            I x=a.x+(j&1);
            U *q=e+(a.y+(j>>1))*80+(x>>4)*4,bit=32768U>>(x&15);
            for(I k=0;k<4;k++)if(f->mat>>k&1)q[k]|=bit;else q[k]&=~bit;
        }
    }
}
/* Deux petits solides en orbite. Celui qui passe derrière est tracé d'abord. */
static void orbite(const Faune *w,I f,I i,Vue *v){
    /* Ils sortent du solide central, puis y rentrent avant la dissolution. */
    I a=f*4+i*512,r=borne(f<500?f-140:852-f,0,64);
    v->pose=i?16:0;
    v->lacet=f*7;v->tangage=f*3+i*200;v->roulis=0;
    v->distance=1500+mul14(COS(a),350);
    v->x=160+(mul14(SIN(a),118)*r>>6);v->y=90-(mul14(SIN(a),i?30:-30)*r>>6);
}
/* Retenir un rectangle à effacer, élargi à un nombre pair de groupes. */
static void zone(Faune *w,I j,const Cadre *c){
    I x=borne(c->x0,0,319)>>4,l=(borne(c->x1,0,319)>>4)+1-x,y=borne(c->y0,0,180),h=borne(c->y1,0,180)-y;
    I k=w->pages[j].nr++;
    l=l<6?6:(l+1)&~1;
    if(x+l>20)x=20-l;
    w->pages[j].zones[k].x=x;w->pages[j].zones[k].l=l;
    w->pages[j].zones[k].y=y;w->pages[j].zones[k].h=h;
}
static void satellite(U *e,Faune *w,I f,I i,I j){
    Vue v;
    I m[9];
    orbite(w,f,i,&v);
    matrice(w,&v,m);
    projette(w,w->e+4,&v,m,w->p);
    Cadre c={320,180,0,0};
    cadre(w,w->e+4,&v,m,&c);
    if(j>=0)zone(w,j,&c);
    surfaces(e,w,w->e+4,&v,m,400);
}
/* Le nom en traits, écrit dans le plan de la dalle, lettre après lettre. */
static void enseigne(U *e,const Faune *w,I n){
    static const B traits[]={
        6,40,6,20, 6,20,14,40, 14,40,14,20,
        18,34,25,34, 25,34,25,28, 25,28,18,28, 18,28,18,40, 18,40,25,40,
        29,28,36,28, 36,28,36,40, 36,40,29,40, 29,40,29,28,
        48,20,40,20, 40,20,40,30, 40,30,48,30, 48,30,48,40, 48,40,40,40,
        51,20,60,20, 55,20,55,40};
    const Face *f=w->e[3].faces;
    /* Repérer les coins : la dalle porte le nom quelle que soit la permutation. */
    Point c[4];
    for(I i=0;i<4;i++)c[i]=w->p[f->s[i]>>2];
    for(I i=0;i<3;i++)for(I j=i+1;j<4;j++)if(c[j].y<c[i].y){Point a=c[i];c[i]=c[j];c[j]=a;}
    if(c[0].x>c[1].x){Point a=c[0];c[0]=c[1];c[1]=a;}
    if(c[2].x>c[3].x){Point a=c[2];c[2]=c[3];c[3]=a;}
    const B *s=traits;
    for(I i=0;i<n&&i<(I)(sizeof traits/4);i++){
        Point q[2];
        for(I k=0;k<2;k++,s+=2){
            I u=s[0]-1,h=(s[1]*3>>1)-13;
            q[k].x=c[0].x+((I)(c[1].x-c[0].x)*u>>6)+((I)(c[2].x-c[0].x)*h>>6);
            q[k].y=c[0].y+((I)(c[1].y-c[0].y)*u>>6)+((I)(c[2].y-c[0].y)*h>>6);
        }
        for(I l=0;l<2;l++){
            for(I k=0;k<4;k++)trait(e,q[0],q[1],k);
            q[0].x++;q[1].x++;
        }
    }
}
static void faune(U *e,const Tables *g,I t,B *bloc){
    Faune *w=(Faune *)(bloc+32768L);
    I n=t/1000,f=t%1000;
    Vue v;
    I m[9];
    const Espece *s=w->e+n;
    regarde(w,n,f,&v);
    matrice(w,&v,m);
    /* Apparition de 320 lumières, puis un front les change en surfaces. */
    I debut=n?0:70;
    I front=f<debut?-20:f<debut+70?(f-debut)*5-20:f>=930?-20:f>=860?(930-f)*5-20:400;
    I k=f<debut?(70-f)*128/70:f>=930?(f-930)*128/70:0;
    /* Effacer le rectangle et les filets posés trois images plus tôt ici. */
    I j=0;
    while(j<2&&w->pages[j].ecran&&w->pages[j].ecran!=e)j++;
    if(w->pages[j].ecran!=e){
        w->pages[j].ecran=e;w->pages[j].n=0;w->pages[j].nr=1;
        w->pages[j].zones[0].x=w->pages[j].zones[0].y=0;
        w->pages[j].zones[0].l=20;w->pages[j].zones[0].h=180;
    }
    for(I i=0;i<w->pages[j].nr;i++)
        efface(e+w->pages[j].zones[i].y*80+w->pages[j].zones[i].x*4,w->pages[j].zones[i].h,w->pages[j].zones[i].l);
    for(I i=0;i<w->pages[j].n;i++){
        U *q=e+w->pages[j].tirets[i].y*80+w->pages[j].tirets[i].x*4;
        for(I y=w->pages[j].tirets[i].h;y--;q+=80){
            L *u=(L *)q;
            for(I x=w->pages[j].tirets[i].l;x--;){*u++=0;*u++=0;}
        }
    }
    w->pages[j].n=w->pages[j].nr=0;
    Cadre c={320,180,0,0};
    if(front==400)cadre(w,s,&v,m,&c);
    else{c.x0=c.y0=0;c.x1=320;c.y1=180;}
    if(n==3&&front==400){
        I devant=COS(f*4)<0?0:1,cache=f<204||f>788;
        zone(w,j,&c);
        satellite(e,w,f,devant^1,j);
        if(cache)satellite(e,w,f,devant,j);
        projette(w,s,&v,m,w->p);
        surfaces(e,w,s,&v,m,front);
        if(f>690)enseigne(e,w,f<800?(f-690)>>2:(858-f)>>1);
        if(!cache)satellite(e,w,f,devant,j);
        return;
    }
    zone(w,j,&c);
    projette(w,s,&v,m,w->p);
    if(front>0)souffle(e,w,&v,m,n,f,j);
    if(front<340){
#ifdef __m68k__
        aretes(s->lum,w->p,w->lumieres[0],g->sin,t*3,front);
        if(k){
            if(f>=930&&n<3){
                Vue u;
                regarde(w,n+1,0,&u);
                matrice(w,&u,m);
                projette(w,w->e+n+1,&u,m,w->q);
                aretes(w->e[n+1].lum,w->q,w->fondu[0],g->sin,t*3,-100);
            }else for(I i=0;i<320;i++){
                w->fondu[i][0]=160+g->forme[5][i].x;w->fondu[i][1]=90+g->forme[5][i].y;
            }
            melange(w->lumieres[0],w->fondu[0],k);
        }
        semis(e,w->lumieres[0],320,w);
    }
#else
        const Point *q=0;
        if(k&&f>=930&&n<3){
            Vue u;
            regarde(w,n+1,0,&u);
            matrice(w,&u,m);
            projette(w,w->e+n+1,&u,m,w->q);
            q=w->q;
        }
        const B *l=s->lum,*r=w->e[n<3?n+1:0].lum;
        for(I i=0;i<320;i++,l++,r++){
            Point a=w->p[l[0]],b=w->p[l[320]];
            I c=l[640];
            I x=a.x+((b.x-a.x)*c>>6),y=a.y+((b.y-a.y)*c>>6);
            if(x<=front)continue;
            if(k){
                I xx,yy;
                if(q){
                    a=q[r[0]];b=q[r[320]];c=r[640];
                    xx=a.x+((b.x-a.x)*c>>6);yy=a.y+((b.y-a.y)*c>>6);
                }else{xx=160+g->forme[5][i].x;yy=90+g->forme[5][i].y;}
                x+=fois(xx-x,k);y+=fois(yy-y,k);
            }
            if(x<4||x>300||y<4||y>175)continue;
            etoile(e,g,x,y,3+(S(i*2-t*3)>0));
        }
    }
#endif
    if(front>0)surfaces(e,w,s,&v,m,front);
}
#ifdef DECALAGES
#define PLACE(nom,champ) __asm__("#PLACE " #nom " %c0"::"i"(__builtin_offsetof(Faune,champ)))
void decalages(void){
    PLACE(INVERSE,inverse);PLACE(BORD,bord);PLACE(PTS,p);PLACE(PROF,z);PLACE(GAUCHE,gauche);
    PLACE(DROITE,droite);PLACE(TETE,tete);PLACE(SUIVANT,suivant);PLACE(SEMIS,semis);PLACE(SAUT,saut);
    PLACE(RANGEE,rangee);PLACE(NIVEAU,niveau);PLACE(TX,tx);PLACE(TZ,tz);PLACE(TY,ty);PLACE(TD,td);
}
#endif
