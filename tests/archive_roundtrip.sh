#!/bin/bash
# Round-trip tests for compressx archives. $1 = path to binary
CX=$(realpath "$1"); T=$(mktemp -d); cd "$T"
pass=0; fail=0
ok(){ echo "PASS $1"; pass=$((pass+1)); }
bad(){ echo "FAIL $1"; fail=$((fail+1)); }

# Test data
mkdir -p data/proj/src/deep/er data/proj/emptydir data/proj/emptydir2/nested_empty
printf 'hello world\n%.0s' {1..500} > data/proj/src/text.txt
: > data/proj/empty.txt
head -c 300000 /dev/urandom > data/proj/random.bin
head -c 100000 /dev/zero > data/proj/zeros.bin
python3 -c "import sys;sys.stdout.buffer.write(bytes(range(256))*40)" > data/proj/src/deep/er/allbytes.bin
printf 'x' > data/proj/src/deep/one.txt
printf 'café' > "data/proj/résumé – ünïcode.txt"
printf 'spaces' > "data/proj/file with spaces.txt"
cp "$CX" data/proj/program.exe
head -c 5000 /dev/urandom > single.bin

for m in store rle huffman lz77; do
  rm -rf out; 
  "$CX" a -m $m t.cx data/proj single.bin data/proj/src/text.txt >/dev/null || { bad "create $m"; continue; }
  "$CX" x t.cx out >/dev/null || { bad "extract $m"; continue; }
  diff -r data/proj out/proj >/dev/null && ok "folder tree $m" || bad "folder tree $m"
  cmp -s single.bin out/single.bin && cmp -s data/proj/src/text.txt out/text.txt && ok "loose files $m" || bad "loose files $m"
  [ -d out/proj/emptydir ] && [ -d out/proj/emptydir2/nested_empty ] && ok "empty dirs $m" || bad "empty dirs $m"
  [ -f out/proj/empty.txt ] && [ ! -s out/proj/empty.txt ] && ok "empty file $m" || bad "empty file $m"
  # single file only
  rm -rf o1; "$CX" a -m $m s.cx single.bin >/dev/null && "$CX" x s.cx o1 >/dev/null && cmp -s single.bin o1/single.bin && ok "single file $m" || bad "single file $m"
  # empty file alone
  rm -rf o2; "$CX" a -m $m e.cx data/proj/empty.txt >/dev/null && "$CX" x e.cx o2 >/dev/null && [ -f o2/empty.txt ] && ok "only empty file $m" || bad "only empty file $m"
done
"$CX" l t.cx | grep -q "rle\|huffman\|lz77" && ok "list shows methods" || bad "list"
# check rle/huffman actually used (not all stored)
"$CX" a -m rle r.cx data/proj/zeros.bin >/dev/null; "$CX" l r.cx | grep -q " rle " && ok "rle used on zeros" || bad "rle used"
"$CX" a -m huffman h.cx data/proj/src/text.txt >/dev/null; "$CX" l h.cx | grep -q "huffman" && ok "huffman used on text" || bad "huffman used"
"$CX" a -m lz77 z.cx data/proj/src/text.txt >/dev/null; "$CX" l z.cx | grep -q "lz77" && ok "lz77 used on text" || bad "lz77 used"
"$CX" a -m rle r2.cx data/proj/random.bin >/dev/null; "$CX" l r2.cx | grep -q "store" && ok "random falls back to store" || bad "fallback"

# Extract one file / one folder
rm -rf p; "$CX" x t.cx p proj/src/deep/er/allbytes.bin >/dev/null && cmp -s data/proj/src/deep/er/allbytes.bin p/proj/src/deep/er/allbytes.bin && [ ! -e p/proj/random.bin ] && ok "extract one file" || bad "extract one file"
rm -rf p; "$CX" x t.cx p proj/src/ >/dev/null && diff -r data/proj/src p/proj/src >/dev/null && [ ! -e p/proj/random.bin ] && ok "extract one folder" || bad "extract one folder"
"$CX" x t.cx p nothere >/dev/null && bad "missing name rejected" || ok "missing name rejected"

