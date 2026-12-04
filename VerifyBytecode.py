# Narrow VM model for the instructions used in the two candidate replacement regions.
# External character query is stubbed. No claim of emulating the complete game VM.
import itertools, pathlib, re, math, sys, struct, zlib, hashlib
source=(pathlib.Path(__file__).resolve().parent/'Bytecode.cpp').read_text(encoding='utf-8-sig')
def reference(name, text=source):
    match=re.search(r'constexpr\s+(?:Capture|ComparatorCapture)\s+'+name+r'\s*\{([^}]+)\};',text)
    assert match, name
    return bytes(int(x,16) for x in re.findall(r'0x[0-9A-Fa-f]{2}',match.group(1)))
comp=reference('exactComparator')
normal=reference('exactLimit')[0x7a:0xea]
orig=reference('originalComparator')
rounded=reference('rounded')[5:0xea]
# pointers represent (array name, index) or direct pointer into locals.
class VM:
 globals_ids=(65305,77176,114990)
 native_floor=0x1100
 native_to_float=0x7300
 def __init__(self,typ,limit,upper,actual,flag=0,excluded=0,objective=0,char_match=False):
  self.meta=[typ,0,limit,upper,0,0,0,excluded]+[0]*5
  self.obj=[objective,actual,0,flag]+[0]*5
  self.char_match=char_match
  self.comparator=comp
  self.statics={0x28c:float(actual),0x28d:actual}
  self.globals=dict(zip(self.globals_ids,(('metaarr',0),('objarr',0),('char',0))))
 def run(self,code,locals_,name,depth=0):
  stack=[];pc=0;steps=0;calls=0
  def load(p):
   a,i=p
   return (self.obj if a=='obj' else self.meta if a=='meta' else locals_ if a=='local' else [int(self.char_match)])[i]
  def store(p,v):
   a,i=p;(self.obj if a=='obj' else self.meta if a=='meta' else locals_)[i]=v
  def pop():return stack.pop()
  def read(n,signed=False):
   nonlocal pc
   x=int.from_bytes(code[pc:pc+n],'little',signed=signed);pc+=n;return x
  def binary(op):
   y,x=pop(),pop();return {1:lambda:x+y,2:lambda:x-y,3:lambda:x*y,4:lambda:math.trunc(x/y),8:lambda:int(x==y),9:lambda:int(x!=y),10:lambda:int(x>y),11:lambda:int(x>=y),12:lambda:int(x<y),13:lambda:int(x<=y),31:lambda:x&y,32:lambda:x|y}[op]()
  while pc<len(code):
   steps+=1;assert steps<200, (name,pc,stack)
   op=read(1)
   if op==0:pass
   elif op in (1,2,3,4,8,9,10,11,12,13,31,32):stack.append(binary(op))
   elif op==6:stack.append(int(not pop()))
   elif op in (0x71,0x72,0x73,0x75,0x7a,0x7b):stack.append({0x71:0,0x72:1,0x73:2,0x75:4,0x7a:0.0,0x7b:1.0}[op])
   elif op==0x25:stack.append(read(1))
   elif op==0x50:stack.append(self.statics[read(2)])
   elif op==0x32:
    p=pop();n=pop();stack.extend(load((p[0],p[1]+i)) for i in range(n))
   elif op==0x33:
    p=pop();n=pop();values=[pop() for _ in range(n)][::-1]
    for i,v in enumerate(values):store((p[0],p[1]+i),v)
   elif op==0x2c:
    assert read(1)==5
    native=read(2);v=pop()
    # Native indices differ by edition; read(2) is little-endian.
    if native==self.native_floor:stack.append(math.floor(v))
    elif native==self.native_to_float:stack.append(float(v))
    else:raise AssertionError(hex(native))
   elif op==0x28:stack.append(read(4,True))
   elif op==0x2a:stack.append(stack[-1])
   elif op==0x2d:
    params=read(1);frame=read(2);namelen=read(1);pc+=namelen;assert params==2 and frame in (4,5)
   elif op==0x2e:
    assert read(1)==2 and read(1)==1 and len(stack)==1,(name,stack)
    return pop()
   elif op==0x37:stack.append(('local',read(1)))
   elif op==0x38:stack.append(locals_[read(1)])
   elif op==0x39:locals_[read(1)]=pop()
   elif op in (0x41,0x42):
    n=read(1);p=pop();p=(p[0],p[1]+n)
    if op==0x41:stack.append(load(p))
    else:store(p,pop())
   elif op==0x43:stack.append(read(2,True))
   elif op==0x52:stack.append(self.globals[read(2)])
   elif op==0x61:stack.append(self.globals[read(3)])
   elif op in (0x34,0x35):
    n=read(1);p=pop();idx=pop()
    if p[0]=='metaarr':assert n==13;ptr=('meta',0)
    elif p[0]=='objarr':assert n==9 and idx==0;ptr=('obj',0)
    elif p[0]=='char':ptr=('char',0)
    else:raise AssertionError(p)
    stack.append(load(ptr) if op==0x35 else ptr)
   elif op==0x46:
    # The unchanged special-objective path's immediate offset into character globals.
    read(2);p=pop();assert p[0]=='char';stack.append(p)
   elif op==0x51:
    read(1);p=pop();assert p[0]=='char';stack.append(p)
   elif op in (0x55,0x56,0x57,0x58,0x5a,0x5b):
    rel=read(2,True)
    take= op==0x55 or (not pop() if op==0x56 else not binary({0x57:8,0x58:9,0x5a:11,0x5b:12}[op]))
    if take:pc+=rel
   elif op==0x65:
    count=read(1);v=pop();target=None
    for _ in range(count):
     x=read(4);rel=read(2,True)
     if v==x:target=pc+rel
    if target is not None:pc=target
   elif op==0x5d:
    addr=read(3)
    if addr==0xba7a:
     actual,objid=pop(),pop();calls+=1;assert calls<=3;stack.append(self.run(self.comparator,[objid,actual,0,0,0],'comparator',depth+1))
    elif addr==0x381a:stack.append(1)
    else:raise AssertionError(hex(addr))
   else:raise AssertionError((name,hex(op),hex(pc-1)))
   assert 0<=pc<=len(code),(name,pc)
  assert not stack,(name,stack)
  return locals_[4]
 def normalize(self):
  # local6..18 hold a by-value 13-slot objective metadata record, as in original.
  loc=[0]*20;loc[1]=0;loc[6:19]=self.meta
  success=self.run(normal,loc,'normalizer');return self.obj[1],self.obj[3],bool(success)

