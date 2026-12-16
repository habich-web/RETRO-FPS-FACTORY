#!/usr/bin/env python3
"""Rank real wallQuad geometry submissions by potential visual obstruction.
A candidate is NOT proof of a visible defect: occlusion and camera pose matter.
"""
import argparse,csv,json,math
from collections import Counter
from pathlib import Path

def analyze(path):
    counts=Counter(); candidates=[]; seen=set(); total=0; invalid=0; warnings=[]; portal_surfaces=[]; solid_surfaces=[]
    with open(path,encoding="utf-8",newline="") as f:
        reader=csv.DictReader(f)
        required={"room","wall","neighbor","role","ax","ay","bx","by","low_a","low_b","high_a","high_b","material","width","max_height"}
        if not required.issubset(reader.fieldnames or []):
            raise ValueError("missing wall-audit columns")
        for row in reader:
            total+=1
            try:
                width=float(row["width"]);height=float(row["max_height"])
                coords=[float(row[k]) for k in ("ax","ay","bx","by","low_a","low_b","high_a","high_b")]
                if not all(math.isfinite(v) for v in coords+[width,height]) or width<0 or height<0:
                    raise ValueError("invalid dimensions")
            except (ValueError,TypeError):
                invalid+=1;continue
            try: neighbor = int(row["neighbor"])
            except (ValueError, TypeError): invalid += 1; continue
            role=row["role"];counts[role]+=1
            # The CSV can contain repeated frames; rank distinct surfaces only.
            key=(row["room"],row["wall"],neighbor,role,row["material"],tuple(round(v,3) for v in coords))
            if key in seen:continue
            seen.add(key)
            area=width*height
            # Track the actual emitted quad bounds. This identifies overlapping
            # surfaces, not a camera-visible obstruction or a known door aperture.
            surface={"room":row["room"],"wall":row["wall"],"neighbor":neighbor,"role":role,
                     "material":row["material"],"xy":coords[:4],"z":coords[4:]}
            if neighbor>=0 and role=="sector_wall_or_portal":portal_surfaces.append(surface)
            elif neighbor<0 and role=="sector_wall_or_portal":solid_surfaces.append(surface)
            # A full-height portal surface is much more relevant to the reported
            # doorway slab than an ordinary large solid exterior wall.
            portal_wall = neighbor >= 0 and role == "sector_wall_or_portal"
            tall = width >= .8 and height >= 2.4 and area >= 3
            priority = (100 if portal_wall and height >= 2.4 else 0) + (30 if role == "door_header_or_frame" and height >= 2.4 else 0) + min(area, 100)
            if tall:
                candidates.append({"room":row["room"],"wall":row["wall"],"neighbor":row["neighbor"],"role":role,"material":row["material"],"width":round(width,3),"height":round(height,3),"area":round(area,3),"priority":round(priority,3),"possible_portal_obstruction":portal_wall,"endpoints":coords[:4]})
    if total == 0 or not seen:
        raise ValueError("No valid renderer wall surfaces were captured; audit is incomplete")
    candidates.sort(key=lambda x:(x["priority"],x["area"]),reverse=True)
    # A portal wall and an opaque solid wall occupying the same segment and
    # overlapping vertically may indicate an ownership mismatch. Compare both
    # endpoint orientations; avoid treating nearby parallel walls as identical.
    def same_segment(a,b,tol=.025):
        x=a["xy"];y=b["xy"]
        return (all(abs(x[k]-y[k])<=tol for k in range(4)) or
                all(abs(x[k]-y[[2,3,0,1][k]])<=tol for k in range(4)))
    overlaps=[]
    for a in portal_surfaces:
        for b in solid_surfaces:
            if not same_segment(a,b):continue
            a_bottom=min(a["z"][:2]);a_top=max(a["z"][2:]);b_bottom=min(b["z"][:2]);b_top=max(b["z"][2:])
            shared=max(0,min(a_top,b_top)-max(a_bottom,b_bottom))
            if shared>=.25:
                overlaps.append({"portal_room":a["room"],"portal_wall":a["wall"],
                                 "solid_room":b["room"],"solid_wall":b["wall"],
                                 "vertical_overlap":round(shared,3),"segment":a["xy"]})
    overlaps.sort(key=lambda x:x["vertical_overlap"],reverse=True)
    return {"status":"DIAGNOSTIC_ONLY_NOT_VISUAL_VERIFICATION","rows":total,"invalid_rows":invalid,"unique_surfaces":len(seen),"roles":dict(counts),"large_surface_candidates":candidates[:60],"candidate_count_total":len(candidates),"possible_portal_obstruction_count":sum(c["possible_portal_obstruction"] for c in candidates),"priority_method":"Portal-wall full-height quads ranked above ordinary solid walls; candidate does not prove visibility or aperture overlap","suspicious_unowned":sum(1 for c in candidates if c["room"]=="-1" or c["wall"]=="-1"),"candidate_roles":dict(Counter(c["role"] for c in candidates)),"coincident_portal_solid_overlap_count":len(overlaps),"coincident_portal_solid_overlaps":overlaps[:60],"limitations":"WallQuad surfaces only; coincident overlaps are potential ownership conflicts, not proof of an actual doorway obstruction. No door aperture metadata, screen-space visibility, camera occlusion, or untextured GL_QUADS. Geometry candidates are NOT confirmed defects."}

