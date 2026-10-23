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
