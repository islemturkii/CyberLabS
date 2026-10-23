// C3 - Wrong random number generator: LCG recovery from six consecutive outputs (WYEM7U)
// Same method as the Python version:
//   t_i = R_(i+1) - R_i,  u_i = t_(i+2)*t_i - t_(i+1)^2,  N = gcd(u_i),
//   x = t1 * t0^-1 mod N,  beta = R_996 - x*R_995 mod N,
//   seed R0 by stepping back, R10000 by forward iteration AND by affine jump-ahead.
// Usage:  C3.exe                         (built-in capture)
//         C3.exe v995 v996 ... v1000     (any six consecutive outputs)
//         C3.exe --file outputs.txt      (one value per line)
using System;
using System.Collections.Generic;
using System.IO;
using System.Numerics;

namespace C3
{
    internal static class Program
    {
        static readonly string[] Captured =
        {
            "318299696046626711999483884417707397410",
            "223126820549839627128440081760318882590",
            "213779838576419924058445070747843858054",
            "273896330851058260072572556597768371988",
            "283300543419363368127996527206050875551",
            "253788207843902719792307804826244049535",
        };

        const int FirstIndex = 995;
        const int Target = 10000;

        // C# % keeps the sign of the dividend, so normalise into [0, m)
        static BigInteger Mod(BigInteger a, BigInteger m)
        {
            BigInteger r = BigInteger.Remainder(a, m);
            return r.Sign < 0 ? r + m : r;
        }

        // extended Euclid: a^-1 mod m
        static BigInteger Inverse(BigInteger a, BigInteger m)
        {
            BigInteger oldR = Mod(a, m), r = m, oldS = 1, s = 0;
            while (!r.IsZero)
            {
                BigInteger q = BigInteger.Divide(oldR, r);
                (oldR, r) = (r, oldR - q * r);
                (oldS, s) = (s, oldS - q * s);
            }
            if (oldR != BigInteger.One) throw new ArithmeticException("value is not invertible modulo N");
            return Mod(oldS, m);
        }

        static BigInteger Iterate(BigInteger v, BigInteger x, BigInteger b, BigInteger n, int steps)
        {
            for (int i = 0; i < steps; i++) v = Mod(x * v + b, n);
            return v;
        }

        // (A, C) with LCG^k(R) = A*R + C mod N, by square-and-multiply on affine maps
        static (BigInteger, BigInteger) Jump(BigInteger x, BigInteger b, BigInteger n, long k)
        {
            BigInteger aT = 1, cT = 0, a = x, c = b;
            while (k > 0)
            {
                if ((k & 1) == 1)
                {
                    cT = Mod(a * cT + c, n);
                    aT = Mod(a * aT, n);
                }
                c = Mod(a * c + c, n);
                a = Mod(a * a, n);
                k >>= 1;
            }
            return (aT, cT);
        }

        static int Main(string[] args)
        {
            List<BigInteger> r = new List<BigInteger>();
            try
            {
                IEnumerable<string> source = Captured;
                if (args.Length == 2 && args[0] == "--file") source = File.ReadAllLines(args[1]);
                else if (args.Length > 0) source = args;
                foreach (string s in source)
                    if (s.Trim().Length > 0) r.Add(BigInteger.Parse(s.Trim()));
            }
            catch (Exception e)
            {
                Console.Error.WriteLine("could not read input: " + e.Message);
                return 1;
            }
            if (r.Count != 6)
            {
                Console.Error.WriteLine("exactly six consecutive outputs are required");
                return 1;
            }

            Console.WriteLine("=== C3 LCG recovery (C#/.NET) - WYEM7U ===");
            for (int i = 0; i < 6; i++) Console.WriteLine($"R{FirstIndex + i} = {r[i]}");

            BigInteger[] t = new BigInteger[5];
            for (int i = 0; i < 5; i++) t[i] = r[i + 1] - r[i];
            BigInteger n = BigInteger.Zero;
            for (int i = 0; i < 3; i++)
            {
                BigInteger u = t[i + 2] * t[i] - t[i + 1] * t[i + 1];
                Console.WriteLine($"u{i} = {u}");
                n = BigInteger.GreatestCommonDivisor(n, BigInteger.Abs(u));
            }
            BigInteger max = r[0];
            foreach (BigInteger v in r) if (v > max) max = v;
            if (n <= max)
            {
                Console.Error.WriteLine("recovery failed: gcd is not larger than the outputs");
                return 1;
            }

            BigInteger x, b;
            try
            {
                x = Mod(t[1] * Inverse(t[0], n), n);
                b = Mod(r[1] - x * r[0], n);
            }
            catch (ArithmeticException e)
            {
                Console.Error.WriteLine("recovery failed: " + e.Message);
                return 1;
            }
            Console.WriteLine($"N    = {n}");
            Console.WriteLine($"x    = {x}");
            Console.WriteLine($"beta = {b}");

            BigInteger state = r[0];
            bool ok = true;
            for (int i = 1; i < 6; i++)
            {
                state = Mod(x * state + b, n);
                bool match = state == r[i];
                ok &= match;
                Console.WriteLine($"check R{FirstIndex + i}: {(match ? "OK" : "MISMATCH")}");
            }
            if (!ok) return 1;

            BigInteger xInv = Inverse(x, n), seed = r[0];
            for (int i = 0; i < FirstIndex; i++) seed = Mod((seed - b) * xInv, n);
            Console.WriteLine($"seed R0 = {seed}");
            Console.WriteLine($"current state R{FirstIndex + 5} = {r[5]}");

            BigInteger viaIteration = Iterate(r[5], x, b, n, Target - (FirstIndex + 5));
            var (aJ, cJ) = Jump(x, b, n, Target);
            BigInteger viaJump = Mod(aJ * seed + cJ, n);
            Console.WriteLine($"R{Target} by iteration    = {viaIteration}");
            Console.WriteLine($"R{Target} by jump-ahead   = {viaJump}");
            Console.WriteLine($"methods agree: {viaIteration == viaJump}");
            Console.WriteLine();
            Console.WriteLine($"R{Target} = {viaIteration}");
            return viaIteration == viaJump ? 0 : 1;
        }
    }
}
