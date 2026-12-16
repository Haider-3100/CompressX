#!/bin/bash
# Week 7 tests: hybrid, auto, levels and statistics. $1 = path to binary
CX=$(realpath "$1"); T=$(mktemp -d); cd "$T"
pass=0; fail=0
ok(){ echo "PASS $1"; pass=$((pass+1)); }
bad(){ echo "FAIL $1"; fail=$((fail+1)); }

# Test files: empty, tiny, repetitive, random, text, binary
mkdir -p d
: > d/empty.bin
printf 'a' > d/one.bin
printf 'abcabcabcabcabcabcabc' > d/overlap.txt
head -c 100000 /dev/zero > d/zeros.bin
head -c 200000 /dev/urandom > d/random.bin
for i in $(seq 1 3000); do echo "line $i: the quick brown fox jumps over the lazy dog"; done > d/text.txt
python3 -c "import sys;sys.stdout.buffer.write(bytes(range(256))*40)" > d/allbytes.bin
cp "$CX" d/program.exe

# Single files: every method and every level
for m in store rle huffman lz77 hybrid auto; do
  for l in 1 2 3; do
    good=1
    for f in d/*; do
      "$CX" c -l $l $m "$f" o.cmp >/dev/null && "$CX" d $m o.cmp o.back >/dev/null && cmp -s "$f" o.back || { good=0; echo "  broke on $f"; }
    done
    [ $good = 1 ] && ok "single file $m level $l" || bad "single file $m level $l"
  done
done

# Archives: every method and every level, then the default (auto)
for m in store rle huffman lz77 hybrid auto; do
  for l in 1 2 3; do
    rm -rf out; "$CX" a -m $m -l $l t.cx d >/dev/null && "$CX" x t.cx out >/dev/null && diff -r d out/d >/dev/null \
      && ok "archive $m level $l" || bad "archive $m level $l"
  done
done
rm -rf out; "$CX" a def.cx d >/dev/null && "$CX" x def.cx out >/dev/null && diff -r d out/d >/dev/null && ok "archive default" || bad "archive default"

# Auto picks sensible things
"$CX" l def.cx > list.txt
grep "random.bin" list.txt | grep -q " store " && ok "auto stores random data" || bad "auto on random"
grep "zeros.bin" list.txt | grep -qv " store " && ok "auto compresses zeros" || bad "auto on zeros"
grep -q "hybrid" list.txt && ok "auto uses hybrid somewhere" || bad "hybrid never chosen"
# auto is never bigger than any single method
for m in rle huffman lz77 hybrid; do "$CX" a -m $m m.cx d >/dev/null; [ $(stat -c %s def.cx) -le $(stat -c %s m.cx) ] || bad "auto bigger than $m"; done
ok "auto archive is never bigger than one method"
# level 3 is not bigger than level 1 for lz77
"$CX" c -l 1 lz77 d/program.exe l1 >/dev/null; "$CX" c -l 3 lz77 d/program.exe l3 >/dev/null
[ $(stat -c %s l3) -le $(stat -c %s l1) ] && ok "level 3 <= level 1 ($(stat -c %s l1) -> $(stat -c %s l3))" || bad "levels"

# Statistics are printed
"$CX" c hybrid d/text.txt s.cmp > s.txt
grep -q "Ratio" s.txt && grep -q "Comp ms" s.txt && grep -q "Decomp ms" s.txt && grep -q "Saved" s.txt && grep -q "hybrid" s.txt && ok "stats after c" || bad "stats after c"
"$CX" a st.cx d > s.txt; grep -q "TOTAL" s.txt && grep -q "Decomp ms" s.txt && ok "stats after archive" || bad "stats after archive"
rm -rf out; "$CX" x st.cx out > s.txt; grep -q "TOTAL" s.txt && grep -q "Decomp ms" s.txt && ok "stats after extract" || bad "stats after extract"

# Bad options
"$CX" a -l 7 bad.cx d >/dev/null && bad "level 7 rejected" || ok "level 7 rejected"
"$CX" a -m zip bad.cx d >/dev/null && bad "unknown method rejected" || ok "unknown method rejected"

# Damaged hybrid and auto files must be rejected, never crash
"$CX" c hybrid d/text.txt h.cmp >/dev/null; "$CX" c auto d/text.txt a.cmp >/dev/null
for f in h a; do
  name=$([ $f = h ] && echo hybrid || echo auto)
  size=$(stat -c %s $f.cmp); crash=0; acc=0
  for ((n=0;n<size;n+=3)); do head -c $n $f.cmp > tr; "$CX" d $name tr tr.out >/dev/null 2>&1; rc=$?; [ $rc -gt 1 ] && crash=1; [ $rc -eq 0 ] && acc=1; done
  [ $crash = 0 ] && [ $acc = 0 ] && ok "$name truncations rejected" || bad "$name truncation crash=$crash accepted=$acc"
done
"$CX" a -m hybrid hy.cx d/text.txt d/allbytes.bin >/dev/null; size=$(stat -c %s hy.cx); crash=0
for i in $(seq 1 300); do cp hy.cx f.cx; off=$((RANDOM % size)); printf "\\x$(printf %02x $((RANDOM%256)))" | dd of=f.cx bs=1 seek=$off conv=notrunc 2>/dev/null; rm -rf fo; timeout 10 "$CX" x f.cx fo >/dev/null 2>&1; rc=$?; [ $rc -gt 1 ] && crash=1; done
[ $crash = 0 ] && ok "300 random corruptions of a hybrid archive, no crash" || bad "hybrid corruption crash"

echo "== $pass passed, $fail failed"; cd /; rm -rf "$T"
