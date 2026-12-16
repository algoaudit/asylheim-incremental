"""V22-Messauswertung (VPS python3): cam502 | standard | stackb | ride | coll.
Gibt key=value-Zeilen aus (Kette parst sie) plus JSON in eine Zeile am Ende."""
import json, pathlib, re, statistics, sys

FRAME = re.compile(r"frame (\d+) .*?ms_tot=([0-9.]+) max_ms=([0-9.]+)")
DROP = re.compile(r"\bdropped=(\d+)")
PKDROP = re.compile(r"\bpkdrop=(\d+)")
TC = re.compile(r"tcUp=(\d+) tcMiss=(\d+) tcSkip=(\d+) tcRes=(\d+)")
CAM = re.compile(r"cam502 (\d+) (\d+) ([0-9.]+) (\d+) (\d+) (\d+)")


def frame_lines(text):
    out = []
    for ln in text.splitlines():
        m = FRAME.search(ln)
        if m:
            tc = TC.search(ln)
            dm = DROP.search(ln)
            pm = PKDROP.search(ln)
            out.append({
                'frame': int(m.group(1)), 'ms': float(m.group(2)),
                'max_ms': float(m.group(3)),
                'dropped': int(dm.group(1)) if dm else -1,
                'pkdrop': int(pm.group(1)) if pm else -1,
                'tcUp': int(tc.group(1)) if tc else -1,
                'tcMiss': int(tc.group(2)) if tc else -1,
                'tcSkip': int(tc.group(3)) if tc else -1,
                'tcRes': int(tc.group(4)) if tc else -1,
            })
    return out


def tlb_count(text):
    return text.count('TLB Miss') + text.count('TLB miss')


def emit(d):
    for k, v in d.items():
        print(f"{k}={v}")
    print(json.dumps(d))


def cmd_standard(path):
    text = pathlib.Path(path).read_text('utf8', errors='replace')
    fl = frame_lines(text)
    ms = [f['ms'] for f in fl if f['frame'] >= 1]
    d = {
        'n_frames': len(ms),
        'median_ms': round(statistics.median(ms), 3) if ms else -1,
        'max_ms': max(ms) if ms else -1,
        'steady_max_ms': max((f['max_ms'] for f in fl), default=-1),
        'dropped_max': max((f['dropped'] for f in fl), default=-1),
        'pkdrop_max': max((f['pkdrop'] for f in fl), default=-1),
        'tcskip_windows': sum(1 for f in fl if f['tcSkip'] > 0),
        'tcup_max': max((f['tcUp'] for f in fl), default=-1),
        'tcres_last': fl[-1]['tcRes'] if fl else -1,
        'tlb': tlb_count(text),
    }
    emit(d)


def cmd_cam502(path):
    text = pathlib.Path(path).read_text('utf8', errors='replace')
    lines = text.splitlines()
    first_cam = next((i for i, ln in enumerate(lines) if 'cam502 ' in ln), len(lines))
    std_ms = []
    cams = {}
    tc_all = []
    for ln in lines[:first_cam]:
        m = FRAME.search(ln)
        if m:
            std_ms.append(float(m.group(2)))
    for ln in lines:
        cm = CAM.search(ln)
        if cm:
            cams.setdefault(int(cm.group(1)), []).append(float(cm.group(3)))
        fm = FRAME.search(ln)
        if fm:
            tc = TC.search(ln)
            if tc:
                tc_all.append((int(fm.group(1)), int(tc.group(1)), int(tc.group(2)), int(tc.group(3)), int(tc.group(4))))
    med = {k: round(statistics.median(v), 3) for k, v in sorted(cams.items())}
    d = {
        'standard_median_ms': round(statistics.median(std_ms), 3) if std_ms else -1,
        'standard_n': len(std_ms),
        'haupt_tag_ms': med.get(4, -1),
        'haupt_nacht_ms': med.get(5, -1),
        'wand_tag_ms': med.get(6, -1),
        'cam_medians': med,
        'tc_windows': len(tc_all),
        'tcskip_windows': sum(1 for t in tc_all if t[3] > 0),
        'tcup_max': max((t[1] for t in tc_all), default=-1),
        'tcmiss_max': max((t[2] for t in tc_all), default=-1),
        'tlb': tlb_count(text),
    }
    emit(d)


