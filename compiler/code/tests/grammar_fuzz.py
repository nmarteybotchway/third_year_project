#!/usr/bin/env python3
"""Run seeded MiniC differential tests for a typed subset of grammar.txt."""

import argparse
import json
from pathlib import Path
import random
import re
import subprocess
import tempfile


def grammar_choices(path):
    rules = {}
    current = None
    for raw_line in path.read_text().splitlines():
        line = raw_line.strip()
        if line.startswith("FIRST("):
            break
        if "::=" in line:
            current, production = map(str.strip, line.split("::=", 1))
            rules[current] = production
        elif line.startswith("|"):
            rules[current] += " " + line

    operators = {}
    for rule in ("additive_expr_tail", "multiplicative_expr_tail", "relational_expr_tail"):
        operators[rule] = re.findall(r'"([^"]+)"', rules[rule])
    rank = 0
    dimension = "dim_one"
    while dimension:
        production = rules[dimension]
        if not re.search(r'"\["\s+INT_LIT\s+"\]"', production):
            raise ValueError(f"Unsupported dimension rule: {production}")
        rank += 1
        successor = re.search(r'\bdim_\w+\b', production)
        dimension = successor.group() if successor else None
    return operators, rank


def integer_expr(rng, operators, names, depth):
    if depth == 0 or rng.randrange(4) == 0:
        return rng.choice([*names, str(rng.randint(0, 8))])
    operator = rng.choice(operators)
    left = integer_expr(rng, operators, names, depth - 1)
    # Literal positive divisors make division and remainder defined.
    right = str(rng.randint(1, 8)) if operator in ("/", "%") else integer_expr(
        rng, operators, names, depth - 1
    )
    return f"({left} {operator} {right})"


def generate(seed, grammar):
    rng = random.Random(seed)
    operators, max_rank = grammar
    arithmetic = operators["additive_expr_tail"] + operators["multiplicative_expr_tail"]
    relation = rng.choice(operators["relational_expr_tail"])
    rank = rng.randint(1, max_rank)
    dimensions = "".join(f"[{rng.randint(2, 4)}]" for _ in range(rank))
    indices = "".join(f"[{rng.choice(('0', '1', 'i', '1 - i'))}]" for _ in range(rank))
    initial = integer_expr(rng, arithmetic, ("x", "y"), 3)
    updated = integer_expr(rng, arithmetic, ("x", "y", "z"), 3)
    return f"""int calls;
int touch(void) {{
    calls = calls + 1;
    return calls;
}}
int test(void) {{
    int x;
    int y;
    int z;
    int i;
    int a{dimensions};
    x = {rng.randint(0, 8)};
    y = {rng.randint(0, 8)};
    i = {rng.randint(0, 1)};
    calls = 0;
    a{indices} = {initial};
    z = a{indices};
    if ((z {relation} y) && touch()) {{
        int x;
        x = 3;
        z = {updated};
    }} else {{
        z = z - 1;
    }}
    return z + calls;
}}
"""


def run(command, directory):
    return subprocess.run(command, cwd=directory, capture_output=True, text=True, timeout=10)


def checked(command, directory):
    result = run(command, directory)
    if result.returncode:
        raise RuntimeError(f"{command!r} exited {result.returncode}\n{result.stderr}")
    return result


def compare(directory, compiler, clang, source):
    (directory / "case.c").write_text(source)
    driver = "int test(void);\nint main(void) { printf(\"%d\\n\", test()); }\n"
    (directory / "driver.c").write_text("#include <stdio.h>\n" + driver)
    checked([compiler, "case.c"], directory)
    checked([clang, "-Wno-override-module", "driver.c", "output.ll", "-o", "mini"], directory)
    actual = checked(["./mini"], directory).stdout
    warnings = {}
    for standard in ("c99", "c23"):
        reference = checked(
            [clang, "-std=" + standard, "-pedantic", "-Wall", "-Wextra",
             "-Wconversion", "-Wstrict-prototypes", "-Wshadow",
             "-Wunreachable-code", "-Warray-bounds", "driver.c", "case.c",
             "-o", "reference"],
            directory,
        )
        warnings[standard] = reference.stderr
        expected = checked(["./reference"], directory).stdout
        if actual != expected:
            raise RuntimeError(f"MiniC returned {actual.strip()}, {standard} returned {expected.strip()}")

    # Change a well-typed return to a use of a name outside the symbol table.
    (directory / "invalid.c").write_text(source.replace("return z + calls;", "return missing;"))
    rejected = run([compiler, "invalid.c"], directory)
    if rejected.returncode <= 0 or "scope error" not in rejected.stderr or (directory / "output.ll").exists():
        raise RuntimeError(f"Expected a scope diagnostic and no IR for invalid.c\n{rejected.stderr}")
    return {"result": int(actual), "clang_diagnostics": warnings,
            "minic_mutation_diagnostic": rejected.stderr.strip()}


def main():
    root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--grammar", type=Path, default=root / "grammar.txt")
    parser.add_argument("--compiler", type=Path, default=root / "mccomp")
    parser.add_argument("--clang", default="clang")
    parser.add_argument("--seed", type=int, default=0)
    parser.add_argument("--count", type=int, default=25)
    parser.add_argument("--output", type=Path, help="New directory for sources and results")
    args = parser.parse_args()
    if args.count < 1:
        parser.error("--count must be positive")
    compiler = str(args.compiler.resolve())
    grammar = grammar_choices(args.grammar)
    if args.output:
        args.output.mkdir()
    with tempfile.TemporaryDirectory(prefix="minic-fuzz-") as temp:
        directory = Path(temp)
        for seed in range(args.seed, args.seed + args.count):
            source = generate(seed, grammar)
            if args.output:
                case = args.output / str(seed)
                case.mkdir()
                (case / "case.c").write_text(source)
            try:
                result = compare(directory, compiler, args.clang, source)
            except (RuntimeError, subprocess.TimeoutExpired) as error:
                parser.exit(1, f"Seed {seed} failed\n{error}\n\n{source}")
            if args.output:
                (case / "invalid.c").write_text((directory / "invalid.c").read_text())
                (case / "result.json").write_text(json.dumps(result, indent=2) + "\n")
    print(f"{args.count} seeds passed C99/C23 comparison and MiniC rejection checks.")


if __name__ == "__main__":
    main()