def valid(t,limit,upper,a,exact):
 if a<0 or a==2147483647 or (t in (1,2,4,5,17) and a<1):return False
 return a<=limit if upper and exact and t in (1,2,4,17) else a<limit if upper else a>=limit
n=0
for t,limit,upper,a in itertools.product(range(1,18),(0,1,2,70,390000,2147483647),(0,1),(-1,0,1,2,69,70,71,390000,450000,2147483647)):
 v=VM(t,limit,upper,a)
 old=v.run(orig,[0,a,0,0,0],'original');new=v.run(comp,[0,a,0,0,0],'new')
 assert bool(old)==valid(t,limit,upper,a,False),(t,limit,upper,a,old)
 assert bool(new)==valid(t,limit,upper,a,True),(t,limit,upper,a,new)
 n+=1
m=0
for t,limit,upper,a,flag,ex in itertools.product(range(1,18),(0,1,2,70,390000,2147483647),(0,1),(-1,0,1,2,69,70,71,390000,450000,2147483647),range(6),(0,1)):
 v=VM(t,limit,upper,a,flag,ex);got=v.normalize()
 newflag=0 if flag==1 and not ex else flag;value=a;ok=False
 if not ex and not newflag:
  if valid(t,limit,upper,a,True):ok=True
  elif valid(t,limit,upper,limit,True):value=limit;ok=True
  elif upper and valid(t,limit,upper,limit-1,True):value=limit-1;ok=True
 assert got==(value,newflag,ok),(t,limit,upper,a,flag,ex,got,(value,newflag,ok))
 m+=1
special=0
for objective,match,t,upper,a in itertools.product((881,889,897),(False,True),(1,3,5),(0,1),(0,1,69,70,71)):
    for exact,code in ((False,orig),(True,comp)):
        v=VM(t,70,upper,a,objective=objective,char_match=match)
        got=v.run(code,[objective,a,0,0,0],'special comparator')
        expected_limit=0 if match and not (a<0 or a==2147483647 or (t in (1,2,4,5,17) and a<1)) else 70
        assert v.meta[2]==expected_limit,(objective,match,t,a,v.meta)
        assert bool(got)==valid(t,expected_limit,upper,a,exact)
        special+=1
print(f'PASS: {n} original/new comparator scenarios, {m} normalization scenarios and {special} special-objective checks; modeled stack/branch checks included. Character query is stubbed.')

# v0.4.0: exercise actual embedded replacement bytes, including original pre-processing,
# metadata copy, checkpoint logic, strict comparison and float accuracy display field.
# Native calls and static slots are modeled; no live game execution is implied.
def new_case(t,limit,upper,a,flag,ex,objective=0,display=None,shots=None,vm_class=VM,comparator=orig,replacement=rounded):
 v=vm_class(t,limit,upper,a,flag,ex,objective=objective)
 v.comparator=comparator
 if display is not None:v.statics[0x28c]=display;v.obj[2]=display
 if shots is not None:v.statics[0x28d]=shots
 loc=[0]*26;loc[1]=0
 result=v.run(replacement,loc,'rounded')
 if objective<0:
  assert result==0 and v.obj[1]==a and v.obj[3]==flag
  return
 measured=v.statics[0x28d] if t==15 else math.floor(v.obj[2]) if t==14 else a
 expected_flag=0 if flag==1 and not ex else flag
 expected_float=v.statics[0x28c] if t==9 else v.obj[2]
 expected_value=measured;success=False
 if not expected_flag:
  if valid(t,limit,upper,measured,False):success=True
  elif not ex:
   candidate=limit-1 if upper else limit
   if upper and t in (1,2,4,17):candidate=math.trunc((limit-1000)/5000)*5000
   if valid(t,limit,upper,candidate,False):
    expected_value=candidate;success=True
    if t==9:expected_float=float(candidate)
 assert (v.obj[1],v.obj[3],bool(result),v.obj[2])==(expected_value,expected_flag,success,expected_float),(t,limit,upper,a,flag,ex,v.obj,result,expected_value,expected_flag,success,expected_float)

