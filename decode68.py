# 68000 decoder adapted from MelusinaSTG.
def sx(x,b):return (x^(1<<(b-1)))-(1<<(b-1))
def decode(code,base,p):
 def w():
  nonlocal p
  t=(code[p]<<8)|code[p+1];p+=2;return t
 def l():return w()<<16|w()
 def ea(mode):
  if mode<40:return mode,0
  if mode<48:return mode,sx(w(),16)
  if mode<56:return mode,w()
  if mode==56:return 57,sx(w(),16)
  if mode==57:return 57,l()
  if mode==58:return 57,base+p+sx(w(),16)
  if mode==59:return 59,((base+p)<<16)|w()
  if mode==60:return 60,l() if s==4 else w()
  raise ValueError
 def imm(x):return 60,x
 def emit(op,a=(0,0),b=(0,0),aux=0):
  if type(a)==int:a=(a,0)
  if type(b)==int:b=(b,0)
  return op+str(s),a[0]|b[0]<<8|aux<<16,a[1],b[1],p+base
 o=w();t=o>>12;d=(o>>9)&7;y=o&63;r=o&7;z=o>>6&3;s=1<<z;u=o>>8&1;c=o>>8&15
 if t in (1,2,3):
  s=[0,1,4,2][t];a=ea(y);b=ea((o>>3&56)|d)
  return emit('MovA' if 8<=b[0]<16 else 'Mov',a,b)
 if t==0:
  if o&0xf138==0x108:
   s=4 if z&1 else 2
   return emit('Movep',d,(8+r,sx(w(),16)),z>>1)
  if u or c==8:
   s=4 if y<8 else 1
   return emit('Bit',d if u else imm(w()),ea(y),z)
  if z<3 and c in (0,2,4,6,10,12):
   a=ea(60);b=(61+s,0) if y==60 else ea(y)
   return emit({0:'Or',2:'And',4:'Sub',6:'Add',10:'Xor',12:'Cmp'}[c],a,b)
 if t==4:
  s=4
  if o&0xffc0==0x4ac0:
   s=1;return emit('Tas',0,ea(y))
  if o==0x4e75:return emit('Rts')
  if o==0x4e73:return emit('Rte')
  if o==0x4e71:return emit('Nop')
  if o>>4==0x4e4:return emit('Trap',imm(o&15))
  if o&0xfff8==0x4e50:return emit('Link',imm(sx(w(),16)),8+r)
  if o&0xfff8==0x4e58:return emit('Unlink',8+r)
  if o&0xffc0 in (0x4e80,0x4ec0):return emit('Jmp' if o&64 else 'Jsr',ea(y))
  if o&0xf1c0==0x41c0:return emit('Lea',ea(y),8+d)
  if o&0xfff8==0x4840:return emit('Swap',r,r)
  if o&0xffc0==0x4840:return emit('Pea',ea(y))
  if o&0xffb8==0x4880:
   s=4 if z==3 else 2;return emit('Ext',r,r)
  if o&0xfb80==0x4880:
   s=4 if z==3 else 2;mask=w()
   return emit('Multi',imm(mask),ea(y),int(bool(o&1024)))
  if z==3:
   s=2
   if c==0:return emit('MovA',63,ea(y))
   if c in [4,6]:return emit('MovA',ea(y),62 if c==4 else 63)
  s=1<<z
  if z!=3 and c in [0,2,4,6,10]:return emit({0:'NegX',2:'Clr',4:'Neg',6:'Not',10:'Tst'}[c],0,ea(y))
 if t==5:
  if z==3:
   s=1
   if y>>3==1:return emit('Db',imm(base+p+sx(w(),16)),r,c)
   return emit('Scc',0,ea(y),c)
  if y>>3==1:s=4;return emit('SubA' if u else 'AddA',imm(d or 8),y)
  return emit('Sub' if u else 'Add',imm(d or 8),ea(y))
 if t==6:
  s=4;to=base+p+(sx(o&255,8) if o&255 else sx(w(),16))
  return emit('Bsr' if c==1 else 'Bra',imm(to),0,c)
 if t==7 and not u:
  s=4;return emit('Mov',imm(sx(o&255,8)),d)
 if t in [8,9,11,12,13]:
  if z==3:
   if t in (8,12):
    s=2;return emit('Div' if t==8 else 'Mul',ea(y),d,u)
   s=4 if u else 2
   return emit({9:'SubA',11:'CmpA',13:'AddA'}[t],ea(y),d+8)
  if u and y<16:
   if t in [13,9]:
    m=32 if y>=8 else 0
    return emit('AddX' if t==13 else 'SubX',m+r,m+d)
   if t==11 and y>=8:return emit('Cmp',24+r,24+d)
   if t==12 and z in (1,2):
    s=4;return emit('Exg',d+(8 if y>=8 and not (o&128) else 0),y)
   if t in [8,12] and z==0:
    m=32 if y>=8 else 0
    return emit('Bcd',r+m,d+m,int(t==8))
   if t in [8,12]:raise ValueError
  name={8:'Or',9:'Sub',11:'Xor' if u else 'Cmp',12:'And',13:'Add'}[t]
  return emit(name,d,ea(y)) if u else emit(name,ea(y),d)

 if t==14:
  if z==3:
   s=2;return emit('Shift',imm(1),ea(y),c&7)
  return emit('Shift',d if o&32 else imm(d or 8),r,((o>>2)&6)|u)
 raise ValueError

