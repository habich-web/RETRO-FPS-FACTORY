"""Spatial diagnostic of green/cyan regions and pass omissions.

Works on existing 24-bit BMP captures, with no third-party dependencies.
Occlusion and exposure remain confounders: pass deltas are not ownership.
"""
import json
import sys
from pathlib import Path
from cathedral_visual_audit import read_bmp

CAMERA = 'cathedral_room27_junction'
PASSES = ('solid_walls', 'portals', 'ceiling', 'vault_roof', 'lighting', 'decoration')
GRID_X, GRID_Y = 8, 6

def pixels(path):
    data, off, w, h, stride, top_down = read_bmp(Path(path))
    result = []
    for y in range(h):
        row = off + (y if top_down else h - y - 1) * stride
        result.append([(data[row+x*3+2],data[row+x*3+1],data[row+x*3]) for x in range(w)])
    return result

def is_green(rgb):
    r,g,b=rgb
    return g>=70 and g>r*1.32 and g>b*1.15

def make_bmp(path, rgb):
    h=len(rgb);w=len(rgb[0]);stride=(w*3+3)&~3
    header=bytearray(54)
    header[:2]=b'BM'
    import struct
    struct.pack_into('<I',header,2,54+stride*h)
    struct.pack_into('<I',header,10,54)
    struct.pack_into('<I',header,14,40)
    struct.pack_into('<ii',header,18,w,h)
    struct.pack_into('<HH',header,26,1,24)
    output=bytearray(header)
    for row in reversed(rgb):
        for r,g,b in row:output.extend((b,g,r))
        output.extend(b'\0'*(stride-w*3))
    Path(path).write_bytes(output)

def analyze(folder):
    folder=Path(folder)
    base_path=folder/(CAMERA+'.bmp')
    base=pixels(base_path)
    h=len(base);w=len(base[0]);step=max(1,min(w,h)//240)
    heat=[];grid=[[{'green':0,'total':0} for _ in range(GRID_X)] for _ in range(GRID_Y)]
    for y in range(h):
        row=[]
        for x in range(w):
            v=is_green(base[y][x]);row.append((235,50,50) if v else tuple(int(t*.32) for t in base[y][x]))
            if x%step==0 and y%step==0:
                cell=grid[min(GRID_Y-1,y*GRID_Y//h)][min(GRID_X-1,x*GRID_X//w)]
                cell['total']+=1;cell['green']+=int(v)
        heat.append(row)
    make_bmp(folder/'cathedral_green_location_map.bmp',heat)
    regions=[{'column':x,'row':y,'green_percent':round(100*grid[y][x]['green']/max(1,grid[y][x]['total']),2)} for y in range(GRID_Y) for x in range(GRID_X)]
    comparisons=[]
    for name in PASSES:
        path=folder/(CAMERA+'_without_'+name+'.bmp')
        if not path.exists():
            comparisons.append({'pass':name,'status':'missing'});continue
        other=pixels(path)
        if len(other)!=h or len(other[0])!=w:raise ValueError('Pass image dimensions mismatch: '+name)
        before=after=removed=added=changed=0
        for y in range(0,h,step):
            for x in range(0,w,step):
                a=is_green(base[y][x]);b=is_green(other[y][x]);before+=a;after+=b
                removed+=int(a and not b);added+=int(b and not a)
                changed+=int(sum(abs(t-u) for t,u in zip(base[y][x],other[y][x]))>=45)
        comparisons.append({'pass':name,'status':'measured','green_removed_pixels':removed,'green_revealed_pixels':added,'net_green_change_pixels':removed-added,'changed_pixels':changed,'sample_step':step})
    report={'camera':CAMERA,'image_dimensions':[w,h],'grid_dimensions':[GRID_X,GRID_Y],
            'regions':regions,'pass_pixel_transitions':comparisons,
            'heatmap':'cathedral_green_location_map.bmp',
            'caution':'Red marks green-classified pixels. Pass removal can reveal other surfaces; transitions do not establish geometric ownership.'}
    (folder/'cathedral_spatial_diagnostics.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    return report

if __name__=='__main__':
    print('SPATIAL DIAGNOSTICS:',analyze(sys.argv[1])['heatmap'])
