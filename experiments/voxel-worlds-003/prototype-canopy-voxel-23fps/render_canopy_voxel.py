from __future__ import annotations
import argparse, hashlib, json, math, statistics
from pathlib import Path
from PIL import Image, ImageDraw

W,H=320,240
SIDE=128
Q=256
Q15=32768
FOCAL=188
HORIZON=54
MAX_DEPTH=32
EYE_Q8=4*Q
FRAMES=36
SEED=0x51A7C0DE

# The native preview uses the same bounded fixed-point scene operations proposed
# for the target. Float is used only once to create the immutable sine table and
# sprite assets, not inside the per-column ray loop.
SIN=[round(math.sin(2*math.pi*i/256)*32767) for i in range(256)]
def sin_q15(phase:int)->int:
    phase &= 65535
    i=(phase>>8)&255
    f=phase&255
    a=SIN[i]; b=SIN[(i+1)&255]
    return a+((b-a)*f>>8)
def hash32(v:int)->int:
    v &= 0xffffffff
    v ^= v>>16; v=(v*0x7feb352d)&0xffffffff
    v ^= v>>15; v=(v*0x846ca68b)&0xffffffff
    return (v^(v>>16))&0xffffffff
def mixseed(x:int,y:int,seed:int=SEED)->int:
    return hash32(seed ^ ((x&0xffff)*0x45d9f3b) ^ ((y&0xffff)*0x119de1f3))
def clamp(v,a,b): return a if v<a else b if v>b else v

def centerline_q8(yq:int,preset:int=0)->int:
    phase=(yq*2)&65535
    if preset==1:
        bend=sin_q15(phase+6200)*(4*Q)//Q15 + sin_q15(phase*3+19100)*(3*Q)//Q15
    elif preset==2:
        bend=sin_q15(phase+27000)*(7*Q)//Q15 + sin_q15(phase*2+4300)*(2*Q)//Q15
    else:
        bend=sin_q15(phase)*(6*Q)//Q15 + sin_q15(phase*2+9100)*(2*Q)//Q15
    return 64*Q+bend
