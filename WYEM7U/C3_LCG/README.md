# C3 – Wrong Random Number Generator (WYEM7U)

Both programs take the six captured outputs (R995..R1000) as input, recover N, x, beta,
the current state and the seed R0, verify the capture, and compute R10000 two ways.

Expected result: R10000 = 48426555185338803997274038195979095489

## Python (3.8+, standard library only)
    cd python
    python c3_lcg_recover.py                       # built-in capture
    python c3_lcg_recover.py <v995> ... <v1000>    # six values as arguments
    python c3_lcg_recover.py --file outputs.txt    # one value per line

## C# / .NET 8 (Windows 11)
Build the single-file Windows executable (needs the .NET 8 SDK):
    cd csharp\src
    dotnet publish -c Release -r win-x64 --self-contained true -p:PublishSingleFile=true -o ..\publish
Run:
    ..\publish\C3.exe
    ..\publish\C3.exe <v995> ... <v1000>
    ..\publish\C3.exe --file ..\..\outputs.txt

## Second-LCG test
`test_other_lcg.txt` holds R995..R1000 of a different LCG with known parameters
(N = 2^127 - 1, x = 987654321987654321987654321, beta = 123456789123456789, R0 = 424242424242424242424242).
Regenerate it with `python python/make_test_lcg.py > test_other_lcg.txt`; both recoverers must print
those parameters back (screenshot 06).

## Not tracked in git (add to the submission zip)
- `csharp/publish/C3.exe` (built by the publish command above; `publish/` is gitignored)
- 20-second MP4 of C3.exe recovering R10000 (`*.mp4` is gitignored)
- C3 report PDF (operational risk + recommended PRNG)
