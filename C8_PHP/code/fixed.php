<?php
// C8 - secure replacement, part 2: verify a login against the stored record.
// Usage: php fixed.php "<password>"    (or run without argument to be prompted)
// The comparison goes through password_verify(), which re-derives the hash with
// the record's own salt and parameters and compares in constant time.
// No raw digest is ever compared with == or ===.

function login(string $password, string $recordFile): bool {
    $record = json_decode(file_get_contents($recordFile), true);
    return password_verify($password, $record['hash']);
}

if (basename($argv[0] ?? '') === 'fixed.php') {
    $input = $argv[1] ?? readline("Please enter your password: ");
    echo login($input, __DIR__ . '/credential.json') ? "Access GRANTED\n" : "Access DENIED\n";
}