def shortest_q8(v:int)->int:
    v=((v+SIDE*Q//2)%(SIDE*Q))-SIDE*Q//2
    return v

def build_world(preset:int):
    height=[0]*(SIDE*SIDE)
    material=[0]*(SIDE*SIDE)
    # 4-bit material codes: packed forest floor, path, moss bank, stone lip.
    for y in range(SIDE):
        center=centerline_q8(y*Q,preset)>>8
        for x in range(SIDE):
            dx=abs(x-center); dx=min(dx,SIDE-dx)
            n=mixseed(x//4,y//4,SEED+preset*0x9e3779b9)
            stream_half=(1 if preset==1 else 3 if preset==2 else 2)+(mixseed(y//8,3,preset+17)&1)
            if dx<=stream_half:
                # A shallow blue-green creek gives the camera a clear centerline.
                h=Q*((132 if preset==1 else 158 if preset==2 else 146)+(n&35))//256
                mat=0 if ((n>>8)&15)<13 else 1
            elif dx<=stream_half+4:
                h=Q*(348+((n>>5)&31))//256
                mat=1 if ((n>>11)&7)<3 else 2
            elif dx<=stream_half+11:
                # Mossy block banks make the low route legible without cliffs.
                terrace=((dx-stream_half-1)//3)
                h=Q*(424+terrace*66+((n>>12)&23))//256
                mat=2 if terrace==0 else 3
            else:
                h=Q*(610+((n>>16)&43))//256
                mat=3 if ((n>>4)&7)==0 else 2
            i=y*SIDE+x
            height[i]=h
            material[i]=mat
    return height,material

WORLD_MAPS=[build_world(preset) for preset in range(3)]

def make_tree_sprite(width:int,height:int,variant:int)->tuple[Image.Image,Image.Image]:
    rgba=Image.new('RGBA',(width,height),(0,0,0,0))
    pix=rgba.load()
    center=width//2 + ((variant%3)-1)
    canopy_top=max(1,height//14)
    canopy_bottom=(height*63)//100
    # Four distinct voxel silhouettes: broadleaf, columnar, umbrella and
    # split crown. Integer ellipse tests leave stepped edges and no filtering.
    broad=(
        (center,height*29//100,max(2,width*21//50),max(3,height*20//100)),
        (width*31//100,height*44//100,max(2,width*25//100),max(3,height*20//100)),
        (width*69//100,height*43//100,max(2,width*26//100),max(3,height*22//100)),
        (center,height*52//100,max(2,width*20//100),max(2,height*15//100)),
    )
    if variant%4==0: lobes=broad
    elif variant%4==1:
        lobes=((center,height*23//100,max(2,width*22//100),max(3,height*18//100)),
               (center,height*39//100,max(2,width*31//100),max(3,height*22//100)),
               (center,height*54//100,max(2,width*39//100),max(3,height*15//100)))
    elif variant%4==2:
        lobes=((center,height*31//100,max(2,width*47//100),max(3,height*20//100)),
               (width*27//100,height*48//100,max(2,width*27//100),max(3,height*17//100)),
               (width*73//100,height*48//100,max(2,width*27//100),max(3,height*17//100)))
    else:
        lobes=((center,height*17//100,max(2,width*15//100),max(3,height*15//100)),
               (center,height*32//100,max(2,width*25//100),max(3,height*17//100)),
               (center,height*48//100,max(2,width*35//100),max(3,height*17//100)),
               (center,height*60//100,max(2,width*43//100),max(2,height*12//100)))
    for y in range(canopy_top,canopy_bottom):
      for x in range(width):
        inside=False
        for cx,cy,rx,ry in lobes:
            if ((x-cx)*100//max(1,rx))**2 + ((y-cy)*100//max(1,ry))**2 <= 10800:
                inside=True; break
        # Small cut-ins create the layered, chunky edge of voxel foliage.
        n=hash32(SEED ^ (variant*0x9e3779b9) ^ (x*271+y*353))
        if inside and ((n>>8)&31)!=0:
            top=(y*4<height*2)
            leaf_sets=(
                ((16,76,56,255),(31,117,73,255),(67,157,87,255),(153,199,113,255)),
                ((12,62,62,255),(22,104,90,255),(43,146,110,255),(126,190,137,255)),
                ((36,72,38,255),(62,112,47,255),(109,151,60,255),(193,195,112,255)),
                ((34,61,68,255),(42,96,96,255),(70,143,122,255),(177,190,131,255)),
            )
            shades=leaf_sets[variant%len(leaf_sets)]
            if top and ((n>>3)&7)<2: col=shades[3]
            elif ((x+y+variant)&7)<3: col=shades[1]
            elif ((n>>13)&15)<5: col=shades[2]
            else: col=shades[0]
            pix[x,y]=col
    # Branches and trunk in discrete tiers; all are baked once into read-only
    # sprite pixels and pasted 1:1 in the matching tier at runtime.
    trunk=(95,64,42,255); barklight=(145,96,57,255)
    tw=max(2,width//9)
    for y in range(height*48//100,height):
        for x in range(max(0,center-tw//2),min(width,center+(tw+1)//2)):
            pix[x,y]=barklight if (x-center+tw+y//5)%4==0 else trunk
    # Two angular branches interrupt the straight trunk silhouette.
    for t in range(max(1,width//10)):
        y=height*57//100+t
        for x in range(max(0,center-width*22//100+t),min(width,center-width*22//100+t+2)):
            pix[x,y]=(107,75,46,255)
        for x in range(max(0,center+width*16//100-t),min(width,center+width*16//100-t+2)):
            pix[x,y]=(107,75,46,255)
    mask=Image.new('L',(width,height),0)
    mp=mask.load()
    for y in range(height):
      for x in range(width): mp[x,y]=255 if pix[x,y][3] else 0
    return rgba,mask

SPRITE_DIMS=((47,96),(33,66),(19,40),(13,26))
SPRITE_VARIANTS=4
def make_sprite_spans(mask:Image.Image):
    px=mask.load(); spans=[]
    for y in range(mask.height):
        x=0
        while x<mask.width:
            while x<mask.width and px[x,y]==0: x+=1
            if x>=mask.width: break
            start=x
            while x<mask.width and px[x,y]!=0: x+=1
            spans.append((y,start,x))
    return tuple(spans)
def quantize_sprite(source:Image.Image,variant:int):
    leaf_sets=(
        ((16,76,56),(67,157,87),(120,83,52)),
        ((12,62,62),(43,146,110),(117,82,54)),
        ((36,72,38),(109,151,60),(123,82,49)),
        ((34,61,68),(70,143,122),(123,84,55)),
    )
    palette=leaf_sets[variant%len(leaf_sets)]
    src=source.load(); image=Image.new('RGBA',source.size,(0,0,0,0)); dst=image.load()
    mask=Image.new('L',source.size,0); mp=mask.load(); codes=[0]*(source.width*source.height)
    for y in range(source.height):
      for x in range(source.width):
        r,g,b,a=src[x,y]
        if not a: continue
        if r>80 and g<125: code=3
        elif g>140 or r>90: code=2
        else: code=1
        codes[y*source.width+x]=code
        c=palette[code-1]; dst[x,y]=(c[0],c[1],c[2],255); mp[x,y]=255
    row_stride=(source.width+3)//4
    packed=bytearray(row_stride*source.height)
    for y in range(source.height):
      for x in range(source.width):
        code=codes[y*source.width+x]
        packed[y*row_stride+(x>>2)] |= code << (6-2*(x&3))
    return image,mask,bytes(packed),row_stride
SPRITES={}
for variant in range(SPRITE_VARIANTS):
    for tier,(w,h) in enumerate(SPRITE_DIMS):
        source,_=make_tree_sprite(w,h,variant)
        sprite,mask,packed,stride=quantize_sprite(source,variant)
        SPRITES[(variant,tier)]=(sprite,mask,make_sprite_spans(mask),packed,stride)

SKY_STOPS=(
    ((4,20,29),(9,48,50),(72,125,91),(204,180,105)),
    ((13,20,31),(51,57,58),(133,113,73),(226,182,103)),
    ((3,11,28),(5,35,51),(30,91,103),(113,163,156)),
)
TERRAIN_PALETTES=(
    {'water':((10,55,57),(15,84,80),(26,119,107),(58,151,128),(110,176,137)),
     'stone':((45,62,48),(65,83,57),(91,107,66),(124,132,75)),
     'moss':((9,44,32),(16,68,42),(24,94,52),(37,121,65),(61,145,75))},
    {'water':((44,76,75),(77,111,94),(123,143,99),(169,166,100),(204,183,110)),
     'stone':((72,69,51),(101,91,61),(134,112,68),(168,139,79)),
     'moss':((30,55,37),(57,78,42),(93,106,49),(137,134,61),(176,159,77))},
    {'water':((5,37,57),(7,67,89),(11,102,126),(33,140,154),(81,174,165)),
     'stone':((26,47,58),(36,65,76),(55,88,95),(78,115,115)),
     'moss':((7,32,35),(12,52,49),(19,78,64),(28,102,76),(46,128,91))},
)

def lerp(a,b,t): return tuple((a[i]*(255-t)+b[i]*t+127)//255 for i in range(3))
def make_sky(preset:int)->Image.Image:
    top,middle,haze,light=SKY_STOPS[preset]
    sky=Image.new('RGB',(W,H)); sky_pix=sky.load()
    for y in range(H):
        if y < HORIZON-38: c=lerp(top,middle,clamp((y+10)*255//(HORIZON-28),0,255))
        elif y < HORIZON: c=lerp(middle,haze,(y-(HORIZON-38))*255//38)
        else: c=lerp(haze,light,clamp((y-HORIZON)*255//68,0,255))
        for x in range(W): sky_pix[x,y]=c
    return sky

SKYS=[make_sky(preset) for preset in range(3)]

def draw_terrain(frame:Image.Image,camera_y_q8:int,heading:int,preset:int,counts:dict):
    pix=frame.load()
    fx=sin_q15(heading)
    fy=sin_q15(heading+16384)
    rx=fy; ry=-fx
    height_map,material_map=WORLD_MAPS[preset]
    camera_x_q8=centerline_q8(camera_y_q8,preset)
    colors=TERRAIN_PALETTES[preset]
    haze=SKY_STOPS[preset][2]
    # 320 native output columns; 47 bounded map samples/column. Horizon and
    # eye height remain fixed to keep this an FPV flyover, not a zoom effect.
    for sx in range(W):
        offset=sx-W//2
        rayx=(fx*FOCAL+rx*offset)//FOCAL
        rayy=(fy*FOCAL+ry*offset)//FOCAL
        ceiling=H
        for step in range(2,MAX_DEPTH+1):
            counts['terrain_samples']+=1
            wxq=(camera_x_q8 + rayx*(step*Q)//Q15)&(SIDE*Q-1)
            wyq=(camera_y_q8 + rayy*(step*Q)//Q15)&(SIDE*Q-1)
            wx=wxq>>8; wy=wyq>>8
            idx=wy*SIDE+wx
            ground=height_map[idx]
            top=HORIZON + ((EYE_Q8-ground)*FOCAL)//(step*Q)
            if top>=ceiling: continue
            top=clamp(top,0,H)
            mat=material_map[idx]
            n=mixseed(wx,wy,SEED+preset*0x9e3779b9)
            if mat==0:
                # World-locked water facets shimmer as the low camera passes.
                ripple=(wx*5+wy*3)&15
                water=colors['water']; base=water[(n>>4)%len(water)]
                if ripple<3: base=lerp(base,water[-1],56)
                if ((wx+2*wy)&31)<2: base=lerp(base,water[0],58)
            elif mat==1:
                stone=colors['stone']; base=stone[(n>>10)%len(stone)]
                if ((wx*7+wy*11)&15)<2: base=lerp(base,stone[-1],48)
            elif mat==2:
                moss=colors['moss']; base=moss[(n>>7)%len(moss)]
            else:
                stone=colors['stone']; base=stone[(n>>10)%len(stone)]
            fog=clamp((step-20)*5,0,180)
            col=lerp(base,haze,fog)
            for py in range(top,ceiling):
                pix[sx,py]=col
                counts['terrain_pixel_writes']+=1
            counts['terrain_spans']+=1
            ceiling=top
            if ceiling<=HORIZON+1: break

def tree_anchors(preset:int):
    anchors=[]
    for row in range(0,SIDE,3):
        y=(row+((mixseed(0,row,SEED+preset*0x45d9f3b)>>8)%3)-1)&127
        center=centerline_q8(y*Q,preset)>>8
        for side in (-1,1):
            n=mixseed(row,side+2,SEED+preset*0x119de1f3)
            distance=(4 if preset==2 else 6 if preset==1 else 5)+((n>>5)%(13 if preset==2 else 12))
            x=(center+side*distance)&127
            variant=(n>>14)%4
            anchors.append((x*Q+Q//2,y*Q+Q//2,variant,n&0xffff))
        # One alternating understory tree adds a near/mid depth cue without
        # creating a continuous opaque wall.
        if (row//5)&1:
            n=mixseed(row,99,SEED+preset*0x119de1f3); side=-1 if n&1 else 1
            distance=3+((n>>8)%7)
            x=(center+side*distance)&127
            anchors.append((x*Q+Q//2,y*Q+Q//2,(n>>16)%4,n&0xffff))
    return anchors
ANCHOR_SETS=[tree_anchors(preset) for preset in range(3)]

def draw_trees(frame:Image.Image,camera_y_q8:int,heading:int,preset:int,counts:dict):
    fx=sin_q15(heading); fy=sin_q15(heading+16384); rx=fy; ry=-fx
    cx=centerline_q8(camera_y_q8,preset)
    height_map,_=WORLD_MAPS[preset]
    visible=[]
    anchors=ANCHOR_SETS[preset]
    for ax,ay,variant,noise in anchors:
        dx=shortest_q8(ax-cx); dy=shortest_q8(ay-camera_y_q8)
        forward=(dx*fx+dy*fy)>>15
        lateral=(dx*rx+dy*ry)>>15
        if forward<3*Q or forward>31*Q: continue
        screen_x=W//2+(FOCAL*lateral)//forward
        if screen_x<-38 or screen_x>W+38: continue
        # Select one of four pre-baked native sprite tiers. No runtime sprite
        # scaling, filtering, or framebuffer resolution reduction is used.
        tier=0 if forward<9*Q else 1 if forward<18*Q else 2 if forward<27*Q else 3
        img,mask,spans,packed,stride=SPRITES[(variant%SPRITE_VARIANTS,tier)]
        ground_q8=height_map[((ay>>8)&127)*SIDE+((ax>>8)&127)]
        bottom=HORIZON+((EYE_Q8-ground_q8)*FOCAL)//max(1,forward)
        x=screen_x-img.width//2; y=bottom-img.height
        visible.append((forward,tier,x,y,img,mask,spans,packed,stride))
    # Prefer a small number of near objects, then fill the remaining view with
    # medium/far silhouettes. These per-tier limits bound the sprite workload.
    tier_limits=(4,7,11,12)
    bounded=[]
    for tier,limit in enumerate(tier_limits):
        cohort=sorted((v for v in visible if v[1]==tier),key=lambda item:item[0])
        bounded.extend(cohort[:limit])
    visible=sorted(bounded,key=lambda item:item[0],reverse=True) # far to near
    for forward,tier,x,y,img,mask,spans,packed,stride in visible:
        # Sprite pixels above the horizon/background only. Full ground occlusion
        # is intentionally limited to the projected anchor floor line.
        x0=max(0,x); x1=min(W,x+img.width); y0=max(0,y); y1=min(H,y+img.height)
        if x0>=x1 or y0>=y1: continue
        counts['visible_trees']+=1
        src=img.load(); dst=frame.load()
        for sy,run0,run1 in spans:
            dy=y+sy
            if dy<y0 or dy>=y1: continue
            left=max(run0,x0-x); right=min(run1,x1-x)
            if left>=right: continue
            counts['sprite_span_tests']+=1
            for sx in range(left,right):
                dst[x+sx,dy]=src[sx,sy]
                counts['sprite_pixels']+=1
    counts['tree_candidates']=len(anchors)

def render(frame_index:int,preset:int=0)->tuple[Image.Image,dict]:
    camera_y_q8=(3*Q + frame_index*144)%(SIDE*Q)
    heading=math.atan2(centerline_q8(camera_y_q8+4*Q,preset)-centerline_q8(camera_y_q8-4*Q,preset),8*Q)
    heading_phase=round(heading*65536/(2*math.pi))&65535
    counts={'terrain_samples':0,'terrain_spans':0,'terrain_pixel_writes':0,
            'tree_candidates':0,'visible_trees':0,'sprite_span_tests':0,'sprite_pixels':0}
    frame=SKYS[preset].copy()
    draw_terrain(frame,camera_y_q8,heading_phase,preset,counts)
    draw_trees(frame,camera_y_q8,heading_phase,preset,counts)
    return frame,counts

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--frames',type=int,default=FRAMES)
    parser.add_argument('--preset',type=int,action='append',choices=range(3),help='repeat to render selected presets; defaults to all three')
    parser.add_argument('--outdir',type=Path,default=Path(__file__).parent/'evidence')
    args=parser.parse_args(); out=args.outdir.resolve(); out.mkdir(parents=True,exist_ok=True)
    presets=args.preset if args.preset is not None else [0,1,2]
    frames_by_preset={}; rows=[]
    for preset in presets:
        frames=[]
        for i in range(args.frames):
            img,c=render(i,preset); frames.append(img); rows.append({'preset':preset,'frame':i,**c})
        frames_by_preset[preset]=frames
        frames[0].save(out/f'preview-preset-{preset}.png')
        frames[0].save(out/f'motion-preset-{preset}.gif',save_all=True,append_images=frames[1:],duration=50,loop=0,optimize=False)
    frames=frames_by_preset[presets[0]]
    frames[0].save(out/'preview.png')
    frames[0].save(out/'motion.gif',save_all=True,append_images=frames[1:],duration=50,loop=0,optimize=False)
    # Each contact-sheet tile is an exact native 320x240 frame; no resampling.
    sheet=Image.new('RGB',(W*len(presets),H*2),(0,0,0))
    for col,preset in enumerate(presets):
        sheet.paste(frames_by_preset[preset][0],(col*W,0))
        sheet.paste(frames_by_preset[preset][-1],(col*W,H))
    sheet.save(out/'contact-sheet.png')
    atlas=Image.new('RGB',(sum(w for w,h in SPRITE_DIMS),SPRITE_VARIANTS*max(h for w,h in SPRITE_DIMS)),(2,11,15))
    asset_bytes=bytearray(); asset_rows=[]; atlas_y=0
    for variant in range(SPRITE_VARIANTS):
        atlas_x=0; row_height=0
        for tier,(w,h) in enumerate(SPRITE_DIMS):
            sprite,mask,spans,packed,stride=SPRITES[(variant,tier)]
            atlas.paste(sprite,(atlas_x,atlas_y),mask)
            asset_rows.append({'variant':variant,'tier':tier,'width':w,'height':h,'row_stride_bytes':stride,
                               'offset':len(asset_bytes),'bytes':len(packed),'row_spans':len(spans)})
            asset_bytes.extend(packed); atlas_x+=w; row_height=max(row_height,h)
        atlas_y+=row_height
    atlas.save(out/'sprite-atlas.png')
    (out/'sprite-atlas-2bpp.bin').write_bytes(asset_bytes)
    (out/'sprite-index.json').write_text(json.dumps({'encoding':'2bpp, two-bit palette indices; 0 transparent; row padded to byte boundary',
        'sprites':asset_rows,'total_bytes':len(asset_bytes),'row_span_descriptor_bytes_3_each':sum(r['row_spans'] for r in asset_rows)*3},indent=2)+'\n',encoding='utf-8')
    fields=('terrain_samples','terrain_spans','terrain_pixel_writes','visible_trees','sprite_span_tests','sprite_pixels')
    summary={k:{'mean':round(statistics.mean(r[k] for r in rows),2),'max':max(r[k] for r in rows),'min':min(r[k] for r in rows)} for k in fields}
    per_preset={}
    for preset in presets:
        selected=[r for r in rows if r['preset']==preset]
        per_preset[str(preset)]={k:{'mean':round(statistics.mean(r[k] for r in selected),2),'max':max(r[k] for r in selected),'min':min(r[k] for r in selected)} for k in fields}
    atlas_2bpp=sum(len(SPRITES[(v,t)][3]) for v in range(SPRITE_VARIANTS) for t in range(len(SPRITE_DIMS)))
    atlas_descriptor_bytes=sum(len(SPRITES[(v,t)][2])*3 for v in range(SPRITE_VARIANTS) for t in range(len(SPRITE_DIMS)))
    span_count_by_tier=[max(len(SPRITES[(v,t)][2]) for v in range(SPRITE_VARIANTS)) for t in range(len(SPRITE_DIMS))]
    span_cap=sum(limit*span_count_by_tier[t] for t,limit in enumerate((4,7,11,12)))
    target={
      'output':'native 320x240 RGB565 via scene-local color table; no image scaling',
      'arena_bytes':{'height_map':SIDE*SIDE,'material_nibbles':SIDE*SIDE//2,'native_indexed_frame':W*H,'total':SIDE*SIDE+SIDE*SIDE//2+W*H},
      'flash_sprite_bytes_2bpp_row_padded':atlas_2bpp,
      'flash_row_span_descriptors_bytes_3_each':atlas_descriptor_bytes,
      'operation_ceiling_per_frame':{'terrain_map_samples':W*(MAX_DEPTH-1),'visible_tree_candidates':max(len(a) for a in ANCHOR_SETS),'billboard_caps_by_tier':{'near_47x96':4,'mid_33x66':7,'far_19x40':11,'tiny_13x26':12},'maximum_sprite_span_tests':span_cap,'maximum_sprite_pixel_writes':4*47*96+7*33*66+11*19*40+12*13*26,'native_output_pixels':W*H},
      'strict_qualification_gate':{'metric':'inter-present interval','maximum_us_each_sample':50000,
        'required':'every sample in every preset','result':'not measured; root owns physical qualification'},
      'evidence_boundary':'Host fixed-point projection model and source/work-count evidence only; not a CYD build or physical FPS measurement.'}
    report={'schema':1,'scene':'Canopy voxel corridor','presets':presets,'preset_names':['Mosslight Creek','Amberbreak Shallows','Deep Canopy Basin'],'seed':SEED,'frames_per_preset':args.frames,'size':[W,H],'camera':'low forward route, centerline-following, 0.56 world cells/frame','terrain_depth_samples':MAX_DEPTH-1,'sprites_prebaked_no_runtime_scale':True,'counts':summary,'per_preset':per_preset,'per_frame':rows,'target_budget':target}
    (out/'work-counts.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    (out/'work-counts.csv').write_text('preset,frame,'+','.join(fields)+'\n'+'\n'.join(','.join(str(r[k]) for k in ('preset','frame')+fields) for r in rows)+'\n',encoding='utf-8')
    (out/'sha256.json').write_text(json.dumps({p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(out.iterdir()) if p.is_file()},indent=2)+'\n',encoding='utf-8')
    print(json.dumps({'preview':str(out/'preview.png'),'contact_sheet':str(out/'contact-sheet.png'),'motion':str(out/'motion.gif'),'counts':summary,'per_preset':per_preset,'target_budget':target},indent=2))
if __name__=='__main__': main()
