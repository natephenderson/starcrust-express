from PIL import Image, ImageDraw, ImageFont
import csv, os
W='work/T-109/'
def fnt(s):
    try: return ImageFont.truetype("arial.ttf",s)
    except Exception: return ImageFont.load_default()
def sheet(out, rows, title):
    H=520; pad=16; top=64; lab=30
    imgs=[]
    for l,r,ll,rl in rows:
        a=Image.open(W+l).convert("RGB"); b=Image.open(W+r).convert("RGB")
        imgs.append((a.resize((int(a.width*H/a.height),H)),b.resize((int(b.width*H/b.height),H)),ll,rl))
    wa=max(a.width for a,_,_,_ in imgs); wb=max(b.width for _,b,_,_ in imgs)
    im=Image.new("RGB",(wa+wb+pad*3,top+len(imgs)*(H+lab+pad)),(30,30,34)); d=ImageDraw.Draw(im)
    d.text((pad,16),title,fill="white",font=fnt(30))
    y=top
    for a,b,ll,rl in imgs:
        d.text((pad,y),"LOCAL  FLUX.2 klein 4B  "+ll,fill=(255,200,80),font=fnt(20))
        d.text((pad*2+wa,y),"NANO BANANA PRO  "+rl,fill=(120,220,255),font=fnt(20))
        im.paste(a,(pad,y+lab)); im.paste(b,(pad*2+wa,y+lab)); y+=H+lab+pad
    os.makedirs(W+'compare',exist_ok=True); im.save(W+'compare/'+out)
sheet('compare_tunnel.png',[('local/tunnel/tunnel_101.png','nano_banana/tunnel/tunnel_1.jpg','seed 101','take 1')],'Tunnel interior, chase camera')
sheet('compare_junction.png',[('local/junction/junction_201.png','nano_banana/junction/junction_2.jpg','seed 201','take 2')],"Peppy Plorzod's junction start")
sheet('compare_enforcer.png',[('local/enforcer_34/enforcer_34_302.png','nano_banana/enforcer_34/enforcer_34_1.jpg','front 3/4','front 3/4'),('local/enforcer_side/enforcer_side_501.png','nano_banana/enforcer_side/enforcer_side_1.jpg','side','side')],'Enforcer patrol saucer, two views')
rows=list(csv.DictReader(open(W+'spend_log.csv')))
print(len(rows), round(sum(float(r['est_cost_usd']) for r in rows),4), set(r['status'] for r in rows))