def cmd_stackb(outdir):
    dpath = pathlib.Path(outdir)
    text = (dpath / 'emulog.txt').read_text('utf8', errors='replace') if (dpath / 'emulog.txt').exists() else ''
    qa = re.findall(r'QA505 (\d+) (\d+) (\d+) (\d+)', text)
    scenes = sorted({int(q[0]) for q in qa})
    dropped_max = max((int(q[3]) for q in qa), default=-1)
    fl = frame_lines(text)
    nonblack = {}
    try:
        from PIL import Image
        for n in range(6):
            p = dpath / f'szene{n}.png'
            if p.exists():
                im = Image.open(p).convert('L')
                px = list(im.getdata())
                nonblack[n] = round(100.0 * sum(1 for v in px if v > 8) / max(1, len(px)), 2)
            else:
                nonblack[n] = -1
    except Exception as e:
        nonblack = {'error': str(e)}
    d = {
        'scenes': scenes,
        'qa505_lines': len(qa),
        'qa505_dropped_max': dropped_max,
        'frame_dropped_max': max((f['dropped'] for f in fl), default=-1),
        'frame_pkdrop_max': max((f['pkdrop'] for f in fl), default=-1),
        'tlb': tlb_count(text),
        'pak_probe_ok': 1 if 'pak probe ok=1' in text else 0,
        'nonblack': nonblack,
    }
    emit(d)


def cmd_ride(path):
    text = pathlib.Path(path).read_text('utf8', errors='replace')
    dists = [float(x) for x in re.findall(r'ride505 .*?dist=([0-9.]+)', text)]
    steps = [float(x) for x in re.findall(r'ride505 .*?maxstep=([0-9.]+)', text)]
    fl = frame_lines(text)
    emit({
        'ride_lines': len(dists),
        'ride_dist_max': max(dists) if dists else -1,
        'ride_maxstep': max(steps) if steps else -1,
        'frame_dropped_max': max((f['dropped'] for f in fl), default=-1),
        'frame_pkdrop_max': max((f['pkdrop'] for f in fl), default=-1),
        'tlb': tlb_count(text),
    })


def cmd_coll(path):
    text = pathlib.Path(path).read_text('utf8', errors='replace')
    done = re.search(r'COLL505 done footmin=([0-9.\-]+) bullimin=([0-9.\-]+)', text)
    foot = [float(x) for x in re.findall(r'COLL505 foot .*?dist=([0-9.\-]+)', text)]
    bulli = [float(x) for x in re.findall(r'COLL505 bulli .*?dist=([0-9.\-]+)', text)]
    emit({
        'coll_done': 1 if done else 0,
        'foot_min_done': float(done.group(1)) if done else -1,
        'bulli_min_done': float(done.group(2)) if done else -1,
        'foot_min_lines': min(foot) if foot else -1,
        'bulli_min_lines': min(bulli) if bulli else -1,
        'foot_lines': len(foot),
        'bulli_lines': len(bulli),
        'tlb': tlb_count(text),
    })


def cmd_tour508(outdir):
    dpath = pathlib.Path(outdir)
    text = (dpath / 'emulog.txt').read_text('utf8', errors='replace') if (dpath / 'emulog.txt').exists() else ''
    qa = re.findall(r'QA508 (\d+) (\d+) (\d+) (\d+)', text)
    scenes = sorted({int(q[0]) for q in qa})
    fl = frame_lines(text)
    nonblack = {}
    try:
        from PIL import Image
        for n in range(4):
            p = dpath / f'szene{n}.png'
            if p.exists():
                im = Image.open(p).convert('L')
                px = list(im.getdata())
                nonblack[n] = round(100.0 * sum(1 for v in px if v > 8) / max(1, len(px)), 2)
            else:
                nonblack[n] = -1
    except Exception as e:
        nonblack = {'error': str(e)}
    emit({
        'scenes': scenes,
        'qa508_lines': len(qa),
        'qa508_dropped_max': max((int(q[3]) for q in qa), default=-1),
        'frame_dropped_max': max((f['dropped'] for f in fl), default=-1),
        'frame_pkdrop_max': max((f['pkdrop'] for f in fl), default=-1),
        'tlb': tlb_count(text),
        'warn_cpuboxes': text.count('WARN cpuBoxes'),
        'nonblack': nonblack,
    })


if __name__ == '__main__':
    mode = sys.argv[1]
    if mode == 'standard':
        cmd_standard(sys.argv[2])
    elif mode == 'cam502':
        cmd_cam502(sys.argv[2])
    elif mode == 'stackb':
        cmd_stackb(sys.argv[2])
    elif mode == 'ride':
        cmd_ride(sys.argv[2])
    elif mode == 'coll':
        cmd_coll(sys.argv[2])
    elif mode == 'tour508':
        cmd_tour508(sys.argv[2])
    else:
        raise SystemExit('mode? ' + mode)