# Execute the same scenario matrix against the actual edition-specific C++ arrays.
class LegacyVM(VM):
 globals_ids=(65288,77159,114963)
 native_floor=0x9100
 native_to_float=0x8c00

legacy_source=(pathlib.Path(__file__).resolve().parent/'GTAVLegacy'/'LegacyBytecode.cpp').read_text(encoding='utf-8-sig')
legacy_original=reference('kOriginal',legacy_source)
legacy_rounded=reference('kRounded',legacy_source)
legacy_comparator=reference('kComparator',legacy_source)
assert len(legacy_original)==len(legacy_rounded)==396 and len(legacy_comparator)==202
assert legacy_original[:5]==legacy_rounded[:5] and legacy_original[0xea:]==legacy_rounded[0xea:]
assert sum(a!=b for a,b in zip(legacy_original,legacy_rounded))==210

def run_rounded_suite(edition,vm_class,comparator,replacement):
 def case(*args,**kwargs):
  new_case(*args,**kwargs,vm_class=vm_class,comparator=comparator,replacement=replacement)
 n=0
 for t,limit,upper,a,flag,ex in itertools.product(range(1,18),(0,1,1000,5000,6000,70,390000,391000,395000,397000,399000,390999,2147483647),(0,1),(-1,0,1,27,69,70,83,389000,390000,450000,2147483647),range(6),(0,1)):
  case(t,limit,upper,a,flag,ex);n+=1
 for second in range(60,960):
  for ms in (0,1,999):
   lim=second*1000+ms
   for actual in (lim-1,lim,lim+60000):
    case(2,lim,1,actual,0,0);n+=1
 for t in range(1,18):
  case(t,390000,1,450000,0,0,objective=-1);n+=1
 case(9,70,0,27,0,0,display=27.0);n+=1
 case(9,70,0,83,0,0,display=83.0);n+=1
 case(14,70,0,27,0,0,display=83.9);n+=1
 case(15,70,0,27,0,0,shots=83);n+=1
 print(f'PASS: {edition}: {n} rounded-policy scenarios (strict time boundary, integer and float display, checkpoint, original metadata and pre-processing).')
run_rounded_suite('Enhanced',VM,orig,rounded)
run_rounded_suite('Legacy',LegacyVM,legacy_comparator,legacy_rounded[5:0xea])
# Optionally compare original references to user-supplied YSC.
if len(sys.argv)>1:
 raw=pathlib.Path(sys.argv[1]).read_bytes();assert raw[:4]==b'RSC7'
 data=zlib.decompress(raw[16:],-15);pages=struct.unpack_from('<4Q',data,0x7730)
 bytecode=b''.join(data[(ptr&0xffffff):(ptr&0xffffff)+0x4000] for ptr in pages)[:61861]
 assert reference('original')==bytecode[0xc000:0xc000+396]
 assert orig==bytecode[0xba7a:0xbb44]
 assert reference('rounded')[:5]==reference('original')[:5] and reference('rounded')[0xea:]==reference('original')[0xea:]
 print('PASS: original references match the supplied YSC; no changes outside 229-byte page-3 window.')

if len(sys.argv)>2:
 raw=pathlib.Path(sys.argv[2]).read_bytes(); assert raw[:4]==b'RSC7'
 data=zlib.decompress(raw[16:],-15); pages=struct.unpack_from('<4Q',data,0x7730)
 code=b''.join(data[(ptr&0xffffff):(ptr&0xffffff)+0x4000] for ptr in pages)[:61861]
 header=(pathlib.Path(__file__).resolve().parent/'GTAVLegacy'/'LegacyBytecode.h').read_text(encoding='utf-8-sig')
 def hash_constant(name):
  return re.search(name+r'\s*=\s*"([0-9a-f]{64})"',header).group(1)
 assert len(code)==61861 and hashlib.sha256(code).hexdigest()==hash_constant('OriginalCodeSha256')
 assert code[0xc000:0xc18c]==legacy_original and code[0xba7a:0xbb44]==legacy_comparator
 patched=code[:0xc005]+legacy_rounded[5:0xea]+code[0xc0ea:]
 assert hashlib.sha256(patched).hexdigest()==hash_constant('RoundedCodeSha256')
 print('PASS: Legacy YSC, comparator and bounded patched logical code hashes')