#!/usr/bin/env python3
"""Run focused MiniC lexer, semantic, control-flow, and array regressions."""

import argparse
from pathlib import Path
import subprocess
import tempfile


CASES = (
    ("dead_name", "scope error", None),
    ("dead_type", "type error", None),
    ("dead_after_if", "scope error", None),
    ("dead_call_arity", "arity error", None),
    ("dead_array_index", "array index must have type int or bool, got float", None),
    ("forward_function", "scope error", None),
    ("forward_global", "scope error", None),
    ("positive", 1, None),
    ("unknown_short_circuit", "scope error", None),
    ("positive_forward", 3, None),
    ("array_stride", "type error", None),
    ("array_decay", 9, None),
    ("constant_if", 7, None),
    ("constant_loop", 7, None),
    ("dot", "lexical error: expected a digit before '.'", None),
    ("int_overflow_compare", "integer literal out of range", None),
    ("int_min", -2147483648, None),
    ("int_max", 2147483647, None),
    ("int_below_min", "integer literal out of range", None),
    ("float_dot_forms", 1, None),
    ("crlf", ":2:10: scope error:", ":3:10: scope error:"),
    ("nested_logic", 30, None),
    ("row_forwarding", 7, None),
    ("function_global_conflict", "scope error", None),
    ("extern_global_conflict", "scope error", None),
    ("extern_duplicate_param", "scope error", None),
    ("definition_duplicate_param", "scope error", None),
    ("extern_conflict_type", "type error", None),
    ("extern_conflict_shape", "type error", None),
    ("extern_outer_shape", 0, None),
    ("zero_dimension", "error:", None),
    ("four_dimensions", "error:", None),
    ("bool_array", "type error", None),
    ("partial_array_value", "type error", None),
    ("void_as_argument", "type error", None),
    ("array_overindex", "type error", None),
    ("float_index", ":3:15: type error: array index must have type int or bool, got float", None),
    ("array_assignment", "type error", None),
    ("float_modulo", "type error", None),
    ("invalid_lvalue", "error:", None),
    ("false_branch_still_checked", "scope error", None),
    ("return_widen_bool", 1, None),
    ("signed_div_rem", -21, None),
    ("assoc_and_unary", 24, None),
    ("chain_result", 31, None),
    ("scope_restore", 1, None),
    ("array_loop_reset", 0, None),
    ("position_comment", ":3:10: scope error:", None),
    ("integer_suffix", "error:", None),
    ("float_exp", "error:", None),
    ("block_comments", "error:", None),
    ("array_dimension_i32_overflow", "array dimension must be a positive int", None),
    ("array_dimension_u64_overflow", "array dimension must be a positive int", None),
    ("array_element_count_overflow", "array object is too large", None),
    ("array_byte_size_overflow", "array object is too large", None),
    ("array_local_layout_overflow", "array object is too large", None),
    ("array_parameter_stride_overflow", "array parameter stride is too large", None),
    ("array_parameter_large_outer_extent", 7, None),
    ("array_index_literal_overflow", "integer literal out of range", None),
    ("array_index_i32_boundary", 42, None),

    # Coursework section 1.1.
    ("keyword_prefix", 19, None),
    ("comments_eof_adjacent", 4, None),
    ("split_and", "syntax error", None),
    ("digit_dot_dot", "lexical error: expected a digit after '.'", None),
    ("leading_dot", "lexical error: expected a digit before '.'", None),
    ("trailing_dot", "lexical error: expected a digit after '.'", None),
    ("float_overflow", ":1:24: lexical error: floating-point literal is out of range for float", None),
    ("float_underflow", 1, None),
    ("adjacent_minus", None, None),
    ("separated_minus", 4, None),
    ("nul_middle", "lexical error", None),

    # Coursework section 1.2–1.3.
    ("extern_only", "syntax error", None),
    ("extern_after_body", "syntax error", None),
    ("late_local", "syntax error", None),
    ("unbraced_if", "syntax error", None),
    ("nested_while_if", 4, None),
    ("call_assignment_argument", 21, None),
    ("parenthesized_target", "syntax error: invalid assignment target", None),
    ("parenthesized_array_target", "syntax error: invalid assignment target", None),
    ("parenthesized_assignment", 8, None),
    ("ast_mixed_precedence", 1, None),

    # Coursework section 2.1.
    ("param_body_redeclaration", "scope error", None),
    ("invalid_parameter_type_after_comma", ":1:14: syntax error: expected 'int', 'float', or 'bool' as parameter type", None),
    ("param_child_shadow", 14, None),
    ("return_void_value", "type error", None),
    ("return_missing_value", "type error", None),
    ("void_as_condition", "type error", None),
    ("dynamic_missing_return", 13, None),
    ("empty_prototype_arity", "arity error", None),
    ("zero_param_definition_arity", "arity error", None),
    ("widen_bool_float", 8, None),
    ("narrow_float_argument", "type error", None),
    ("narrow_float_assignment", "type error: cannot convert float to int in assignment to 'x'", None),
    ("int_to_bool_assignment", None, None),
    ("float_signed_zero_condition", 4, None),
    ("short_circuit_assignment", 3, None),
    ("short_circuit_typecheck", "type error", None),

    # Coursework section 3.1–3.2.
    ("declaration_expression_dimension", "syntax error", None),
    ("declaration_empty_inner_dimension", "syntax error", None),
    ("dimension_negative", "syntax error", None),
    ("expression_four_indices", "syntax error", None),
    ("bool_index", 7, None),
    ("wrong_element_type", "type error", None),
    ("scalar_as_array", "type error", None),
    ("float_to_int_element", None, None),
    ("bool_global_array", "type error", None),
    ("bool_array_prototype", "type error", None),
    ("global_3d_strides", 17, None),
    ("float_local_zero_and_widen", 8, None),
    ("forward_cube_plane_row", 11, None),
)