# Trailing slash and "." inputs
rm -rf q; (cd data/proj && "$CX" a ../../dot.cx . >/dev/null) && "$CX" x dot.cx q >/dev/null && diff -r data/proj q/proj >/dev/null && ok "dot input" || bad "dot input"
rm -rf q; "$CX" a sl.cx data/proj/ >/dev/null && "$CX" x sl.cx q >/dev/null && diff -r data/proj q/proj >/dev/null && ok "trailing slash" || bad "trailing slash"
# Archive inside folder being archived is skipped
"$CX" a data/proj/self.cx data/proj >/dev/null; "$CX" l data/proj/self.cx | grep -q "self.cx" && bad "self skipped" || ok "self skipped"; rm -f data/proj/self.cx
# Duplicate names rejected
"$CX" a dup.cx single.bin data/../single.bin >/dev/null && bad "dup rejected" || ok "dup rejected"
"$CX" a nf.cx nope >/dev/null && bad "missing input" || ok "missing input rejected"
[ ! -e nf.cx ] && ok "no partial archive left" || bad "partial archive left"

# Old commands still work
for m in rle huffman lz77; do "$CX" c $m data/proj/src/text.txt o.$m >/dev/null && "$CX" d $m o.$m back.$m >/dev/null && cmp -s back.$m data/proj/src/text.txt && ok "old c/d $m" || bad "old c/d $m"; done

# Corruption: every truncation must fail cleanly (no crash)
"$CX" a -m huffman small.cx data/proj/src/deep >/dev/null
size=$(stat -c %s small.cx); crash=0; acc=0
for ((n=0;n<size;n++)); do head -c $n small.cx > tr.cx; rm -rf tro; "$CX" x tr.cx tro >/dev/null 2>&1; rc=$?; [ $rc -gt 1 ] && crash=1; [ $rc -eq 0 ] && acc=1; done
[ $crash = 0 ] && [ $acc = 0 ] && ok "all $size truncations rejected" || bad "truncation crash=$crash accepted=$acc"
# trailing garbage
cp small.cx g.cx; printf 'zz' >> g.cx; "$CX" l g.cx >/dev/null && bad "garbage" || ok "trailing garbage rejected"
# Random byte flips: must never crash (may or may not detect without CRC)
crash=0; undetected=0
for i in $(seq 1 300); do cp small.cx f.cx; off=$((RANDOM % size)); printf "\\x$(printf %02x $((RANDOM%256)))" | dd of=f.cx bs=1 seek=$off conv=notrunc 2>/dev/null; rm -rf fo; timeout 10 "$CX" x f.cx fo >/dev/null 2>&1; rc=$?; [ $rc -gt 1 ] && { crash=1; echo "crash rc=$rc off=$off"; cp f.cx crash.cx; }; done
[ $crash = 0 ] && ok "300 random corruptions, no crash" || bad "corruption crash"

# Malicious paths: hand-build archives
python3 - <<'PY'
import struct
def arc(path, data=b'evil'):
    p=path.encode()
    return b'CMPX'+bytes([1,0])+struct.pack('<I',1)+bytes([0,0])+struct.pack('<H',len(p))+p+struct.pack('<QQI',len(data),len(data),0)+data
for i,p in enumerate(['../evil.txt','/tmp/evil_abs.txt','a/../../evil.txt','a\\..\\evil.txt','C:/evil.txt','a//b','./x','']):
    open(f'mal{i}.cx','wb').write(arc(p))
open('good.cx','wb').write(arc('ok/fine.txt'))
PY
mkdir -p jail; allrej=1
for f in mal*.cx; do "$CX" x $f jail/out >/dev/null && allrej=0; done
[ $allrej = 1 ] && [ ! -e evil.txt ] && [ ! -e /tmp/evil_abs.txt ] && ok "8 unsafe paths rejected" || bad "unsafe path accepted"
"$CX" x good.cx jail/out >/dev/null && [ "$(cat jail/out/ok/fine.txt)" = evil ] && ok "hand-built archive readable (format matches spec)" || bad "hand-built"

echo "== $pass passed, $fail failed"; cd /; rm -rf "$T"
