@echo off

echo Testing encryption...
encryptor.exe <<EOF
e
test.txt
encrypted.txt
3
mypassword
EOF

echo Testing decryption...
encryptor.exe <<EOF
d
encrypted.txt
decrypted.txt
3
mypassword
EOF

echo Comparing original and decrypted files...
fc test.txt decrypted.txt

if %errorlevel% equ 0 (
    echo Test passed: Original and decrypted files are identical.
) else (
    echo Test failed: Original and decrypted files differ.
)
