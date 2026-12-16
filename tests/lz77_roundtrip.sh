#!/bin/bash
# Round-trip tests for LZ77 on single files. $1 = path to binary
CX=$(realpath "$1"); T=$(mktemp -d); cd "$T"
pass=0; fail=0
ok(){ echo "PASS $1"; pass=$((pass+1)); }
bad(){ echo "FAIL $1"; fail=$((fail+1)); }

# Test files: edge cases, repetitive, random, text, binary
: > empty.bin
printf 'a' > one.bin
printf 'ab' > two.bin
printf 'abc' > three.bin
printf 'aaaa' > four_same.bin
printf 'abcabcabcabcabcabcabc' > overlap.txt
head -c 100000 /dev/zero > zeros.bin
head -c 300000 /dev/urandom > random.bin
python3 -c "import sys;sys.stdout.buffer.write(bytes(range(256))*40)" > allbytes.bin
for i in $(seq 1 3000); do echo "line $i: the quick brown fox jumps over the lazy dog"; done > text.txt
# a repeat that is further back than the 32 KB window, and one just inside it
python3 -c "
import os,sys
a=os.urandom(1000); sys.stdout.buffer.write(a+os.urandom(40000)+a+os.urandom(31000)+a)" > far.bin
cp "$CX" program.exe

for f in *.bin *.txt program.exe; do
  "$CX" c lz77 "$f" "$f.lz" >/dev/null && "$CX" d lz77 "$f.lz" "$f.back" >/dev/null && cmp -s "$f" "$f.back" \
    && ok "$f ($(stat -c %s "$f") -> $(stat -c %s "$f.lz") bytes)" || bad "$f"
done

# Damaged files must be rejected, never crash
"$CX" c lz77 text.txt t.lz >/dev/null
size=$(stat -c %s t.lz); crash=0; acc=0
for ((n=0;n<size;n+=7)); do head -c $n t.lz > tr.lz; "$CX" d lz77 tr.lz tr.out >/dev/null 2>&1; rc=$?; [ $rc -gt 1 ] && crash=1; [ $rc -eq 0 ] && acc=1; done
[ $crash = 0 ] && [ $acc = 0 ] && ok "truncations rejected" || bad "truncation crash=$crash accepted=$acc"
cp t.lz g.lz; printf 'zz' >> g.lz; "$CX" d lz77 g.lz g.out >/dev/null && bad "trailing garbage" || ok "trailing garbage rejected"
crash=0
for i in $(seq 1 300); do cp t.lz f.lz; off=$((RANDOM % size)); printf "\\x$(printf %02x $((RANDOM%256)))" | dd of=f.lz bs=1 seek=$off conv=notrunc 2>/dev/null; timeout 10 "$CX" d lz77 f.lz f.out >/dev/null 2>&1; rc=$?; [ $rc -gt 1 ] && crash=1; done
[ $crash = 0 ] && ok "300 random corruptions, no crash" || bad "corruption crash"

echo "== $pass passed, $fail failed"; cd /; rm -rf "$T"
