#!/usr/bin/env python3
"""Host-only native 320x240 voxel rift causeway concept; not CYD timing."""
import argparse, csv, hashlib, json, math
from pathlib import Path
from PIL import Image, ImageDraw

W,H,SIDE,FOCAL,HORIZON,CAM_H = 320,240,128,142,72,16
MAX_DEPTH = 96
PRESETS = [
    ("amber-rift",0xA31F2D49,3,{"sky":(50,25,43),"fog":(57,33,43),"lava":(255,100,20),"floor":(53,38,42),"bank":(87,47,38),"strata":(137,74,42),"wall":(91,49,48),"dust":(135,89,64),"glass":(253,194,92),"arch":(167,82,45),"glint":(255,155,61),"top":(6,11,25)}),
    ("blue-glass-rift",0x57B14E21,4,{"sky":(15,64,83),"fog":(20,72,83),"lava":(42,221,211),"floor":(31,58,67),"bank":(30,73,85),"strata":(42,118,128),"wall":(32,66,88),"dust":(55,96,109),"glass":(143,255,242),"arch":(31,109,135),"glint":(97,238,229),"top":(4,13,27)}),
    ("cinder-crown",0xC47E219B,3,{"sky":(54,14,41),"fog":(62,18,43),"lava":(255,58,46),"floor":(52,28,48),"bank":(85,35,47),"strata":(125,45,69),"wall":(71,31,66),"dust":(128,48,66),"glass":(255,143,99),"arch":(120,40,73),"glint":(239,85,101),"top":(11,7,22)}),
]
# m: lava/floor/bank/strata/wall/dust/glass
NAMES=("lava","floor","bank","strata","wall","dust","glass")
def mix(v):
    v &= 0xffffffff; v ^= v>>16; v=(v*0x7feb352d)&0xffffffff; v^=v>>15; v=(v*0x846ca68b)&0xffffffff
    return (v^(v>>16))&0xffffffff
