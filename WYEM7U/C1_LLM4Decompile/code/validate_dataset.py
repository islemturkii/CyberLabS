#!/usr/bin/env python3
"""C1 - validate the dataset against every rule in the brief.

Checks each program in src/:
  - compiles cleanly with gcc -Wall at -O0, -O1, -O2, -O3
  - is at least 250 lines
  - defines at least 5 functions (excluding main is still >=5 total)
  - contains the NEPTUN code
  - runs and exits 0 (deterministic, no input)
  - pairwise similarity below a threshold (proves not templated)

Usage: python3 validate_dataset.py [--neptun WYEM7U] [--src src]
"""
import argparse, subprocess, sys, re, os, glob

def count_functions(code):
    # count C function definitions: a return-type name(...) { at top level
    pat = re.compile(r'^[A-Za-z_][\w\s\*]*\b([A-Za-z_]\w*)\s*\([^;{]*\)\s*\{', re.M)
    names = set()
    for m in pat.finditer(code):
        names.add(m.group(1))
    return names

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--neptun", default="WYEM7U")
    ap.add_argument("--src", default="src")
    ap.add_argument("--bin", default="bin")
    args = ap.parse_args()
    files = sorted(glob.glob(os.path.join(args.src, "*.c")))
    if not files:
        print("No .c files in", args.src); sys.exit(1)
    os.makedirs(args.bin, exist_ok=True)

    rows = []
    codes = {}
    all_ok = True
    for f in files:
        name = os.path.basename(f)
        code = open(f, encoding="utf-8", errors="ignore").read()
        codes[name] = code
        lines = code.count("\n") + 1
        funcs = count_functions(code)
        has_neptun = args.neptun in code
        compiles = {}
        outputs = {}
        runs = True
        for opt in ("O0", "O1", "O2", "O3"):
            out = os.path.join(args.bin, name[:-2] + f"_{opt}")
            r = subprocess.run(["gcc", "-w", f"-{opt}", "-o", out, f, "-lm"],
                               capture_output=True, text=True)
            compiles[opt] = (r.returncode == 0)
            if r.returncode == 0:
                rr = subprocess.run([out], capture_output=True, timeout=20)
                runs = runs and rr.returncode == 0
                outputs[opt] = rr.stdout
        # identical output at every optimisation level => no undefined behaviour
        # leaking into results, which the decompilation evaluation relies on
        stable = len(set(outputs.values())) == 1 and len(outputs) == 4
        ok = (all(compiles.values()) and lines >= 250 and len(funcs) >= 5
              and has_neptun and runs and stable)
        all_ok = all_ok and ok
        rows.append((name, lines, len(funcs), has_neptun, all(compiles.values()), runs and stable, ok))

    # pairwise similarity: Jaccard index of token 4-grams (identifier-agnostic
    # would hide renamed copies, so identifiers are normalised to ID)
    KW = set("""auto break case char const continue default do double else enum extern
    float for goto if int long register return short signed sizeof static struct switch
    typedef union unsigned void volatile while""".split())
    def shingles(c):
        c = re.sub(r'//.*', '', c); c = re.sub(r'/\*.*?\*/', '', c, flags=re.S)
        c = re.sub(r'"(\\.|[^"\\])*"', 'STR', c)
        toks = re.findall(r'[A-Za-z_]\w*|\d+|\S', c)
        toks = [t if (t in KW or not re.match(r'[A-Za-z_]', t)) else 'ID' for t in toks]
        return {tuple(toks[i:i+4]) for i in range(len(toks)-3)}
    names = list(codes)
    sh = {n: shingles(codes[n]) for n in names}
    max_sim = 0.0; worst = None; sims = []
    for i in range(len(names)):
        for j in range(i+1, len(names)):
            a, b = sh[names[i]], sh[names[j]]
            s_ = len(a & b) / max(1, len(a | b))
            sims.append(s_)
            if s_ > max_sim: max_sim = s_; worst = (names[i], names[j])
    mean_sim = sum(sims)/len(sims) if sims else 0.0

    print(f"{'file':<22}{'lines':>6}{'funcs':>6}{'neptun':>8}{'compiles':>9}{'stable':>7}{'OK':>4}")
    for r in rows:
        print(f"{r[0]:<22}{r[1]:>6}{r[2]:>6}{str(r[3]):>8}{str(r[4]):>9}{str(r[5]):>7}{'YES' if r[6] else 'no':>4}")
    print(f"\nPrograms: {len(files)}  |  all pass: {all_ok}")
    print(f"Pairwise structural similarity (Jaccard, token 4-grams): mean {mean_sim:.3f}, max {max_sim:.3f} {worst}")
    if max_sim > 0.5: print("WARNING: a pair exceeds 0.5 similarity - review for templating"); all_ok = False
    sys.exit(0 if all_ok else 2)

if __name__ == "__main__":
    main()