def aperture_overlaps(wall_csv, aperture_csv, minimum_area=.02):
    """Compare emitted opaque wall quads to true doorway rectangles in XY/Z.

    Ignore narrow intentional jambs (<= 0.14m from either end) and the
    upper 0.12m frame trim. A hit is diagnostic evidence, not visual proof.
    """
    hits=[]; doors=[]
    with open(aperture_csv, newline="", encoding="utf-8") as stream:
        for row in csv.DictReader(stream):
            try:
                ax,ay,bx,by,lo,hi=(float(row[k]) for k in ("ax","ay","bx","by","floor","top"))
                length=math.hypot(bx-ax,by-ay)
                if length<=.3 or hi-lo<=.25:continue
                doors.append((row,ax,ay,bx,by,lo,hi,length))
            except (ValueError,KeyError):continue
    with open(wall_csv,newline="",encoding="utf-8") as stream:
        for wall in csv.DictReader(stream):
            try:
                x0,y0,x1,y1,z0,z1,z2,z3=(float(wall[k]) for k in ("ax","ay","bx","by","low_a","low_b","high_a","high_b"))
            except (ValueError,KeyError):continue
            for door,ax,ay,bx,by,lo,hi,length in doors:
                if wall["room"]!=door["room"] or wall["wall"]!=door["wall"]:continue
                dx=(bx-ax)/length;dy=(by-ay)/length
                # The quad must lie on the door boundary, not merely share an owner.
                if max(abs((x-ax)*dy-(y-ay)*dx) for x,y in ((x0,y0),(x1,y1)))>.025:continue
                a=(x0-ax)*dx+(y0-ay)*dy;b=(x1-ax)*dx+(y1-ay)*dy
                span=max(0,min(max(a,b),length-.14)-max(min(a,b),.14))
                vertical=max(0,min(max(z2,z3),hi-.12)-max(min(z0,z1),lo))
                if span*vertical>=minimum_area:
                    hits.append({"room":wall["room"],"wall":wall["wall"],"role":wall["role"],
                                 "material":wall["material"],"area_estimate":round(span*vertical,3),
                                 "horizontal_overlap":round(span,3),"vertical_overlap":round(vertical,3)})
    return sorted(hits,key=lambda hit:hit["area_estimate"],reverse=True)

def main():
    p=argparse.ArgumentParser();p.add_argument("csv",type=Path);p.add_argument("--output",type=Path,default=Path("reports/wall_surface_candidates.json"));p.add_argument("--apertures",type=Path);a=p.parse_args()
    report=analyze(a.csv)
    if a.apertures:
        if not a.apertures.is_file():
            raise FileNotFoundError(f"Missing door aperture evidence: {a.apertures}")
        report["door_aperture_overlap_candidates"]=aperture_overlaps(a.csv,a.apertures)
        report["door_aperture_overlap_count"]=len(report["door_aperture_overlap_candidates"])
        report["aperture_comparison"]="Actual emitted wallQuad geometry against generated door aperture coordinates; visual verification still required"
    a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2),encoding="utf-8")
    print(f"WALL_AUDIT rows={report['rows']} unique={report['unique_surfaces']} candidates={len(report['large_surface_candidates'])} report={a.output}")
if __name__=="__main__":main()