def noise(seed,z,y,scale=1):
    return mix(seed^(z//scale)*0x45d9f3b^(y//scale)*0x119de1f3)&255
def center(seed,z):
    z &= 127
    return (64+int(3.5*math.sin(z*math.tau/128))+int(1.5*math.sin(z*math.tau/43+1.1))+(noise(seed,z,0,8)>>6)-2)&127
def delta(a,b):
    d=(a-b)&127
    return d-128 if d>63 else d
def world(seed,width):
    heights=[0]*(SIDE*SIDE); mats=[0]*(SIDE*SIDE)
    for z in range(SIDE):
        c=center(seed,z)
        for y in range(SIDE):
            d=abs(delta(y,c)); coarse=noise(seed,z,y,16); med=noise(seed^0x68bc21eb,z,y,8); fine=noise(seed^0x02e5be93,z,y,2)
            i=z*SIDE+y; wob=(noise(seed^0xa5a5f00d,z,y,4)>>6)-2
            if delta(y,(c+wob)&127)==0: h,m=4+fine//128,0
            elif d<=width: h,m=7+med//42,1
            elif d<=width+2: h,m=10+med//30,2
            elif d<=width+7:
                t=d-width-2; h=(12+t*3+med//48+fine//120)//4*4; m=3 if t<3 else 2
            elif d<=width+17:
                t=(d-width-7)//2; h=(26+t*4+coarse//42+med//90)//4*4; m=3 if t&1 else 4
            elif d<=width+31: h=(50+coarse//11+med//28)//8*8; m=5 if coarse>190 else 4
            else: h=(24+coarse//11+med//28)//8*8; m=5 if coarse>150 else 4
            k=mix(seed^(z//7)*0x9e3779b9^(y//3)*0x85ebca6b)
            if width+8<=d<=width+18 and k%37==0: h=min(112,h+24+((k>>8)&15)); m=6
            heights[i]=min(127,h); mats[i]=m
    return heights,mats
def lerp(a,b,t):
    t=max(0,min(255,t)); return tuple((a[k]*(255-t)+b[k]*t+127)//255 for k in range(3))
def shade(pal,hs,ms,z,y,dep,frame):
    i=z*SIDE+y; m=ms[i]; color=pal[NAMES[m]]
    if m==0: color=tuple(min(255,c*(128+28+((frame*11+z*7+y*13)&63))//128) for c in color)
    else:
        slope=hs[((z+1)&127)*SIDE+y]-hs[z*SIDE+((y+1)&127)]
        grain=(mix(z*719^y*313^(frame>>2))>>28)&7; q=max(62,min(184,128+slope*3+grain-3))
        color=tuple(min(255,c*q//128) for c in color)
        if m==3 and ((z*3+y*5+hs[i])&15)<2: color=tuple(min(255,c*170//128) for c in color)
    return lerp(color,pal["fog"],min(205,dep*3))
def draw_arches(draw,pal,camz):
    n=0
    for anchor in (95,59,23): # distant first
        dep=(anchor-camz)&127
        if not 12<=dep<=MAX_DEPTH: continue
        top=[]; bot=[]
        for lat in range(-8,9,2):
            x=W//2+lat*FOCAL//dep
            htop=30+max(0,8-abs(lat)); ytop=HORIZON-(htop-CAM_H)*FOCAL//dep
            ybot=HORIZON-(22-CAM_H)*FOCAL//dep
            top.append((x,ytop)); bot.append((x,ybot))
        draw.polygon(top+list(reversed(bot)),fill=pal["arch"])
        draw.line(top,fill=pal["glint"],width=max(1,4*FOCAL//dep))
        draw.line(bot,fill=pal["glint"],width=max(1,2*FOCAL//dep))
        for lat in (-8,8):
            x=W//2+lat*FOCAL//dep; yt=HORIZON-(30-CAM_H)*FOCAL//dep; yb=HORIZON-(5-CAM_H)*FOCAL//dep
            draw.line((x,yt,x,yb),fill=pal["arch"],width=max(2,5*FOCAL//dep)); n+=1
        n+=18
    return n
def frame(seed,width,pal,hs,ms,n):
    image=Image.new("RGB",(W,H),(0,0,0)); draw=ImageDraw.Draw(image)
    for y in range(H):
        c=lerp(pal["top"],pal["sky"],y*255//HORIZON) if y<=HORIZON else lerp(pal["sky"],pal["fog"],min(190,(y-HORIZON)*2))
        draw.line((0,y,W-1,y),fill=c)
    camz=(n*2)&127; camy=center(seed,camz); yaw=center(seed,camz+1)-center(seed,camz-1)
    spans=0; samples=writes=projected=0
    for x in range(W):
        ray=((x-W//2)*256//FOCAL)+yaw*24
        ceiling=H
        for dep in range(2,MAX_DEPTH+1,2):
            z=(camz+dep)&127; lane=center(seed,z); y=(lane*256+ray*dep)&32767; y=(y>>8)&127; i=z*SIDE+y
            h=hs[i]; top=HORIZON-(h-CAM_H)*FOCAL//dep
            if top<ceiling:
                top=max(0,top)
                if top<ceiling:
                    draw.line((x,top,x,ceiling-1),fill=shade(pal,hs,ms,z,y,dep,n))
                    writes+=ceiling-top; spans+=1; projected+=1
                    ceiling=top
            samples+=1
            if ceiling==0: break
    spans+=draw_arches(draw,pal,camz)
    crack=HORIZON+38+int(5*math.sin(n*.11))
    for dx in (-3,2): draw.line((W//2+dx,crack,W//2+dx+1,H-1),fill=pal["lava"])
    return image,{"frame":n,"scene":"","camera_z":camz,"camera_y":camy,"yaw_delta":yaw,"map_samples":samples,"projected_columns":projected,"span_calls_including_arch":spans+2,"estimated_overdraw_pixel_writes":writes,"output_pixels":W*H,"state_bytes_target_estimate":16384+8192+W*H,"sha256_rgb":hashlib.sha256(image.tobytes()).hexdigest()}
def main():
    ap=argparse.ArgumentParser(); ap.add_argument("--frames",type=int,default=36); ap.add_argument("--frame-ms",type=int,default=50); ap.add_argument("--outdir",type=Path,default=Path(__file__).parent/"generated"); a=ap.parse_args()
    if a.frames<1: raise SystemExit("--frames must be positive")
    a.outdir.mkdir(parents=True,exist_ok=True); sheet=Image.new("RGB",(W*2,H*2),(0,0,0)); allrows=[]
    for pi,(name,seed,width,pal) in enumerate(PRESETS):
        hs,ms=world(seed,width); imgs=[]; rows=[]
        for f in range(a.frames):
            im,row=frame(seed,width,pal,hs,ms,f); row["scene"]=name; imgs.append(im); rows.append(row); allrows.append(row)
        sheet.paste(imgs[0],((pi%2)*W,(pi//2)*H))
        imgs[0].save(a.outdir/f"{name}-native-320x240.png")
        imgs[0].save(a.outdir/f"{name}-motion.gif",save_all=True,append_images=imgs[1:],duration=a.frame_ms,loop=0,optimize=True,disposal=2)
        with (a.outdir/f"{name}-work-counts.csv").open("w",newline="",encoding="utf-8") as f:
            w=csv.DictWriter(f,fieldnames=list(rows[0])); w.writeheader(); w.writerows(rows)
        summary={"scene":name,"frames":a.frames,"native_resolution":[W,H],"map_cells":SIDE*SIDE,"height_bytes":16384,"packed_material_bytes":8192,"indexed_frame_bytes":W*H,"target_state_bytes_estimate":16384+8192+W*H,"max_map_samples_per_frame":max(r["map_samples"] for r in rows),"mean_map_samples_per_frame":sum(r["map_samples"] for r in rows)/len(rows),"mean_estimated_overdraw_writes_per_frame":sum(r["estimated_overdraw_pixel_writes"] for r in rows)/len(rows),"first_frame_sha256_rgb":rows[0]["sha256_rgb"],"last_frame_sha256_rgb":rows[-1]["sha256_rgb"],"physical_fps":None}
        (a.outdir/f"{name}-summary.json").write_text(json.dumps(summary,indent=2)+"\n",encoding="utf-8")
    sheet.save(a.outdir/"three-presets-contact-sheet-640x480.png")
    (a.outdir/"all-frame-work-counts.json").write_text(json.dumps({"scope":"host work-counts only; not CYD cycles/FPS","frames_per_preset":a.frames,"frames":allrows},indent=2)+"\n",encoding="utf-8")
    print(f"Rendered {len(PRESETS)} presets x {a.frames} native 320x240 frames to {a.outdir}")
    for name,*_ in PRESETS:
        d=json.loads((a.outdir/f"{name}-summary.json").read_text())
        print(f"{name}: {d['target_state_bytes_estimate']} B proposed state, {d['mean_map_samples_per_frame']:.0f} map samples/frame, {d['mean_estimated_overdraw_writes_per_frame']:.0f} overdraw writes/frame")
if __name__=="__main__": main()



