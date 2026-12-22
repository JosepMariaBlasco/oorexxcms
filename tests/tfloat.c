#include "../src/wasm.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
typedef unsigned long long Q;
static W q(Q x){return mk64(x>>32,x);} static Q u(W a){return ((Q)a.h<<32)|a.l;}
static double d(Q x){double r;memcpy(&r,&x,8);return r;} static Q b(double x){Q r;memcpy(&r,&x,8);return r;}
static float fl(u32 x){float r;memcpy(&r,&x,4);return r;} static u32 fb(float x){u32 r;memcpy(&r,&x,4);return r;}
static Q s=88172645463325252ULL; static Q rn(void){s^=s<<13;s^=s>>7;s^=s<<17;return s;}
static Q gen(void){Q x=rn();switch(rn()%8){case 0:x&=~(0x7FFULL<<52);break;case 1:x=(x&~(0x7FFULL<<52))|((Q)(1023+rn()%70)<<52);break;case 2:x=b((double)(long long)(x>>(rn()%60)));break;case 3:x=b((double)fl(x));break;case 4:x=(x&0x8000000000000000ULL)|((rn()%3)*0x3FF0000000000000ULL);break;case 5:x=(x&~(0x7FFULL<<52))|((Q)(1023-130+rn()%260)<<52);break;}return x;}
static int same(Q a,Q c){return a==c||(isnan(d(a))&&isnan(d(c)));}
int bad;
#define C(n,g,w) if(!same(g,w)){if(bad++<20)printf("%s %016llx %016llx: %016llx not %016llx\n",n,x,y,(Q)(g),(Q)(w));}
#define C4(n,g,w) {u32 G=g,Z=w;if(G!=Z&&!(isnan(fl(G))&&isnan(fl(Z)))){if(bad++<20)printf("%s %016llx: %08x not %08x\n",n,x,G,Z);}}
int main(){int i;for(i=0;i<4000000;i++){Q x=gen(),y=gen();W r;W A=q(x),B=q(y);double X=d(x),Y=d(y);
C("add",u(fadd(A,B)),b(X+Y));C("sub",u(fsub(A,B)),b(X-Y));C("mul",u(fmul(A,B)),b(X*Y));C("div",u(fdiv(A,B)),b(X/Y));C("sqrt",u(fsqrtd(A)),b(sqrt(X)));
C("near",u(fround(A,0)),b(nearbyint(X)));C("floor",u(fround(A,1)),b(floor(X)));C("ceil",u(fround(A,2)),b(ceil(X)));C("trunc",u(fround(A,3)),b(trunc(X)));
C4("dem",fdem(A),fb((float)X));C("pro",u(fpro((u32)x)),b((double)fl(x)));
C("i2d",u(fromi(A,1)),b((double)(long long)x));C("u2d",u(fromi(A,0)),b((double)x));C4("i2f",fromis(A,1),fb((float)(long long)x));C4("u2f",fromis(A,0),fb((float)x));
if(!isnan(X)&&fabs(X)<9e18){ftoi(A,64,1,&r);C("ftoi",u(r),(Q)(long long)X);}
if(X>=0&&X<1.8e19){ftoi(A,64,0,&r);C("ftou",u(r),(Q)X);}
if(y>>12){Q z=rn()>>(rn()%64);if(z){W R;C("udiv",u(divu64(A,q(z),&R)),x/z);C("urem",u(R),x%z);}}
{float p=fl(x),g=fl(y);C4("fadd",fdem(fadd(fpro(x),fpro(y))),fb(p+g));C4("fmul",fdem(fmul(fpro(x),fpro(y))),fb(p*g));C4("fdiv",fdem(fdiv(fpro(x),fpro(y))),fb(p/g));}
{int c=X<Y?-1:X>Y?1:X==Y?0:2;if(fcmpd(A,B)!=c){if(bad++<20)printf("cmp\n");}}
}printf("malos %d\n",bad);return 0;}
