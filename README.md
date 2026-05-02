# tinyc

A tiny educational compiler written in C++.

Current pipeline:
1. Lex source text
2. Parse into AST
3. Run semantic checks (undeclared variables, duplicate declarations)
4. Generate C code (`out.c` by default)

## Language (v0)

Supported statements:
- `dhoro <name> = <expr>;`
- `<name> = <expr>;`
- `dekhao <expr>;`
- `ghuro (<init>; <condition>; <increment>) <statement>;`
- `jodi (<condition>) <statement>;`
- `jodi (<condition>) <statement>; jodinahoy (<condition>) <statement>; nahoy <statement>;`

Where:
- `<init>` is `dhoro name = expr` or `name = expr`
- `<increment>` is `name = expr`
- `<statement>` currently supports `dekhao expr;` or assignment

`jodi` example:

```text
jodi (a boro b) dekhao "a is bigger";
jodinahoy (a shoman b) dekhao "a and b same";
nahoy dekhao "a is smaller";
```

Supported expressions:
- Integer literals
- String literals (double quoted, supports escape sequences like `\\n`)
- Variables
- Builtin input function: `naw()` (reads a number from stdin)
- Parentheses
- Unary minus
- `+`, `-`, `*`, `/`
- Relational: `boro` (`>`), `choto` (`<`)
- Equality: `shoman` (`==`), `shomana` (`!=`)
- Logical: `ebong` (`&&`), `othoba` (`||`)

You can write these as Banglish words or symbols.

Example:

```text
dekhao (a boro b) ebong (b choto a);
dekhao (a > b) && (b < a);
```

## Build

```bash
cmake -S . -B build
cmake --build build
```

## Compile source

```bash
./build/tinyc examples/all_examples.tiny -o out.c
```

## Run source in one command

```bash
./build/tinyc examples/all_examples.tiny --run
```

### tiny command style

You can run files exactly like this:

```bash
tiny all_examples.tiny run
```

Compile-only form:

```bash
tiny all_examples.tiny compile
tiny all_examples.tiny compile out.c
```

## Run as executable file (python-like)

Add this first line to your `.tiny` file:

```text
#!/home/developer/ProjectX/build/tinyc --run
```

Then make it executable and run it directly:

```bash
chmod +x banglish.tiny
./banglish.tiny --run
```

You can also choose output names while running:

```bash
./build/tinyc examples/all_examples.tiny -o program.c --run
```

## Run generated C output

```bash
cc out.c -o out
./out
```

Expected output for `examples/banglish.tiny`:

```text
hello from tinyc
12

Example `ghuro` program (`examples/forloop.tiny`):

```text
dhoro i = 5;
ghuro (i = i; i; i = i - 1) dekhao i;
```

## TinyBanglish web app

This repository now includes a TinyBanglish playground scaffold:

- `backend/` contains a small Python HTTP API that shells out to `./build/tinyc`.
- `web/` contains the Next.js frontend for the playground UI.
- `examples/` contains starter `.tiny` programs that populate the UI examples list.

Suggested local workflow:

```bash
cmake --build build
python3 backend/tinybanglish_server.py
cd web
npm install
npm run dev
```

The frontend expects the backend at `http://127.0.0.1:8000` by default. You can override it with `NEXT_PUBLIC_TINYBANGLISH_API_URL`.
```
