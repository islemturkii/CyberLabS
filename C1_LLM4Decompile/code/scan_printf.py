#!/usr/bin/env python3
"""Heuristic scan for unspecified argument evaluation order inside printf-family calls.
Flags a printf statement when
  (a) a call inside it takes &v and v is also read elsewhere in the same argument list, or
  (b) it contains two or more calls to functions whose names suggest state changes."""
import re, sys, glob
MUT = re.compile(r'\b(\w*(pop|push|next|rand|rnd|roll|alloc|insert|delete|put|step|apply|undo|redo|coin|uniform|pcg|xor|draw|shuffle)\w*)\s*\(')
files = sorted(glob.glob(sys.argv[1] if len(sys.argv) > 1 else 'src/*.c'))
hits = 0
for f in files:
    code = open(f).read()
    for m in re.finditer(r'\b(s?n?printf|fprintf)\s*\(', code):
        i = m.end(); depth = 1
        while depth and i < len(code):
            if code[i] == '(': depth += 1
            elif code[i] == ')': depth -= 1
            i += 1
        stmt = code[m.start():i]
        body = re.sub(r'"(\\.|[^"\\])*"', '""', stmt)
        line = code.count('\n', 0, m.start()) + 1
        for v in set(re.findall(r'&\s*(\w+)', body)):
            rest = re.sub(r'&\s*' + v + r'\b', '', body)
            if re.search(r'(?<![\w.>])' + v + r'\b', rest):
                print(f"{f}:{line}: &{v} passed and {v} read in same printf"); hits += 1
        calls = [c[0] for c in MUT.findall(body)]
        if len(calls) >= 2:
            print(f"{f}:{line}: several state-changing calls {calls}"); hits += 1
print(f"{hits} potential issues")
