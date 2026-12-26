"""Draw the All-Rounder GB cast at native pixel resolution."""
from pathlib import Path
from PIL import Image, ImageDraw

ink='#291c39'
def ramp(s): return ['#'+v for v in s.split()]
hair=ramp('35223c 533049 814152 b96657')
skin=ramp('9c4352 d97652 f5a55f ffce87')
red=ramp('802243 c83242 f45337 ff9260')
gold=ramp('a04731 df7722 ffba31 fff289')
blue=ramp('312853 484183 6068b2 98a8ed')
sea=ramp('12516a 098b91 29ccba 9cffe0')
wool=ramp('806080 bf9890 edd59e fff8d2')
wood=ramp('643043 9d4936 cc743d f9b755')
ice=ramp('465392 609ed2 92e4ef eaffff')
snow=ramp('75699b abaacf dfe6fa fffef2')
lilac=ramp('553477 8954b1 c88cec ffd5fc')
white='#fffbe2'

def point(x,y,c): d.point((x,y),c)
def line(c,*pts,w=1): d.line(pts,c,w)
def poly(c,*pts): d.polygon(pts,c)
def oval(x,y,a,b,c): d.ellipse((x-a,y-b,x+a,y+b),c)
def ball(x,y,a,b,p):
    oval(x,y,a,b,ink)
    oval(x,y,a-1,b-1,p[0])
    oval(x,y-1,a-1,b-2,p[1])
    if a>=3 and b>=3:
        oval(x-1,y-b//3,a-2,max(1,b//2),p[2])
        line(p[3],(x-a//2,y-b+2),(x-1,y-b+2))
        if a>=7 and b>=6:
            line(p[3],(x-a+3,y-b//2),(x-a+2,y-b//2+2))
            line(p[1],(x+a-3,y+2),(x+a-4,y+3))
def gem(x,y,p):
    poly(ink,(x,y-3),(x+3,y),(x,y+3),(x-3,y))
    poly(p[2],(x,y-2),(x+2,y),(x,y+2),(x-2,y))
    point(x,y-1,white);point(x+1,y,p[0])
def eye(x,y,hue=wood):
    if hurt:
        line(ink,(x-1,y-1),(x+1,y),(x-1,y+1));return
    oval(x,y,1,2,ink);line(ink,(x-2,y-2),(x+1,y-2))
    point(x,y+1,hue[2]);point(x-1,y-1,white)
def crystal(x,y,u,v,r,p):
    a,b=(x+u)//2,(y+v)//2
    poly(ink,(x,y),(a-r,b),(u,v),(a+r,b))
    poly(p[1],(x,y-1),(a-r+1,b),(u,v+2),(a+r-1,b))
    poly(p[2],(x,y-2),(a-r+1,b),(u,v+2),(a,b))
    line(p[3],(a-r+1,b),(u,v+2),(a,b))

def leo(back):
    x,y=32+lean,29+bob
    scarf=ramp('152951 204eaa 268be3 83eaff')
    chestnut=ramp('482336 783634 b95533 f99549')
    canvas=ramp('163448 215562 378982 92d590')
    def box(a,b,c,e,color,r=1):
        d.rounded_rectangle((x+a,y+b,x+c,y+e),r,color)
    # Hiking boots, rolled denim cuffs and staggered heels
    for s in (1,-1):
        f=32+s*(4+stride); g=56-(lift if s==1 else drop)
        line(ink,(x+s*4,y+18),(f,g-2),w=8)
        line(blue[1],(x+s*4,y+18),(f,g-2),w=6)
        d.rounded_rectangle((f-4,g-4,f+5,g+3),2,ink)
        d.rounded_rectangle((f-3,g-3,f+4,g+1),1,wood[1])
        line(wood[2],(f,g-2),(f+3,g-2),(f+4,g))
        line(wool[2],(f-2,g-2),(f,g-2))
        line(wood[0],(f-3,g+2),(f+4,g+2))
        line(blue[3],(f-3,g-5),(f+2,g-5))
    t=y+10-flap
    poly(ink,(x,y+7),(x-17,t),(x-25,t-4),(x-22,t+2),(x-25,t+5),(x-15,t+6),(x,y+12))
    poly(scarf[1],(x,y+8),(x-17,t+1),(x-23,t-2),(x-20,t+2),(x-22,t+4),(x-15,t+5),(x,y+11))
    line(scarf[2],(x-21,t),(x-15,t+2),(x-5,y+9),w=2)
    line(scarf[3],(x-18,t+1),(x-19,t+4))
    def pack(a):
        box(a-7,9,a+7,23,ink,3)
        box(a-6,10,a+6,22,canvas[0],2)
        box(a-5,11,a+5,20,canvas[1],2)
        box(a-5,15,a+5,19,canvas[2])
        box(a-7,10,a+7,15,ink,2)
        box(a-6,11,a+6,14,canvas[2])
        box(a-5,11,a+4,11,canvas[3])
        box(a-1,14,a+1,17,wood[0])
        box(a-1,15,a+1,16,gold[2])
    if not back: pack(-11)
    box(-8,8,8,22,ink,3)
    box(-7,9,7,21,gold[0],2)
    box(-6,10,7,19,gold[1],2)
    box(-4,11,6,18,gold[2])
    box(2,11,2,20,wood[1])
    box(3,12,3,18,gold[3])
    box(4,16,6,17,wood[1])
    box(-5,10,-3,19,canvas[0])
    box(-4,12,-4,16,canvas[2])
    for s in (1,-1):
        a=s*(10-stride); b=17-abs(stride)
        if act: a,b=(17,7) if s==1 else (-12,14)
        if hurt: a,b=s*14,7
        path=((x+s*7,y+12),(x+a,y+b))
        for c,w in [(ink,8),(gold[0],6),(gold[2],4)]: line(c,*path,w=w)
        ball(x+a,y+b,4,4,gold)
        box(a-3,b+1,a+3,b+3,wood[0])
        ball(x+a+1,y+b+4,3,3,skin)
        line(skin[3],(x+a-1,y+b+3),(x+a+1,y+b+3))
        point(x+a-1,y+b+5,skin[1])
    if back: pack(0)
    ball(x,y+9,11,4,scarf)
    line(scarf[3],(x-7,y+9),(x+1,y+11),(x+7,y+9))
    # Swept quiff and uneven locks
    ball(x,y-2,13,12,chestnut)
    def tuft(c,*pts): poly(c,*[(x+a,y+b) for a,b in pts])
    tuft(ink,(-9,-3),(-16,-8),(-10,-8),(-14,-14),(-5,-12),(2,-17),(2,-14),(11,-14),(8,-10))
    tuft(chestnut[2],(-9,-5),(-13,-7),(-8,-7),(-12,-13),(-5,-11),(0,-15),(-1,-12),(9,-13),(5,-8))
    line(chestnut[3],(x-9,y-11),(x-5,y-10),(x,y-13))
    if not back:
        box(-6,-6,12,8,ink,5)
        box(-5,-5,11,7,skin[2],4)
        box(-3,-3,11,6,skin[3],3)
        ball(x-7,y+2,3,3,skin)
        tuft(chestnut[1],(-9,-5),(7,-6),(1,-2),(0,-4),(-5,2),(-6,-2))
        for a in (0,8):
            eye(x+a,y+1,sea)
            line(chestnut[0],(x+a-2,y-3),(x+a+1,y-3))
            line(skin[1],(x+a-1,y+4),(x+a+1,y+4))
        line(ink,(x+3,y+5),(x+6,y+5),(x+7,y+4 if not hurt else y+6))
        if not hurt: line(white,(x+4,y+5),(x+5,y+5))
    box(-12,-8,12,-5,ink)
    box(-11,-7,11,-6,wood[1])
    if back:
        box(-2,-8,2,-5,gold[2])
        box(-1,-7,1,-6,wood[0])
        for a in (-9,-3,4):
            tuft(chestnut[1],(a,-4),(a+5,-4),(a+2,3))
    else:
        for a in (-2,8):
            box(a-5,-12,a+4,-5,ink,3)
            box(a-4,-11,a+3,-6,gold[2],2)
            box(a-3,-10,a+2,-7,scarf[0])
            box(a-2,-10,a+1,-8,ice[1])
            line(ice[3],(x+a-2,y-8),(x+a,y-10))
            point(x+a+1,y-8,ice[2])

def human(k):
    coat=[gold,gold,None,sea,red,blue][k]
    hat=[sea,sea,None,wool,lilac,wood][k]
    x=32+lean; y=31+bob-(k>=3)*2
    # boots and loose trousers
    for s in (1,-1):
        f=32+s*(4+stride); g=56-(lift if s==1 else drop)
        ball(f,g,4,3,wood);line(wood[3],(f+1,g-1),(f+2,g-1))
        ball(f-1,g-5,4,5,blue)
        line(wool[2],(f-3,g-2),(f+1,g-2))
    if k==4: ball(x-3,y+5,12,15,hat)
    for s in (1,-1):
        ax=x+s*9-s*stride; ay=y+15-abs(stride)
        if act: ax=x+16 if s==1 else x-12;ay=y+6 if s==1 else y+12
        if hurt: ay=y+6;ax=x+13*s
        line(ink,(x+s*6,y+10),(ax,ay),w=7)
        line(coat[1],(x+s*6,y+10),(ax,ay),w=5)
        ball(ax,ay,3,3,skin)
        if s==1 and k==3:
            line(ink,(ax+3,59),(ax+3,y+3),w=3);line(wood[2],(ax+3,58),(ax+3,y+4))
            gem(ax+3,y+3,sea)
        if s==1 and k==5:
            line(ink,(ax+2,ay+4),(ax+4,ay-8),w=3)
            line(wood[2],(ax+2,ay+3),(ax+4,ay-7))
            ball(ax+4,ay-8,5,3,snow)
    ball(x,y+13,9,9,coat)
    line(coat[0],(x-7,y+18),(x+6,y+18),w=3)
    line(coat[3],(x-7,y+18),(x+6,y+18))
    if k>=3:
        for a in (-5,5): ball(x+a,y+13,3,7,wood if k!=4 else lilac)
    line(wood[0],(x-6,y+15),(x+6,y+15),w=2)
    if k==5:
        line(wood[0],(x+6,y+7),(x-7,y+17),w=3)
        line(wood[3],(x+6,y+7),(x-7,y+17))
        ball(x-7,y+17,5,4,wood);point(x-7,y+18,gold[3])
    ball(x,y+8,10,4,hat)
    ball(x,y-1,12,11,hat if k==4 else hair)
    ball(x+3,y+1,9,8,skin)
    oval(x+3,y+1,7,5,skin[3])
    ball(x-6,y+2,3,3,skin)
    for a in (-1,8):
        eye(x+a,y+1)
        line('#e17a56',(x+a-1,y+4),(x+a+1,y+4))
    line(hair[1],(x+3,y+5),(x+5,y+5))
    if k==3:
        ball(x+4,y+7,6,5,snow)
        for a in (1,7): ball(x+a,y+5,4,2,wool)
        for a in (-1,8): line(wool[3],(x+a-2,y-2),(x+a+1,y-3),w=2)
    if k!=3:
        for a,b in [(-7,-2),(-4,-5),(1,-6),(6,-6)]:
            ball(x+a,y+b,4,3,hair)
    if k==4:
        for j in range(4): ball(x-10+j,y-3+j*4,4,4,lilac)
        gem(x-7,y+9,gold)
        ball(x+6,y+17,8,4,wood)
        for a,b in [(2,15),(7,14),(11,15),(5,16),(9,17)]: ball(x+a,y+b,3,3,gold)
    elif k==5:
        ball(x-5,y-8,6,5,hair)
        line(red[2],(x-11,y-5),(x+10,y-7),w=2)
    else:
        ball(x,y-8,11,5,hat)
        ball(x,y-6,11,3,hat)
        for a in range(-8,10,4):
            line(wool[3],(x+a-1,y-6),(x+a,y-5),(x+a+1,y-6))
        if k==3:
            crystal(x-6,y-7,x-10,y-16,3,snow)
        else: gem(x+4,y-6,gold)

def beast(big):
    x=30+lean;y=(32 if big else 46)+bob
    h=x+(9 if big else 7);j=y-(11 if big else 2)
    p=snow if big else wood
    if big:
        tail=[(x-11,y+4),(x-19,y),(x-23,y-10-flap),(x-20,y-16-flap),(x-15,y-17-flap)]
        if hurt: tail=[(a+3,b) for a,b in tail]
        for c,w in [(ink,8),(ice[1],6),(snow[2],4)]: line(c,*tail,w=w)
        for a,b in tail[1:]: ball(a,b,3,3,blue)
    else: ball(x-10,y,4,3,wool)
    for s in (1,-1):
        for side in (1,-1):
            f=30+side*(10 if big else 6)+s*3+stride*s*side
            g=56-(lift if s*side>0 else drop)
            if act and side==1 and s==1: f+=8;g-=10
            r=5 if big else 2
            line(ink,(x+side*6,y+4),(f,g),w=r*2+1)
            line(p[1 if s==1 else 2],(x+side*6,y+4),(f,g),w=r*2-1)
            if not big:
                for step in range(11):
                    u=(x+side*6)*(10-step)+f*step
                    v=(y+4)*(10-step)+g*step
                    oval(u//10,v//10,2,2,ink)
                    oval(u//10,v//10,1,1,wood[1])
            ball(f,g,r+1,3,snow if big else hair)
            if big:
                for a in (-2,1,4):point(f+a,g+1,ice[0])
                oval(f,g-5,2,1,blue[0])
    ball(x,y+3,16 if big else 10,12 if big else 6,p)
    if big:
        for a,b in [(-11,3),(-6,7),(-4,-3),(-12,-2),(-8,0)]:
            oval(x+a,y+b,2,2,blue[0]);point(x+a,y+b,ice[1])
        for a,b in [(-21,1),(-17,-12),(-9,-18),(1,-18),(10,-15),(17,-8)]:
            crystal(h-3,j+10,h+a,j+b,6,ice)
        for a in (-10,-5,1,7):ball(h+a,j+11,7,7,ice)
        for a in (-10,9):
            ball(h+a,j-9,5,6,blue);oval(h+a,j-9,2,3,lilac[1])
    else:
        ball(h-2,j+6,7,3,sea);gem(h-2,j+8,gold)
        for a in (-7,6):ball(h+a,j-3,4,3,wood)
        for a in (5,-3):
            for u,v in [(0,-4),(-1,-8),(-4,-10),(-7,-9),(-8,-6)]:
                ball(h+a+u,j+v,2,2,wool);point(h+a+u,j+v-1,wool[3])
    ball(h,j,14 if big else 8,12 if big else 7,p)
    if big:
        for a,b in [(-9,-4),(-7,-7),(-4,-5),(8,-6),(11,-3),(-10,3),(11,4)]:
            oval(h+a,j+b,2,1,blue[0])
        for a in (-10,-5,0,5):
            crystal(h+a,j+17,h+a-4,j+8,4,ice)
        gem(h+2,j-6,sea)
        for a in (-4,8):
            oval(h+a,j+1,3,3,blue[0]);eye(h+a,j+1,sea)
            line(ink,(h+a-3,j-2 if a<0 else j),(h+a+3,j if a<0 else j-2),w=2)
        if act: ball(h+3,j+9,6,5,red)
        for a in (0,6):ball(h+a,j+6,5,4,snow)
        poly(ink,(h,j+4),(h+6,j+4),(h+3,j+7))
    else:
        for a in (-2,5):eye(h+a,j)
        ball(h+3,j+4,5,3,wool);line(hair[0],(h+3,j+3),(h+5,j+3))

def spirit(k):
    p=[lilac,sea,ice][k-6]
    x=32+lean;y=39+bob-(k==8)*3
    for s in (-1,1):
        f=32+s*(6+stride);g=56-(lift if s==1 else drop)
        if k!=7:
            line(ink,(x+s*5,y+12),(f,g),w=5)
            line(p[1],(x+s*5,y+12),(f,g),w=3)
            ball(f,g,5,3,gold if k==8 else lilac)
        else:
            ball(x+s*6,y+11,5,4,sea)
            ball(x+s*10,y+15-flap,2,2,ice)
    ball(x,y+6,12,12,p)
    if k==8:
        ball(x+2,y+8,9,9,snow)
        for a in (-4,1,6):
            line(ice[1],(x+a,y+10),(x+a+2,y+12),(x+a+4,y+10))
    for s in (-1,1):
        a=x+s*(14+stride);b=y+7-s*stride
        if act or hurt: a=x+s*17;b=y-4
        if k==6:
            crystal(a,b+7,a+s*4,b-10,7,lilac)
            crystal(a-2,b+7,a-4,b-5,4,ice)
        elif k==7: ball(a,b,5,5,sea)
        else:
            ball(a,b,5,9,ice)
            for i in range(3):line(snow[3],(a-2,b+i*3),(a+1,b+i*3+1))
    if k==6:
        for a,b in [(-8,-14),(1,-19),(8,-12)]: crystal(x,y,x+a,y+b,6,lilac)
        ball(x,y,12,10,lilac);ball(x+2,y+1,9,6,hair)
        for a in (-2,6):
            if hurt: line(white,(x+a-1,y),(x+a+1,y))
            else:oval(x+a,y+1,1,2,gold[2]);point(x+a,y,white)
        gem(x+2,y+12,ice)
    elif k==7:
        for i in range(5):ball(x-i*3,y-6-i*2,7-i,6-i,sea)
        ball(x,y,12,10,sea)
        for a in (-3,7):
            eye(x+a,y,blue);line(ink,(x+a-2,y-4),(x+a+1,y-3))
        line(ink,(x-2,y+4),(x+2,y+6),(x+7,y+3));point(x+5,y+5,white)
        for a,b in [(-17,-6),(15,-10),(-20,4)]:ball(x+a,y+b-flap,2,2,sea)
    else:
        for s in (-1,1):crystal(x+s*7,y,x+s*12,y-15,6,ice)
        ball(x,y,14,11,blue)
        for a in (-5,7):
            ball(x+a,y,7,8,snow);oval(x+a,y,4,5,gold[1])
            oval(x+a,y,3,4,gold[2]);eye(x+a+1,y,wood)
        gem(x+1,y+4,gold)
    if act:gem(x+22,y-10,gold)

def local(k,t):
    y=[28,29,28,30][k]+t
    coat=[red,wood,sea,lilac][k]
    trim=[sea,gold,gold,red][k]
    locks=snow if k==3 else hair
    for x in (27,37):
        ball(x,56,5,3,wood)
        ball(x-1,50,4,5,blue)
        line(wool[2],(x-4,53),(x+2,53))
    if k==2:
        ball(21,y+12,6,9,wood)
        ball(20,y+8,5,3,gold)
    if k==0:
        for i in range(5): ball(21-i%2,y+3*i,4,4,hair)
        gem(21,y+14,sea)
    if k==3: ball(30,y+6,14,16,trim)
    ball(32,y+13,10,10,coat)
    line(coat[0],(24,y+19),(40,y+19),w=3)
    line(trim[3],(25,y+19),(39,y+19))
    line(ink,(33,y+9),(33,y+18))
    for i in range(11,19,3): point(34,y+i,gold[3])
    if k==1:
        for x in (28,38):
            ball(x,y+13,4,8,blue)
            for j in (11,15,19):
                line(gold[2],(x-2,y+j-2),(x,y+j),(x+2,y+j-2))
                point(x,y+j-2,red[2])
    for s in (-1,1):
        a=32+s*12
        b=y+(16 if s<0 else 12-t)
        sleeve=wool if k==1 else coat
        for c,w in ((ink,8),(sleeve[1],6),(sleeve[2],3)):
            line(c,(32+s*8,y+10),(a,b),w=w)
        ball(a,b,3,3,blue if k==0 else skin)
    if k==0:
        line(ink,(48,59),(44,y+8),w=3)
        line(ice[2],(48,58),(44,y+9))
        line(ink,(45,56),(50,56))
        ball(32,y+8,10,4,sea)
        gem(29,y+10,snow)
    elif k==1:
        line(ink,(43,y+16),(51,y+3),w=4)
        line(wood[3],(43,y+15),(47,y+9),w=2)
        poly(ice[3],(47,y+8),(51,y+2),(50,y+8))
        ball(22,y+14,5,3,wood)
        line(gold[3],(20,y+13),(24,y+13))
    elif k==2:
        line(ink,(25,y+7),(32,y+16),(40,y+7),w=2)
        for x in (30,37):
            ball(x,y+14,3,5,blue)
            ball(x,y+17,3,3,ice)
    else:
        for s in (-1,1):
            line(ink,(32+s*9,y+7),(33,y+16),w=7)
            line(red[1],(32+s*9,y+7),(33,y+16),w=5)
            for i in (3,6,9): gem(33+s*i,y+16-i,gold)
        line(ink,(43,y+16),(51,y+3),w=3)
        line(ice[2],(43,y+15),(51,y+3))
        ball(52,y+2,5,3,ice)
        line(blue[0],(49,y+1),(55,y+1))
    ball(31,y-1,13,11,red if k==3 else locks)
    ball(35,y+1,9,8,skin)
    oval(35,y+1,7,5,skin[3])
    ball(25,y+2,3,3,skin)
    if k!=1: gem(25,y+5,gold)
    for x in (31,40):
        eye(x,y+1,sea if k==2 else wood)
        line(locks[1],(x-2,y-3),(x+1,y-3-k%2))
        line(skin[1],(x-1,y+4),(x+1,y+4))
        if k==3: d.ellipse((x-4,y-2,x+4,y+4),outline=wood[0])
    line(hair[1],(34,y+5),(35,y+6),(37,y+6),(38,y+5))
    for x,h in [(25,-3),(29,-6),(34,-7),(39,-7)]: ball(x,y+h,4,3,locks)
    if k==0:
        ball(31,y-10,12,5,wool)
        ball(31,y-7,13,3,wool)
        for x in range(22,43,4): line(wood[1],(x-1,y-7),(x,y-6),(x+1,y-7))
        line(ink,(23,y-8),(18,y-19),w=3)
        line(snow[3],(23,y-8),(18,y-19))
        gem(23,y-8,red)
    elif k==1:
        ball(31,y-9,12,7,sea)
        for x in range(23,41,4): line(sea[0],(x,y-12),(x-1,y-8))
        ball(31,y-6,13,3,blue)
        gem(39,y-6,gold)
    elif k==2:
        ball(19,y-3,5,6,hair)
        ball(31,y-10,11,6,gold)
        line(sea[0],(21,y-8),(41,y-8),w=3)
        ball(34,y-6,15,2,wool)
    else:
        for i in range(5): ball(20+i*2,y-2-i*2,3,3,red)
        gem(22,y-5,gold)

def wildlife(k,t):
    step=[0,1,0,-1][t]
    fur=ramp('54293a 894236 bd693e f5ab57')
    if k==14:
        y=40+abs(step)
        for x,s in [(21,1),(41,-1),(12,1),(32,-1)]:
            a=x+s*step*3
            ball(a,51,5,8,fur if x in (12,35) else hair)
            ball(a+1,57,5,2,hair)
            for i in (2,4): point(a+i,58,wool[2])
        ball(8,y,4,4,fur)
        ball(25,y,20,12,fur)
        ball(34,y-3,12,12,fur)
        oval(27,y,12,8,fur[1])
        for x in range(18,39,5):
            line(fur[2],(x,y-5),(x+2,y-3),(x+3,y-4))
        for x in (39,51):
            ball(x,y-10,4,4,fur)
            oval(x,y-10,2,2,hair[1])
        ball(45,y-2,11,10,fur)
        ball(52,y+2,7,5,wool)
        oval(57,y,3,2,ink)
        point(56,y-1,white)
        eye(47,y-3)
        line(ink,(54,y+2),(53,y+4),(50,y+4))
    elif k==15:
        y=39-step
        ball(21,53,10,4,fur)
        ball(29,47,11,12,fur)
        oval(33,48,6,9,wool[2])
        for x in (25,36): ball(x,57,5,2,hair)
        ball(28,y-9,4,4,wood)
        ball(35,y-3,10,9,fur)
        ball(41,y,6,4,wool)
        oval(45,y-2,2,1,ink)
        eye(36,y-5)
        line(white,(42,y+2),(42,y+4),w=2)
        for x in (31,40): ball(x,y+7,4,3,wood)
    elif k==16:
        y=32+abs(step)
        def wing(x,h,p):
            for i in range(6):
                a=x-3*i
                b=y+h-(i*abs(h)//12)*(1 if h>0 else -1)
                line(ink,(33-i,y),(a,b),w=6)
                line(p[1],(33-i,y),(a,b),w=4)
                line(p[2],(32-i,y),(a,b+(-3 if h>0 else 3)))
            poly(p[0],(23,y),(x-14,y+h//2),(x,y+h//2),(38,y))
            for i in range(4): ball(26+i*3,y+h//4,3,3,p)
        wing(49,[-21,-10,8,-10][t],hair)
        poly(ink,(7,y-6),(30,y-2),(30,y+3),(7,y+6))
        for j in (-3,0,3): line(wool[2],(9,y+j),(24,y),w=2)
        ball(33,y,16,6,wood)
        wing(30,[-24,-6,19,5][t],fur)
        ball(47,y-3,7,6,gold)
        poly(ink,(50,y-4),(58,y-3),(59,y+2),(56,y),(50,y))
        line(gold[2],(52,y-2),(57,y-2),(58,y))
        eye(49,y-4)
    else:
        y=[36,30,28,32][t]
        a=y+10+step*4
        poly(ink,(12,a-6),(25,y+4),(19,a+8),(15,a+1))
        poly(red[2],(14,a-4),(24,y+5),(19,a+6),(17,a))
        poly(ink,(24,y),(25,y-10),(35,y-5))
        line(sea[2],(26,y-7),(30,y-4),w=3)
        for i in range(6):
            ball(23+i*4,y+6-i*2,5+min(i,2),4+min(i,2),sea)
        poly(sea[1],(21,y+5),(29,y-2),(40,y-7),(43,y+1),(25,y+9))
        line(sea[2],(23,y+4),(31,y-1),(40,y-5),w=3)
        line(wool[3],(24,y+8),(34,y+5),(45,y-1),w=3)
        line(red[2],(23,y+6),(39,y-2),w=2)
        for i in range(6): point(25+i*3,y+2-i*2,ink)
        ball(44,y-5,7,6,sea)
        eye(45,y-7)
        line(ink,(47,y-3),(51,y-5))
        ball(34,y+6,4,2,red)
        for x,h in [(16,13),(23,18),(30,14)]: ball(x,y+h+t,2,2,ice)

def pony(frame):
    coat=ramp('632939 a34132 de7039 ffaf56')
    kick=(0,2,0,-2)[frame]
    # Far legs, then the feathered near pair.
    for x,k,far in [(21,kick,True),(40,-kick,True),(15,-kick,False),(37,kick,False)]:
        h=57-max(0,k)
        knee=x+(-3 if x<30 else 2)+k
        toe=x+2*k
        path=((x,38),(knee,48),(toe,h-1))
        for c,w in [(ink,6),(coat[0],4),(coat[1+int(not far)],2)]:
            line(c,*path,w=w)
        line(wool[1 if far else 3],(toe,h-4),(toe,h-2),w=3)
        d.rounded_rectangle((toe-2,h-1,toe+4,h+1),1,ink)
        line(blue[1],(toe,h-1),(toe+2,h-1))
    tail=((15,34),(9,33),(6,37),(5,45+kick),(4,48+kick))
    for c,w in [(ink,7),(hair[1],5),(hair[2],2)]:
        line(c,*tail,w=w)
    line(hair[3],(12,31),(8,32),(5,36))
    ball(26,37,17,9,coat)
    oval(16,38,6,6,coat[2])
    line(coat[3],(12,37),(14,34),(18,33),w=2)
    poly(ink,(31,34),(39,19),(47,18),(50,24),(44,40),(39,44),(34,44))
    poly(coat[1],(32,35),(41,20),(48,22),(43,40),(38,43),(34,42))
    poly(coat[2],(34,35),(42,21),(46,25),(42,37),(39,40))
    line(coat[3],(44,27),(42,34),(40,36))
    for x,y in [(36,28),(38,24),(41,20),(45,17)]:
        poly(ink,(x+5,y-2),(x-2,y-1),(x-6,y+6),(x+2,y+4))
        line(hair[2],(x+2,y),(x-1,y+1),(x-3,y+4),w=2)
    for x in (43,49):
        poly(ink,(x,21),(x-2,11),(x+4,15),(x+4,21))
        line(coat[2],(x,14),(x+2,18),w=2)
    ball(48,23,8,7,coat)
    poly(ink,(54,19),(61,28),(58,33),(51,32),(46,27))
    poly(coat[2],(53,20),(59,28),(53,31),(47,26))
    line(wool[3],(52,19),(53,23),(57,27),w=2)
    ball(56,29,5,4,wool)
    point(58,28,ink);line(ink,(55,31),(58,31))
    eye(50,22)
    line(red[0],(45,18),(46,27),(53,30),(57,25),w=2)
    line(red[2],(46,19),(47,26),(52,29))
    line(ink,(46,27),(39,32),(30,29))
    gem(46,27,gold)
    d.rounded_rectangle((19,28,35,41),3,ink)
    d.rounded_rectangle((20,29,34,40),2,gold[2])
    d.rectangle((21,30,33,38),sea[0])
    line(sea[2],(21,34),(24,37),(27,34),(30,37),(33,34))
    line(ink,(19,28),(23,30),(31,30),(35,27),w=4)
    line(wood[2],(19,27),(23,29),(31,29),(35,26))

def canoe():
    poly(ink,(2,38),(15,42),(47,42),(61,35),(59,44),(52,53),(45,56),(15,56),(6,50))
    poly(red[0],(4,40),(16,44),(47,44),(59,38),(57,45),(50,53),(15,54),(7,49))
    poly(red[2],(5,42),(17,45),(46,45),(58,40),(54,47),(45,50),(12,50))
    line(wood[2],(10,51),(43,52),(52,50))
    line(gold[2],(3,39),(15,43),(46,43),(60,36),w=2)
    line(wool[3],(4,39),(16,42),(46,42),(60,35))
    line(sea[0],(8,46),(16,48),(46,48),(56,44),w=2)
    for x in range(15,47,8): gem(x,48,gold)
    ball(57,41,3,3,sea)
    for x,y in [(7,53),(17,56),(39,56),(50,53),(56,49)]:
        line(ice[2],(x-4,y),(x+2,y),(x+4,y-2))
        line(white,(x,y),(x+2,y));point(x+4,y-4,white)

def gear(frame):
    if frame<4: pony(frame)
    elif frame==4: canoe()
    elif frame<7:
        h=55 if frame==5 else 8
        for c,w in [(ink,4),(gold[1],2),(gold[3],1)]:
            line(c,(8,32 if frame==6 else 17),(48,h),w=w)
        d.rounded_rectangle((41,h-3,55,h+3),2,ink)
        d.rectangle((43,h-2,53,h+1),wood[2])
        line(gold[3],(43,h-2),(53,h-2))
        for x in (44,52):line(red[0],(x,h-2),(x,h+1))
    else:
        d.rounded_rectangle((25,3,39,59),3,ink)
        d.rectangle((27,6,37,57),wood[0])
        d.rectangle((28,7,34,56),wood[1])
        for x,y,h in [(28,12,34),(30,22,12),(33,32,22),(36,15,19)]:
            line(wood[2],(x,y),(x,y+h))
        ball(32,6,7,4,wood)
        for y in (12,15,46,49):
            line(ink,(25,y),(39,y+1),w=4)
            line(gold[1],(25,y),(39,y+1),w=2)
            line(wool[2],(26,y-1),(34,y))
        gem(32,22,sea)

def athlete(frame):
    if frame>=4:
        x=(20,28,36,44)[frame-4]
        for c,w in [(ink,4),(wood[2],2),(gold[3],1)]:
            line(c,(32,21),(x,54),w=w)
        ball(x,52,4,7,gold)
        line(wood[1],(x,48),(x,56))
        return
    ski=frame>=2
    if ski:
        for s in (-1,1):
            x=32+s*9
            d.rounded_rectangle((x-4,32,x+4,59),4,ink)
            d.rounded_rectangle((x-3,33,x+3,58),3,sea[1])
            line(ice[3],(x-2,36),(x-2,55))
            line(red[2],(x-2,54),(x,56),(x+2,54),w=2)
            for c,w in [(ink,3),(ice[2],1)]:
                line(c,(32+s*10,36),(32+s*23,52),w=w)
            ball(32+s*22,50,3,2,red)
    for s in ([-1,1] if ski else [1]):
        x=32+s*9
        for c,w in [(ink,9),(blue[1],7),(blue[2],4)]:
            line(c,(32,39),(x,41),(x,49),w=w)
        d.rounded_rectangle((x-4,46,x+5,52),2,ink)
        d.rectangle((x-3,47,x+3,50),wood[1])
        line(gold[2],(x-2,48),(x+2,48))
        line(wool[2],(x,50),(x+3,50))
    torso=atlas.crop(((frame%2)*64,0,(frame%2+1)*64,52))
    tile.alpha_composite(torso,(0,-9))

atlas=Image.new('RGBA',(512,1280))
for row in range(20):
    for col in range(8):
        tile=Image.new('RGBA',(64,64));d=ImageDraw.Draw(tile)
        act=col==6;hurt=col==7
        bob=[0,1,1,-1,1,-1,0,2][col]
        lean=[0,0,1,0,-1,0,4,-4][col]
        stride=[0,0,3,0,-3,0,2,1][col]
        lift=3*(col==3);drop=3*(col==5)
        flap=[0,2,4,3,1,2,5,-1][col]
        if row < 2:leo(row==1)
        elif row in (3,4,5):human(row)
        elif row in (2,9):beast(row==9)
        elif row<10:spirit(row)
        else:
            hurt=False
            if row<14: local(row-10,col%2)
            elif row<18: wildlife(row,col%4)
            elif row==18: gear(col)
            else: athlete(col)
        left,top,right,bottom=tile.getbbox()
        assert left>0 and right<64 and top>0 and bottom<=60, (row,col,tile.getbbox())
        atlas.paste(tile,(col*64,row*64))
atlas.save(Path(__file__).resolve().parents[1]/'assets/cast.png')
