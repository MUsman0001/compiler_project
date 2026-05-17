# Lexical Automata (MiniLang)

## Identifier (ID)

**Regex:** `[A-Za-z_][A-Za-z0-9_]*`

**DFA (states: start, in_id, accept):**

- start + letter/`_` → in_id (accept)
- in_id + letter/digit/`_` → in_id (accept)
- otherwise → emit ID if in accept, else error/reject

## Integer literal (INT_LIT)

**Regex:** `[0-9]+`

**DFA:**

- start + digit → in_num (accept)
- in_num + digit → in_num (accept)

## Keywords

Keywords match the ID pattern then are classified via a reserved-word table (`int`, `bool`, `if`, `else`, `while`, `print`).

The implementation in `src/lexer.cpp` uses longest-match scanning equivalent to these automata.
