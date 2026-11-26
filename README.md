# PF-Project: Intellectopia Quiz Game

[![CI](https://github.com/ameemakhtr/PF-Project/actions/workflows/ci.yml/badge.svg)](https://github.com/ameemakhtr/PF-Project/actions/workflows/ci.yml)
[![License: BSD-2-Clause](https://img.shields.io/badge/License-BSD_2--Clause-orange.svg)](./LICENSE)

Interactive console-based quiz game written in C (`intellectopia.c`) featuring dynamic CSV deck loading, Windows Win32 console colors and `.wav` voice prompts, bounded safe input parsing, and persistent score/feedback logging.

---

## Included Question Decks (`Quiz Questions Files/`)
* `pfquiz.csv` — Programming Fundamentals (C basics)
* `crquiz.csv` — Cybersecurity Fundamentals
* `ftquiz.csv` — Computing & Technology General Knowledge
* `gkquiz.csv` — General Knowledge

---

## Build & Run

### Windows (MinGW-w64 / MSYS2 GCC with Audio)
```bash
gcc -std=c11 -Wall -Wextra intellectopia.c -o intellectopia.exe -lwinmm
intellectopia.exe
```

### Linux / macOS or Silent Mode (CI / No Audio)
```bash
gcc -std=c11 -Wall -Wextra intellectopia.c -o intellectopia
./intellectopia --silent
```

When prompted for the CSV filename, enter either a deck name directly (e.g., `pfquiz.csv`) or a path (e.g., `Quiz Questions Files/pfquiz.csv`).

---

## Acknowledgments
* Voice prompt assets in `Audio Files/` generated via TTSMaker.
