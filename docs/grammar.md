# MiniLang Grammar (LL(1))

```
program     → decl_list stmt_list
decl_list   → decl decl_list | ε
decl        → type id_list ';'
type        → 'int' | 'bool'
id_list     → ID id_list'
id_list'    → ',' ID id_list' | ε
stmt_list   → stmt stmt_list | ε
stmt        → 'if' '(' expr ')' stmt else_part
            | 'while' '(' expr ')' stmt
            | 'print' '(' expr ')' ';'
            | block
            | ID '=' expr ';'
else_part   → 'else' stmt | ε
block       → '{' stmt_list '}'
expr        → lor
lor         → land lor'
lor'        → '||' land lor' | ε
land        → rel land'
land'       → '&&' rel land' | ε
rel         → add rel'
rel'        → ('==' | '!=' | '<' | '<=' | '>' | '>=') add rel' | ε
add         → mul add'
add'        → ('+' | '-') mul add' | ε
mul         → unary mul'
mul'        → ('*' | '/') unary mul' | ε
unary       → '!' unary | '-' unary | primary
primary     → INT_LIT | ID | '(' expr ')'
```

Run `mcompiler --first-follow` (no input file path required beyond dummy - actually main requires file for first-follow mode... I made first-follow not need file - good).
