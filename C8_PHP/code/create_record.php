<?php
// C8 - secure replacement, part 1: create a credential record.
// Usage: php create_record.php "<new password>"   -> writes credential.json
// password_hash() generates a fresh random salt for every call and stores the
// algorithm, cost parameters, salt and hash together in one string.

$password = $argv[1] ?? readline("New password: ");
$algo = defined('PASSWORD_ARGON2ID') ? PASSWORD_ARGON2ID : PASSWORD_BCRYPT;
$record = ['user' => 'ELTE', 'hash' => password_hash($password, $algo)];
file_put_contents(__DIR__ . '/credential.json', json_encode($record, JSON_PRETTY_PRINT) . "\n");
echo "Algorithm : ", password_get_info($record['hash'])['algoName'], "\n";
echo "Record    : ", $record['hash'], "\n";
