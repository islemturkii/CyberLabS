<?php
// C8 - local verifier for the vulnerable comparison.
// Usage: php verifier.php "<password>"
// Shows: input, computed SHA-256, how PHP reads both strings, loose (==) and
// strict (===) results, and the message the original code would print.

$stored = "0e00000000000000000000000000000000000000000000000000000000000000";
$input  = $argv[1] ?? readline("Password: ");
$digest = hash('sha256', $input);

$isMagic = (bool) preg_match('/^0e[0-9]+$/', $digest);

echo "Input                : ", $input, "\n";
echo "Stored value         : ", $stored, "\n";
echo "SHA-256(input)       : ", $digest, "\n";
echo "Stored is numeric    : ", var_export(is_numeric($stored), true), "  -> as number: ", (float) $stored, "\n";
echo "Digest is numeric    : ", var_export(is_numeric($digest), true), ($isMagic ? "  -> as number: " . (float) $digest : ""), "\n";
echo "stored == digest     : ", var_export($stored == $digest, true), "   (loose, used by the original code)\n";
echo "stored === digest    : ", var_export($stored === $digest, true), "  (strict)\n";
echo "hash_equals()        : ", var_export(hash_equals($stored, $digest), true), "  (strict, constant-time)\n";
echo "Application message  : ", ($stored == $digest ? "Access GRANTED" : "Access DENIED"), "\n";
