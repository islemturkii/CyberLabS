<?php
// C8 - tests: vulnerable vs corrected implementation, side by side.
// Usage: php tests.php      (exit code 0 = all tests passed)

require __DIR__ . '/fixed.php';

$stored = "0e00000000000000000000000000000000000000000000000000000000000000";
function vulnerable(string $p, string $s): bool { return $s == hash('sha256', $p); }

$magic   = "TyNOQHUS";                 // SHA-256 = 0e + 62 digits
$correct = "Demo-Passw0rd!2026";        // password of the new demo record
$tmp = sys_get_temp_dir() . '/c8_test_credential.json';
$algo = defined('PASSWORD_ARGON2ID') ? PASSWORD_ARGON2ID : PASSWORD_BCRYPT;
file_put_contents($tmp, json_encode(['user' => 'ELTE', 'hash' => password_hash($correct, $algo)]));

$cases = [
    // [description, actual, expected]
    ["vulnerable: magic input",            vulnerable($magic, $stored),          true ],
    ["vulnerable: random wrong password",  vulnerable("hello123", $stored),      false],
    ["fixed: correct password",            login($correct, $tmp),                true ],
    ["fixed: magic input",                 login($magic, $tmp),                  false],
    ["fixed: wrong password",              login("hello123", $tmp),              false],
    ["fixed: one-character change",        login("Demo-Passw0rd!2027", $tmp),    false],
    ["fixed: empty password",              login("", $tmp),                      false],
    ["fixed: same password -> new salt",   password_hash($correct, $algo) !== password_hash($correct, $algo), true],
];

$fail = 0;
printf("%-38s %-8s %-8s %s\n", "Test", "Result", "Expected", "Status");
foreach ($cases as [$name, $got, $want]) {
    $ok = ($got === $want);
    $fail += $ok ? 0 : 1;
    printf("%-38s %-8s %-8s %s\n", $name, var_export($got, true), var_export($want, true), $ok ? "PASS" : "FAIL");
}
unlink($tmp);
echo $fail === 0 ? "\nAll tests passed.\n" : "\n$fail test(s) FAILED.\n";
exit($fail === 0 ? 0 : 1);
