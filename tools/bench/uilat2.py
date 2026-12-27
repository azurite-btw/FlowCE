#!/usr/bin/env python3
"""uilat2.py <state> [scene...]: uilat.py's measure on the other pages (SHOT=dir: a picture after each scene)"""
import sys,os,uilat
from concurrent.futures import ThreadPoolExecutor
uilat.S={'catalog':'2nd 0 down down down down up right sin cos down clear'.split(),
 'more1':'f5 1 clear clear f5 2 clear clear f5 3 clear clear'.split(),
 'more2':'f5 4 clear clear f5 5 clear clear f5 6 clear clear'.split(),
 'more3':'f5 7 clear clear f5 8 clear clear f5 9 clear clear'.split(),
 'settings':'mode down enter enter down enter enter down enter enter clear'.split(),
 'stat':'stat 1 enter 2 enter 3 enter down up right 4 enter clear clear'.split(),
 'table':'x_var ^ 2 2nd graph clear clear clear'.split(),
 'vars':'vars down down clear apps down clear prgm down clear'.split(),
 'shift':'2nd 2nd alpha alpha 2nd ( 1 , 2 2nd ) sto alpha math enter'.split(),
 'scroll':'up up up up up up up up up up down down down down down down clear'.split()}
uilat.N.update({',':'comma'})
if __name__=='__main__':
    with ThreadPoolExecutor(6) as p: list(p.map(lambda n: uilat.run(sys.argv[1],[n]), sys.argv[2:] or list(uilat.S)))
