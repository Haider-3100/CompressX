# Sample files

Five text files, each built so that a different algorithm gives the smallest
result. They are made by `python tests/make_samples.py` and everything in them
is made up.

| File | What it shows |
|---|---|
| `1_long_runs.txt` | Long runs of one character. **RLE** needs only 2 bytes per run. |
| `2_uneven_letters.txt` | Random made-up words where `e` and `t` are common and `q` and `z` are rare. **Huffman** gives common letters short codes. Nothing long repeats, so LZ77 has little to copy. |
| `3_repeated_sentences.txt` | The same 12 sentences in a random order. **LZ77** replaces a whole sentence with a 3-byte reference. |
| `4_server_log.txt` | A made-up server log with repeated pieces and uneven letters, so **hybrid** (LZ77, then Huffman) wins. |
| `5_random_text.txt` | Random characters. Every algorithm makes it bigger, so **auto** stores it as it is. |

## Results

Measured with `compressx.exe` at the default level 2. Each cell is the
compressed size in bytes and the space saved. The smallest one is bold, and a
minus means the file got bigger.

| File | Original | RLE | Huffman | LZ77 | Hybrid | Auto picks |
|---|---|---|---|---|---|---|
| `1_long_runs.txt` | 109232 | **1792 (98.4%)** | 75305 (31.1%) | 4243 (96.1%) | 4430 (95.9%) | rle |
| `2_uneven_letters.txt` | 78574 | 150032 (-90.9%) | **41827 (46.8%)** | 73943 (5.9%) | 61348 (21.9%) | huffman |
| `3_repeated_sentences.txt` | 80878 | 158700 (-96.2%) | 43952 (45.7%) | **2635 (96.7%)** | 3541 (95.6%) | lz77 |
| `4_server_log.txt` | 127631 | 244988 (-92.0%) | 79968 (37.3%) | 30635 (76.0%) | **27606 (78.4%)** | hybrid |
| `5_random_text.txt` | 2000 | 3962 (-98.1%) | 2120 (-6.0%) | 2258 (-12.9%) | 2311 (-15.5%) | store |

- `store` always gives the original size (0.0%).
- `c auto` writes 9 extra bytes at the front of its file, so its result is
  9 bytes bigger than the method it picked.
- Every file was unpacked again with every method, and all 30 results were
  identical to the original.
- File 5 is small on purpose. Plain text uses fewer than 100 of the 256 byte
  values, so in a bigger random text file Huffman would save a little.
- Hybrid is slightly worse than LZ77 on files 1 and 3: the LZ77 result is
  already so small that Huffman's table costs more than it saves.

## Try it

```
.\build\compressx.exe c rle samples\1_long_runs.txt build\runs.rle
.\build\compressx.exe d rle build\runs.rle build\runs.txt
.\build\compressx.exe a build\samples.cx samples
```
