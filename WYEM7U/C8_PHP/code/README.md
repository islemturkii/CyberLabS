# C8 - Wrong implementation (PHP magic hash)

Requirements: PHP 8.x CLI. No extra packages.

| File | Purpose |
| --- | --- |
| vulnerable.php | Original code from the brief, unchanged |
| verifier.php | Shows input, SHA-256 digest, how PHP reads both values, == / === / hash_equals results, final message |
| create_record.php | Secure replacement: creates a salted Argon2id (or bcrypt) record in credential.json |
| fixed.php | Secure replacement: verifies a login with password_verify() |
| tests.php | Side-by-side tests of the vulnerable and corrected implementations |

## Reproduce

    php vulnerable.php                 # type: TyNOQHUS   -> Access GRANTED
    php vulnerable.php                 # type: hello123   -> Access DENIED
    php verifier.php TyNOQHUS          # accepted input, digest, comparison results
    php verifier.php hello123          # rejected branch
    php create_record.php "Demo-Passw0rd!2026"
    php fixed.php TyNOQHUS             # -> Access DENIED
    php fixed.php "Demo-Passw0rd!2026" # -> Access GRANTED
    php tests.php                      # all tests pass, exit code 0

Accepted input: TyNOQHUS
SHA-256(TyNOQHUS) = 0e66298694359207596086558843543959518835691168370379069085300385
(Publicly documented magic hash: https://github.com/spaze/hashes/blob/master/sha256.md ,
verified locally with verifier.php.)
