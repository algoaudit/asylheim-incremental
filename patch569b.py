"""569b: drawSkirt sloped top (end edges). Both mains, byte-exact."""
import pathlib
WT = pathlib.Path(r"G:\Arnold\VS-Code\Asylheim-PS2\worktrees\569")
OLD = "        wallQuad(-b->hx,b->hx,b->cen[2]-b->hz-0.03f,b->cen[2]+b->hz+0.03f,tint,mat,light);"
NEW = """        float dz569=(float)(signed char)b->col.blue*0.025f; // 569: Oberkante folgt der Dachneigung (Endkante), Langkante dz=0
        float topM569=b->cen[2]+b->hz+0.03f, bot569=b->cen[2]-b->hz-0.03f;
        float A[3],B[3],C[3],D[3];
        wpt(-b->hx,0.0f,bot569,A);wpt(b->hx,0.0f,bot569,B);wpt(b->hx,0.0f,topM569+dz569*0.5f,C);wpt(-b->hx,0.0f,topM569-dz569*0.5f,D);
        float tile569=texTileWorld[mat];
        float uv569[4][2]={{-b->hx/tile569,-bot569/tile569},{b->hx/tile569,-bot569/tile569},{b->hx/tile569,-topM569/tile569},{-b->hx/tile569,-topM569/tile569}};
        int rr569,gg569,bb569;shadeCol(tint,light,false,rr569,gg569,bb569);
        face4(A,B,C,D,uv569,mat,rr569,gg569,bb569);"""
for name in ["play469_main.cpp", "pV30r_main.cpp"]:
    p = WT / name
    raw = p.read_bytes()
    o = OLD.encode(); n = NEW.replace("\n", "\r\n").encode()
    assert raw.count(o) == 1, (name, raw.count(o))
    p.write_bytes(raw.replace(o, n))
    print(name, "ok")
print("PATCH569B OK")
