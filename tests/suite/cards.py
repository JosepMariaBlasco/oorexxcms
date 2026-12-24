"""a file for CMS as it is, in cards: what is left of the last one, line ends"""
import sys
for f in sys.argv[2:]:
    d=open(f,'rb').read(); d=d+b'\n'*(1+(-len(d)-1)%80); open(sys.argv[1]+'/'+f.split('/')[-1],'wb').write(d)