def run(command, directory):
    return subprocess.run(command, cwd=directory, capture_output=True, text=True, timeout=10)


def check_case(compiler, clang, source, expected, directory):
    if source.stem in {"crlf", "nul_middle"}:
        # Synthesize special input bytes so the checked-in fixtures stay plain text.
        contents = source.read_text()
        if source.stem == "crlf":
            contents = contents.replace("\n", "\r\n")
        else:
            contents = contents.replace("\n", "\0", 1)
        source = directory / source.name
        source.write_bytes(contents.encode())

    compiled = run([compiler, source], directory)
    ir = directory / "output.ll"
    if expected is None:
        if compiled.returncode < 0 or ir.is_file() != (compiled.returncode == 0):
            raise RuntimeError(f"inconsistent compiler result\n{compiled.stderr}")
        detail = compiled.stderr.strip().splitlines()
        print(f"REVIEW {source.stem}: {detail[0] if detail else 'no diagnostic'}")
        return None
    if isinstance(expected, str):
        if compiled.returncode == 0:
            return "accepted invalid program"
        if compiled.returncode < 0 or ir.exists():
            raise RuntimeError(f"expected {expected} and no IR\n{compiled.stderr}")
        if expected not in compiled.stderr:
            return f"expected {expected}\n{compiled.stderr.strip()}"
        return None

    if compiled.returncode > 0 and not ir.exists():
        return f"rejected valid program\n{compiled.stderr.strip()}"
    if compiled.returncode or not ir.is_file():
        raise RuntimeError(f"expected successful compilation\n{compiled.stderr}")
    if source.stem == "positive" and "store " in ir.read_text():
        raise RuntimeError("generated a store for the unreachable assignment")
    if source.stem == "ast_mixed_precedence":
        tree = """        Binary(||)
          Binary(==)
            Binary(+)
              IntLiteral(1)
              Binary(*)
                IntLiteral(2)
                IntLiteral(3)
            IntLiteral(7)
          Binary(&&)
            BoolLiteral(false)
            BoolLiteral(true)"""
        if tree not in compiled.stdout:
            raise RuntimeError("AST did not preserve operator precedence and nesting")
    driver = source.with_name("driver.c")
    linked = run([clang, "-Wno-override-module", driver, ir, "-o", "test"], directory)
    if linked.returncode:
        raise RuntimeError(f"failed to link generated IR\n{linked.stderr}")
    result = run(["./test"], directory)
    if result.returncode or result.stdout.strip() != str(expected):
        raise RuntimeError(
            f"expected {expected}, got {result.stdout.strip()!r} "
            f"(exit {result.returncode})\n{result.stderr}"
        )
    return None


def check_cli(compiler, sources, directory):
    ir = directory / "output.ll"
    valid = sources / "positive_forward.c"
    invalid = sources / "unknown_short_circuit.c"
    result = run([compiler, valid], directory)
    if result.returncode or not ir.is_file() or not ir.stat().st_size:
        raise RuntimeError(f"expected non-empty output.ll in working directory\n{result.stderr}")
    if "Compilation succeeded" not in result.stderr:
        raise RuntimeError("successful compilation did not report success")
    print("PASS  cli_output_in_working_directory")

    result = run([compiler, invalid], directory)
    if result.returncode <= 0 or "scope error" not in result.stderr or ir.exists():
        raise RuntimeError("invalid input did not replace the previous success with a clean failure")
    print("PASS  cli_clears_previous_output")

    ir.mkdir()
    (ir / "keep").touch()
    result = run([compiler, valid], directory)
    if result.returncode <= 0 or "Could not open file" not in result.stderr:
        raise RuntimeError(f"expected an output-open diagnostic\n{result.stderr}")
    if "Compilation succeeded" in result.stderr + result.stdout:
        raise RuntimeError("announced success despite output-open failure")
    if not (ir / "keep").is_file():
        raise RuntimeError("output-open failure changed the blocking directory")
    print("PASS  cli_blocked_output")


def main():
    sources = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, default=sources.parents[1] / "mccomp")
    parser.add_argument("--clang", default="clang")
    args = parser.parse_args()
    compiler = args.compiler.resolve()
    if not compiler.is_file():
        parser.error(f"compiler not found at {compiler}; build it with make mccomp")

    failed = False
    for name, expected, known_failure in CASES:
        try:
            with tempfile.TemporaryDirectory(prefix="minic-edge-") as temporary:
                mismatch = check_case(
                    compiler, args.clang, sources / f"{name}.c", expected, Path(temporary)
                )
        except (RuntimeError, OSError, subprocess.TimeoutExpired) as error:
            print(f"FAIL  {name}: {error}")
            failed = True
            continue

        if known_failure and mismatch and known_failure in mismatch:
            print(f"XFAIL {name}: {mismatch.splitlines()[-1]}")
        elif known_failure and not mismatch:
            print(f"XPASS {name}: remove the expected-failure marker")
            failed = True
        elif mismatch:
            print(f"FAIL  {name}: {mismatch}")
            failed = True
        elif expected is not None:
            print(f"PASS  {name}")

    try:
        with tempfile.TemporaryDirectory(prefix="minic-edge-cli-") as temporary:
            check_cli(compiler, sources, Path(temporary))
    except (RuntimeError, OSError, subprocess.TimeoutExpired) as error:
        print(f"FAIL  cli: {error}")
        failed = True

    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
