<?php
// C8 - original vulnerable code, copied unchanged from the course PDF
$ELTE_hashed_password=
"0e00000000000000000000000000000000000000000000000000000000000000";
$mypassword = readline("Please enter your password: ");
if ($ELTE_hashed_password == hash('sha256',$mypassword))
{echo "Access GRANTED\n";}
else {echo "Access DENIED\n";}
?>
