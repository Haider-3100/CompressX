# Makes the five sample text files in samples/.
# Each one is built so that a different algorithm gives the smallest result.
#
#   python tests/make_samples.py
#
# The random numbers start from a fixed seed, so the files are always the same.
# Everything in them is made up.

import random
import string
from pathlib import Path

FOLDER = Path(__file__).resolve().parent.parent / "samples"


def save(name, text):
    data = text.encode("ascii")
    (FOLDER / name).write_bytes(data)  # bytes, so Windows does not add \r
    print(f"{len(data):8}  {name}")


# 1. Long runs of one character. The character and the length keep changing,
#    so there is little for LZ77 to copy, but RLE needs only 2 bytes per run.
def long_runs():
    rng = random.Random(1)
    symbols = string.ascii_uppercase + string.digits + "-=#*+.:~@%"
    lines = []
    for _ in range(150):
        line = ""
        for _ in range(5):
            line += rng.choice(symbols) * rng.randint(40, 250)
        lines.append(line)
    return "\n".join(lines) + "\n"


# 2. Made-up words. Letters appear as often as in English (many e and t,
#    few q and z), but no word or phrase repeats on purpose.
def uneven_letters():
    rng = random.Random(2)
    letters = "etaoinshrdlcumwfgypbvkjxqz"
    weights = [12.7, 9.1, 8.2, 7.5, 7.0, 6.7, 6.3, 6.1, 6.0, 4.3, 4.0, 2.8, 2.8,
               2.4, 2.4, 2.2, 2.0, 2.0, 1.9, 1.5, 1.0, 0.8, 0.2, 0.2, 0.1, 0.1]
    lines = []
    for _ in range(1000):
        words = []
        for _ in range(12):
            words.append("".join(rng.choices(letters, weights, k=rng.randint(2, 9))))
        lines.append(" ".join(words))
    return "\n".join(lines) + "\n"


# 3. The same 12 sentences again and again in a random order.
def repeated_sentences():
    rng = random.Random(3)
    sentences = [
        "The library opens at nine in the morning and closes at six in the evening.",
        "Please return every borrowed book to the front desk before the due date.",
        "A late book costs a small fee for each day that it is kept too long.",
        "Quiet study rooms can be reserved for two hours by any registered member.",
        "Food and open drinks are not allowed near the computers or the old maps.",
        "Ask a member of staff if you cannot find the title you are looking for.",
        "New magazines arrive on the first Monday of the month and stay on the shelf.",
        "Printing is available on the second floor next to the photocopy machine.",
        "Children under ten must be with an adult while they are in the building.",
        "Lost cards should be reported quickly so that nobody else can use them.",
        "The reading club meets every Thursday in the large room behind the stairs.",
        "Thank you for helping us keep this place clean, calm and pleasant to visit.",
    ]
    return "".join(rng.choice(sentences) + "\n" for _ in range(1100))


# 4. A made-up web server log: repeated pieces AND uneven letters.
def server_log():
    rng = random.Random(4)
    pages = ["/index.html", "/login", "/logout", "/products", "/products/view",
             "/cart", "/checkout", "/images/logo.png", "/css/style.css", "/api/search"]
    levels = ["INFO ", "INFO ", "INFO ", "INFO ", "WARN ", "ERROR"]
    lines = []
    time = 8 * 3600
    for number in range(1, 1201):
        time += rng.randint(0, 20)
        clock = f"{time // 3600:02}:{time // 60 % 60:02}:{time % 60:02}"
        level = rng.choice(levels)
        status = {"INFO ": 200, "WARN ": 404, "ERROR": 500}[level]
        lines.append(f"2026-01-15 {clock} {level} request={number:05} "
                     f"client=10.0.{rng.randint(0, 3)}.{rng.randint(1, 254)} "
                     f"GET {rng.choice(pages)} status={status} "
                     f"bytes={rng.randint(200, 50000)} time={rng.randint(1, 900)}ms")
    return "\n".join(lines) + "\n"


# 5. Random printable characters, with no pattern at all.
def random_text():
    rng = random.Random(5)
    symbols = [chr(code) for code in range(32, 127)]
    return "".join(rng.choices(symbols, k=2000))


save("1_long_runs.txt", long_runs())
save("2_uneven_letters.txt", uneven_letters())
save("3_repeated_sentences.txt", repeated_sentences())
save("4_server_log.txt", server_log())
save("5_random_text.txt", random_text())
