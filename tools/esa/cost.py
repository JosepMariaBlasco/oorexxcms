O={};
for l in open('opx.out'):
    k,v=l.split(); O[k]=int(v)
g=lambda *a:sum(O[str(x)] for x in a)
br=g(0x47,7,0x46,6,0x45,5,0x0D); t=O['t']; la=g(0x41); sh=g(*range(0x88,0x90))
rr=sum(O[str(i)] for i in range(0x10,0x20)); sto=sum(O[str(i)] for i in range(0x40,0x80))-la-g(0x47,0x46,0x45)
imm=g(0x91,0x92,0x94,0x95,0x96,0x97,0xBD,0xBE,0xBF); ss=sum(O[str(i)] for i in range(0xD0,0x100)); mv=g(0x0E); lm=g(0x90,0x98)
al=sum(O[str(i)] for i in range(256))
C=[('registros',rr+sh,12),('LA',la,10.5),('memoria, L ST LH...',sto+imm,31),('saltos no tomados',br-t,8),('saltos tomados',t,18),('LM, STM',lm,60),('MVC, XC, MVCL',ss+mv,70),('cambios de pagina',O['p'],83)]
T=0
for n,c,p in C: T+=c*p/1e9; print('  %-22s %7.1fM %5.1f%%  a %5.1f ns = %5.1f s'%(n,c/1e6,100*c/al,p,c*p/1e9))
print('  total %.0fM, %.1f s'%(al/1e6,T))
