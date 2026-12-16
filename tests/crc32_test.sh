#!/bin/bash
# CRC32 tests (Week 8). $1 = path to binary
CX=$(realpath "$1"); T=$(mktemp -d); cd "$T"
pass=0; fail=0
ok(){ echo "PASS $1"; pass=$((pass+1)); }
bad(){ echo "FAIL $1"; fail=$((fail+1)); }

# Known values: the listing shows the saved CRC32
printf '123456789' > check.txt
"$CX" a -m store k.cx check.txt >/dev/null
"$CX" l k.cx | grep -q "cbf43926  ok" && ok "CRC32 of 123456789 = cbf43926" || bad "known CRC value"
printf 'The quick brown fox jumps over the lazy dog' > fox.txt
"$CX" a -m store f.cx fox.txt >/dev/null
"$CX" l f.cx | grep -q "414fa339" && ok "CRC32 of quick brown fox = 414fa339" || bad "fox CRC value"
: > empty.txt
"$CX" a e.cx empty.txt >/dev/null && "$CX" l e.cx | grep -q "00000000  ok" && ok "empty file CRC 0, ok" || bad "empty file"

# Test data that every method really compresses
mkdir d
printf 'hello world, hello CRC\n%.0s' {1..2000} > d/text.txt
head -c 20000 /dev/zero > d/zeros.bin
python3 -c "import sys;sys.stdout.buffer.write(bytes(range(256))*50)" > d/all.bin

for m in store rle huffman lz77 hybrid auto; do
  rm -rf out
  "$CX" a -m $m t.cx d/text.txt >/dev/null || { bad "create $m"; continue; }
  "$CX" x t.cx out > x.log && cmp -s d/text.txt out/text.txt && grep -q "CRC32 check: all files ok" x.log \
    && ok "round trip + CRC ok $m" || bad "round trip $m"
  "$CX" l t.cx | grep -q "  ok  " && ok "list says ok $m" || bad "list ok $m"

  # Corrupt one byte in the middle of the data (the last part of the file)
  size=$(stat -c %s t.cx); off=$((size - 20))
  cp t.cx c.cx
  old=$(od -An -tu1 -j$off -N1 c.cx | tr -d ' ')
  printf "\\x$(printf %02x $(( (old + 1) % 256 )))" | dd of=c.cx bs=1 seek=$off conv=notrunc 2>/dev/null
  rm -rf cout
  "$CX" x c.cx cout > cx.log; rc=$?
  if [ $rc = 1 ] && [ ! -e cout/text.txt ] && grep -q "text.txt" cx.log; then
    ok "flipped byte detected $m"
  else
    bad "flipped byte not detected $m (rc=$rc)"; cat cx.log
  fi
  "$CX" l c.cx > cl.log; [ $? = 1 ] && grep -q "BAD" cl.log && ok "list shows BAD $m" || bad "list BAD $m"
done

# The method really was used (otherwise the test above proves less)
"$CX" a -m rle r.cx d/zeros.bin >/dev/null; "$CX" l r.cx | grep -q " rle " && ok "rle used" || bad "rle used"
"$CX" a -m hybrid h.cx d/text.txt >/dev/null; "$CX" l h.cx | grep -q "hybrid" && ok "hybrid used" || bad "hybrid used"

# A bad file is skipped, the good ones are still extracted
"$CX" a -m store two.cx d/zeros.bin d/text.txt >/dev/null
size=$(stat -c %s two.cx); printf 'Z' | dd of=two.cx bs=1 seek=$((size-5)) conv=notrunc 2>/dev/null
rm -rf o2; "$CX" x two.cx o2 >/dev/null
[ $? = 1 ] && cmp -s d/zeros.bin o2/zeros.bin && [ ! -e o2/text.txt ] && ok "bad file skipped, good file kept" || bad "skip"

# Archives from before Week 8 (CRC = 0) still work and say "none"
python3 - <<'PY'
import struct
p=b'old.txt'; data=b'made before week 8'
a=b'CMPX'+bytes([1,0])+struct.pack('<I',1)+bytes([0,0])+struct.pack('<H',len(p))+p+struct.pack('<QQI',len(data),len(data),0)+data
open('old.cx','wb').write(a)
PY
rm -rf oo; "$CX" x old.cx oo > old.log && [ "$(cat oo/old.txt)" = "made before week 8" ] && grep -q "no CRC32" old.log \
  && ok "old archive (CRC 0) still extracts" || bad "old archive"
"$CX" l old.cx | grep -q "none" && ok "old archive listed as none" || bad "old list"

echo "$pass passed, $fail failed"; rm -rf "$T"; [ $fail = 0 ]
