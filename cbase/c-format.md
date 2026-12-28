# C formatting style for 64-bit PC programming
## Note
When a rule says "prefer", avoid changing already-readable code unless the
specific form is listed as bad. Exceptions listed under a "prefer" rule should
be preserved.

For non-formatting coding guidelines, see `c-guidelines.md`.

## Whitespace and indentation
- For indentation, never use tabs.
  * Use spaces for indentation.
  * Use 4 spaces for each indentation level.
    + Macros are more free: use 0, 2, or 4 spaces for continuation lines.
- Trim trailing whitespace.
- Use at most two consecutive newline characters (one blank line).
- Keep line length at maximum 80 characters.
- Do not nest code more than seven indentation levels deep (the function body
  is level one). `csanecheck` reports `FMT-INDENT-DEPTH` at the block or
  unbraced control body that would introduce an eighth level. Wrapped
  expressions, aggregate initializers, and preprocessor macro continuation
  lines do not add indentation levels.
  To reduce nesting, use these techniques in order of preference:
  1. Prefer early `return`, `break`, or `continue` to nested conditionals.
  2. When multiple exits share cleanup, combine an early `break` with
     `do { ... } while (0);` and perform cleanup after the loop.
  3. Use `goto` to exit multiple nested loops when needed.
  4. Extract a deeply nested block into a separate function. A `static`
     helper called only once is permitted at a call site indented five
     levels or more (see `STYLE-STATIC-ONCE` in `c-guidelines.md`).

## Operators
- Space or newline (if at end of line) is mandatory after comma.
- Space is mandatory around all assignment operators (`=`, `*=`, `+=`, etc).
- Never begin a continuation line with an assignment `=`. If an assignment
  needs to wrap, keep `=` at the end of the preceding line and break after it.
  This restriction does not apply to the comparison operator `==`.
  ```c
  // bad
  my_variable
      = this_function_is_long_and_had_to_break_the_line(100, 200, arg, other_arg);

  // good
  my_variable =
      this_function_is_long_and_had_to_break_the_line(100, 200, arg, other_arg);
  ```
- Space is forbidden around `*` used for multiplication.
- Space is optional around `/` used for division (keep as is).
- Space is mandatory around `+` and `-` used for binary operation.
- Space is mandatory around modulo operator (`%`)
- Space is optional around bitwise xor (`^`)
- Space is optional around bitwise or (`|`)
- Space is mandatory around bitwise and (`&`)
- Space is mandatory around bitshifts (`<<` and `>>`)
- Space is forbidden around dot and arrow (`.` and `->`) for acessing struct and
  union fields.
- Space is forbidden after dot used for initializing struct fields (but space
  before the dot is fine).
- Space is mandatory around boolean or and boolean and (`&&`, and `||`).
- Space is mandatory around all comparison operators.
- Space is forbidden between a unary operator and its operand.
- Prefer `+= 1` over `++`, except in `value = *pointer++;`.
- Prefer `-= 1` over `--`, except in `while (value--) {}`.

## Casts

- Do not add space for casts:
  ```c
  int32 x = (int32)y;  // good
  int32 x = (int32) y; // bad
  ```

## Pointers

- For pointers, use space after the type and no space before the name:
  ```c
  char *string;
  ```

## Function calls

- Never use space before parenthesis of function calls.

### Never break function calls before the first argument:
Exception: generated files ending in `.meta.h` may break before the first
argument.

The list below explains what to do:

1. First, try to fit the entire call in a single line:
  ```c
  // bad
  this_function_call(
      argument, other, many, arguments, x, y, width, height);
  // good
  this_function_call(argument, other, many, arguments, x, y, width, height);
  ```

2. If it doesn't fit, try to break after the first argument:
  ```c
  // bad
  this_function_call_is_very_long_but(
      argument, other, many, arguments, x, y, width, height);
  // good
  this_function_call_is_very_long_but(argument, other, many, arguments,
                                      x, y, width, height);
  ```
  * Note: remember to align subsequent lines so that they align correctly:
  ```c
  // bad
  this_function_call_is_very_long_but(argument, other, many, arguments,
                          x, y, width, height);

  // good
  this_function_call_is_very_long_but(argument, other, many, arguments,
                                      x, y, width, height);
  ```
    + Note: if aligning subsequent arguments would overflow the 80 column limit,
      then try doing alternatives 3, 4, 5, 6 and 7, below, then go back to 2.

3. If it still does not fit, but it is an assignment, try to break after the
   `=`:
  ```c
  // bad
  int32 assignment = this_function_call_is_even_more_long_but(
      argument_very_long, other, many, arguments, width, height);
  // good
  int32 assignment =
      this_function_call_is_even_more_long_but(argument_very_long, other, many,
                                               arguments,
                                               width, height);
  ```
4. If it still does not fit, try creating aliases for the arguments as needed:
  ```c
  // bad
  this_function_call_is_even_more_longer_still(
      &this_is_array_to_use_right_here[i], 0);

  // good
  int32 *item = &this_is_array_to_use_right_here[i];
  this_function_call_is_even_more_longer_still(item, 0);
  );
  ```
5. If it still does not fit, change the name of the arguments to the function to
   be shorter.
6. If it still does not fit, change the name of the function to be shorter.
7. If it still does not fit, and the function is from an external library that
   we can't change, create a wrapper for it with a shorter name.

Important: only try 2 if 1 does not work, only try 3 if 2 and 1 do not work,
only try 4 if 1, 2, and 3 do not work, and so on. Remember to do a final pass,
do the alignment, as explained in 2.

The same wrapping rules apply to calls through struct member-access chains
using `.` and `->`.

When a multiline call uses more physical lines than necessary, combine
adjacent top-level arguments on the same line whenever doing so respects the
column limit and keeps the remaining argument lines aligned with the first
argument. For example:

```c
// bad (three lines)
fixture_metadata_path(base_name, ".pass.not_contains",
                      not_contains_path,
                      SIZEOF(not_contains_path));

// good (two lines)
fixture_metadata_path(base_name, ".pass.not_contains",
                      not_contains_path, SIZEOF(not_contains_path));
```

`FMT-CALL-FEWER-LINES` checks call statements, returns and assignments
with direct or member-access callees, conservatively excluding comments,
preprocessor branches, format-string calls and arguments with their own
internal line breaks. The repacking respects related-argument and
string-literal-pair formatting rules.
It only reports when a valid layout uses fewer lines, but still requires at
least two lines (the existing `FMT-CALL-WRAP` checks calls that fit entirely
on one line).

When a call is assigned, prefer breaking between arguments
instead of directly after `=` whenever the call can be reformatted within the
**same number of physical lines** and the configured column limit. For example:

```c
// bad (two lines)
int32 name_len =
    SNPRINTF(data->names[slot], "tf_y%d_u%d_b%d", j, i, k);

// good (two lines)
int32 name_len = SNPRINTF(data->names[slot],
                          "tf_y%d_u%d_b%d", j, i, k);
```

`FMT-ASSIGN-CALL-WRAP` checks this only for direct or member-access calls
with **at least three top-level arguments** on the right-hand side of `=` in
declarations and standalone assignments, including calls originally spread
across three or more lines. Calls with zero, one, or two arguments are
exempt. It does not move
comments, preprocessor branches, or split nested expressions to force a fit.

### Keep the first `SIZEOF` operand on the opening line

Never break immediately after `SIZEOF(`, even if a comment separates the
opening parenthesis from its operand. Move the operand to the opening line,
and wrap the containing expression elsewhere if necessary.

```c
// bad
free2(ctrl->delay_U,
      ctrl->delay_U_capacity_steps*ninputs*SIZEOF(
          *ctrl->delay_U));

// good
free2(ctrl->delay_U,
      ctrl->delay_U_capacity_steps*ninputs*SIZEOF(*ctrl->delay_U));
```

The checker reports `FMT-SIZEOF-FIRST` for this formatting violation.

## Array indexing
Similar to the function calls rules above, never break immediately after the
opening bracket:
```c
    // bad
    int32 value = my_array_has_a_long_name[
        idx];
    // good
    int32 value = my_array_has_a_long_name[idx];
```

Sometimes it might be useful to break at arithmetic operators:
```c
    // bad
    int32 value = my_array_has_a_long_name[
        variable_long_name*cols + another_variable];

    // good
    int32 value = my_array_has_a_long_name[variable_long_name*cols
                                           + another_variable];
```

If joining a multiline array subscript (including the surrounding text on
its first and last lines) fits within the 80-column limit, keep it on one line.
The checker reports `FMT-ARRAY-WRAP` for unnecessary breaks inside a subscript:
```c
    // bad
    nmpc->du_qf = nmpc->plan[boiler_nmpc_plan_idx(0,
                                                  BOILER_NMPC_MOVE_QF)];

    // good
    nmpc->du_qf = nmpc->plan[boiler_nmpc_plan_idx(0, BOILER_NMPC_MOVE_QF)];
```

When an index expression spans multiple lines, align each continuation line
with the first index token (immediately after `[`), not with the indentation
of the containing statement:
```c
    // bad
    int32 value = my_array_has_a_long_name[variable_long_name*cols
        + another_variable];

    // good
    int32 value = my_array_has_a_long_name[variable_long_name*cols
                                           + another_variable];
```

Break after an assignment operator (`=`, `+=`, `-=`, and the other compound
assignment operators) only when the entire statement would otherwise exceed the
80-column limit. For example, `total += object.value;` must remain on one line
when it fits, rather than breaking immediately after `+=`.

Sometimes it might be useful to break after the assignment operator:
```c
    // bad
    int32 value = my_array_has_a_long_name[
        function_that_returns_index_does_not_fit()];

    // good
    int32 value =
        my_array_has_a_long_name[function_that_returns_index_does_not_fit()];
```

As a last resource, sometimes it might be useful to create auxiliar variables.
```c
    // bad
    int32 value = my_array_has_a_long_name[
        function_that_returns_index_does_not_fit_here()];

    // good
    int32 idx = function_that_returns_index_does_not_fit_here();
    int32 value = my_array_has_a_long_name[idx];
```

## Arithmetic line wrapping and alignment
For standalone assignments to arithmetic expressions, including compound
assignments (`+=`, `-=`, `*=`, `/=`, `%=` and other assignment operators) and
assignments to indexed or member expressions, break before binary
arithmetic operators (`+`, `-`, `*`, `/`, `%`) when a line break is needed.
Align a wrapped operator with the beginning of its left-hand precedence
subexpression. Higher-precedence operations can therefore be indented further
than lower-precedence operations:

```c
// bad: continuation is not aligned with the right-hand expression
// and the next operator is not aligned with its precedence group.
double x = 2.0*a_long_variable
   + (some_other_variable*(xyz + 4.0)) / SQUARE(variable);

double x = 2.0*a_long_variable
               + (some_other_variable*(xyz + 4.0)) / SQUARE(variable);

// good: + aligns with the first token after =
double x = 2.0*a_long_variable
           + (some_other_variable*(xyz + 4.0)) / SQUARE(variable);

// also good: / aligns with the parenthesized right-hand term
double x = 2.0*a_long_variable
           + (some_other_variable*(xyz + 4.0))
             / SQUARE(variable);
```

For compound assignments, align continuation operators against the first
right-hand operand, not the left-hand target:

```c
// bad: * is not aligned with direct
        y[path->output] += direct
            *(cy_tf_runtime_input(sys, path, t, u, p)
              - sys->sigv.U0[path->input]);

// good: * aligns with direct; - aligns within the parentheses
        y[path->output] += direct
                           *(cy_tf_runtime_input(sys, path, t, u, p)
                             - sys->sigv.U0[path->input]);
```

The `FMT-ARITH-ALIGN` rule checks wrapped arithmetic operators, and
`FMT-ARITH-WRAP` reports breaks immediately after these operators. These rules
do not inspect arithmetic inside function calls or array subscripts.
Parenthesized arithmetic subexpressions follow their own precedence
alignment. Ambiguous or unsupported expressions are skipped.

## Rules for reducing long lines.
When it happens that a line of code has more than 80 chars, the rules are:
For function calls, check the rules above.

For other types of lines, like
assignments, macro definitions, array declarations, string literals, etc:

1. Arithmetic expressions: break lines before one (or more) of the operators, if
   needed and align accordingly to the arithmetic precence:
   ```
   double result = variable_x
                   *(variable_y + width)
                   *function_call(arguments);
   double other = variable_x + variable_y
                               *(width + var_much + more + stuff + many);
   ```
2. Simple assignments: Break after the `=` sign
3. Macro definitions: use backslash, reduce the macro name, or use helper macros
4. For code that is too deeply nested: use early returns and continues when
   possible, instead of nesting multiple ifs.
5. Declarations: use line breaks for each struct/array member if necessary.
6. String literals: avoid breaking them: try everything we mentioned above, even
   reducing the name of local variables and local static functions, but if
   unavoidable, prefer to break them at punctuation or right before prepositions
   and conjuctions (of, in, to, with, on, and, but, or, because, if, etc).
   Adjacent string literals on separate source lines must be combined when the
   complete resulting line, including the surrounding expression, fits the
   configured column limit. This also applies inside `SL()`. When literals
   are interleaved with color-formatting macros such as `RED()` and `YELLOW()`,
   consider the entire concatenated format expression when deciding whether
   it fits. A split after a fragment ending in a `\n` newline escape is
   intentional and is allowed, even when the resulting line would fit.
   `csanecheck` reports `FMT-STRING-SPLIT` for unnecessary splits.

## Identation
When breaking long lines that are long expressions, try to make them readable
and aligned, see below for good examples:

```c
enum MyFlags flags = MY_FLAG_EXAMPLE1
                     |MY_FLAG_EXAMPLE2
                     |MY_FLAG_EXAMPLE3
                     |MY_FLAG_EXAMPLE4
                     |MY_FLAG_EXAMPLE5;

if ((flags & MY_FLAG_EXAMPLE1)
    && (some_other_condition || other_condition_yet)) {
    // do stuff
}
```

## Function headers
Put qualifiers and return type in one line, function name and argument in the
other:
```c
// good
static int32
my_function(int32 x, int32 y) {
    return x*y;
}
```

If the arguments do not fit all in a single line including the ending `) {`,
then break (try to group related arguments together, like in function calls)
and align:
```c
// bad (no need to break before the first argument).
static void
my_function(
    StructType arg, int32 *what, int32 what_len, char *name, int32 name_len
) {
    return;
}

// better, but still bad
// (we are separating what and what_len, which are clearly related)
static void
my_function(StructType arg, int32 *what,
            int32 what_len, char *name, int32 name_len) {
    return;
}

// good
static void
my_function(StructType arg,
            int32 *what, int32 what_len, char *name, int32 name_len) {
    return;
}
```

### Other related arguments case
If two consecutive function arguments are string literals, and the others
are not string literals, then those 2 are probably related, so put them together
or each on its own line:
```c
// bad
if ((status = cy_example_options_set_double(configured, "fit",
                                            "lambda_up",
                                            options->lm.lambda_up))
        < 0) {
    goto cleanup;
}

// good
if ((status = cy_example_options_set_double(configured,
                                            "fit", "lambda_up",
                                            options->lm.lambda_up))
        < 0) {
    goto cleanup;
}
```

Two consecutive floating-point literals are also related when preceded by an
integer literal or `NULL` and not followed by another floating-point literal.
Similarly, two consecutive integer literals are related when preceded by a
floating-point literal or `NULL` and not followed by another integer literal.
Two consecutive elements of the same array, both indexed by a macro, such as
`&x[IX_MW], &x[IX_MF]`, are related too, unless a third one is next to them.
Keep each pair on the same line whenever it fits within the column limit;
otherwise, put each on its own line.

When formatting printf-like function calls, try to fit the entire call in a
single line; If it does not fit, try to fit the format string and the arguments
in the same line; if it still does not fit, try to align the beggining of the
first argument for the format string with the beggining of the format string; if
it still does not fit; put the format string on a new line and the arguments for
the format string below it. When wrapping the call, the line containing the end
of the format string must contain either all format arguments or none of them.
The format arguments may continue on later lines, but the first format-argument
line must be aligned with the format string. See the examples below:
```c
static void
function(void) {
    String str = {0};
    int32 x = 1;
    int32 y = 2;

    // good (all arguments fit in a single line)
    str_printf(&str, "this fits in one line: %d\n", x);

    // bad (unnecessarly breaking lines)
    str_printf(&str,
               "this fits in one line: %d\n",
               x);

    // bad (the format-string line contains some, but not all, arguments)
    str_printf(&str, "this does not fit in single line because of: %d, %d\n", x,
               y);

    // good (format arguments are on the same line and aligned with fmt string)
    str_printf(&str, "this does not fit in a single line because of: %d, %d\n",
                     x, y);

    // also good (the format-string line contains all format arguments)
    str_printf(&str,
               "this does not fit in a single line because of: %d, %d\n", x, y);

    // bad (passes the 80 column limit)
    str_printf(&str, "this is a format string for writing the numbers %d and %d.", x, y);

    // also bad (the format-string line contains some, but not all, arguments)
    str_printf(&str, "this is format string for writing numbers %d and %d.", x,
                     y);

    // good (the format-string line contains all format arguments)
    str_printf(&str,
               "this is format string for writing numbers %d and %d.", x, y);

    // also good (the format-string line contains no format arguments)
    str_printf(&str,
               "this is a format string for writing the numbers %d and %d.",
               x, y);

    // also good (format arguments are aligned with the format string)
    str_printf(&str, "this is a format string for writing numbers %d and %d.",
                     x, y);

    // bad (the format-string line contains some, but not all, arguments)
    fmt_printf("some format string says: %s = %g\n", states[i],
               X[final_step*nstates + i]);

    // good (the format-string line contains no format arguments)
    fmt_printf("some format string says: %s = %g\n",
               states[i], X[final_step*nstates + i]);

    // also good (the format-string line contains no format arguments; the
    // arguments may continue on later lines)
    fmt_printf("some format string says: %s = %g\n",
               states[i],
               X[final_step*nstates + i]);

    return;
}
```

For `fmt_` calls, do not span three or more source lines with the format
string when there are three or more top-level arguments following it. Split
such output into multiple calls, preserving the text and newline placement.
The checker reports `FMT-FORMAT-SPLIT`. Lines occupied only by the arguments
and any destination arguments preceding the format string do not count.

If the format string itself does not fit in a single line, you can split it into
multiple lines or maybe break the printing into multiple calls:
```c
static void
function(void) {
    String str = {0};
    int32 x = 1;
    int32 y = 2;

    // bad (split the format string instead of exceeding the line limit)
    str_printf(&str,
               "this is a huge huge huge huge huge huge huge huge huge huge format string = %d",
               x);

    // good
    str_printf(&str,
               "this is a"
               " huge huge huge huge huge huge huge huge huge huge"
               " format string = %d", x);

    // also good
    STR_APPEND(&str, "this is a");
    STR_APPEND(&str, " huge huge huge huge huge huge huge huge huge huge");
    str_printf(&str, " format string = %d", x);

    return;
}
```

## Style for realloc2.
Try to fit in a single line (good(1));
If does not fit, use good(2);
if still does not fit, use good(3).
```c
// good(1)
pointer = realloc2(pointer, old_capacity, new_capacity, SIZEOF(*pointer));

// good(2)
pointer_name = realloc2(pointer_name,
                        old_capacity, new_capacity, SIZEOF(*pointer_name));
// good(3)
pointer_name_long = realloc2(pointer_name_long,
                             old_capacity, new_capacity,
                             SIZEOF(*pointer_name_long));

// bad
pointer_name = realloc2(pointer_name, old_capacity,
                        new_capacity, SIZEOF(*pointer_name));
// bad
pointer_name_long = realloc2(pointer_name_long, old_capacity, new_capacity,
                             SIZEOF(*pointer_name_long));
```

## Switch formatting

`case` must align with `switch`.

```c
switch (value) {
case 0:
    handle_zero();
    break;
default:
    handle_default();
    break;
}
```

## Declaration and initialization formatting

- Never declare more than one variable per line:
  ```c
  // bad
  int32 x, y;

  // good
  int32 x;
  int32 y;
  ```
- Use trailing commas in array initializers with four or more elements, even
  for single-line initializers. For struct initializers, trailing commas are
  mandatory only when the initializer spans multiple lines. `{0}` is exempt:
  ```c
  int32 array[] = {1, 2, 3, 4,};

  int32 array2[10] = {0};

  S horizontal = { "a", 1, var };

  S vertical = {
      "a",
      1,
      var,
  };
  ```

## Curly braces

- Always use curly braces for all control-flow blocks:
  ```c
  // good
  if (condition) {
      do_only_one_thing();
  }

  // bad
  if (condition)
      do_only_one_thing();
  ```

- Never put two consecutive opening braces (`{{` or `{ {`) or two consecutive
  closing braces (`}}` or `} }`) on the same line. Put nested braces on
  separate lines and indent each nested level by four spaces; dedent closing
  braces to match their openings. This applies to blocks, array and struct
  initializers, and compound literals. Braces in string/character literals
  and comments do not count.
  ```c
  // bad
  int32 matrix[][2] = {{1, 2}, {3, 4}};

  // good
  int32 matrix[][2] = {
      {
          1, 2,
      },
      {
          3, 4,
      },
  };

  // bad
  if (condition) {{
      do_something();
  }}

  // good
  if (condition) {
      {
          do_something();
      }
  }
  ```

## If expressions
when an operand of `&&` or `||` is itself a binary expression,
parenthesize that operand:
```c
// bad
if (x < 0 && y > 1) {
}

// good
if ((x < 0) && (y > 1)) {
}
```

Conditions that are unary operations in general don't need parenthesis:
```c
// bad
if ((!condition1) || (!condition2)) {
}

// good
if (!condition1 || !condition2) {
}

// bad
if ((!condition1) || (x > 0)) {
}

// good
if (!condition1 || (x > 0)) {
}

// bad
if ((condition1) || (condition2)) {
}

// good
if (condition1 || condition2) {
}
```

### Confusing precedence
If the subconditions are chained together using `&&` and `||`, try to make
intent clear by adding parenthesis:
```c
// bad
if (!condition1 && confusing_precedence || x > 0) {
}

// good
if ((!condition1 && confusing_precedence) || (x > 0)) {
}
```

If there are 3 or more `&&` or `||` operators chained together, add new lines:
```c
// bad
if (this_condition && x < 0 && y > 1 && this_other_condition) {
}

// good
if (this_condition
    && (x < 0)
    && (y > 1)
    && this_other_condition) {
}
```

For `for` loops, keep the complete header on one line whenever the joined
header (including indentation and the opening `{` when present) fits within
the configured 80-column limit. Do not wrap a short increment expression onto
its own line.

```c
// bad: the entire header fits within 80 columns
for (int32 i = 0; i < nmpc->prediction_horizon_steps;
     i += 1) {
    run_step(i);
}

// good
for (int32 i = 0; i < nmpc->prediction_horizon_steps; i += 1) {
    run_step(i);
}
```

This applies only when the header can be joined without changing comments,
preprocessor directives, or other significant source structure.

For a simple `if` or `else if` condition, keep the entire `if (...) {`
header on one line when it fits within the 80-column limit. This applies to
single comparisons (including parenthesized operands), predicates, and
assignments used as conditions. Compound boolean expressions with `&&` or
`||` and ternary expressions are exempt, since line breaks can clarify their
structure.

```c
// bad: the combined header fits
if (fields
    == (FIELD_T1 | FIELD_NSTEPS)) {
}

// good
if (fields == (FIELD_T1 | FIELD_NSTEPS)) {
}

// bad: the assignment condition and its function call fit
} else if ((p = BEGINS_WITH(line, line_len,
                            "CY_META_POLY2_VALUE"))) {
}

// good
} else if ((p = BEGINS_WITH(line, line_len, "CY_META_POLY2_VALUE"))) {
}
```

When a long `if` or `else if` header must stay multiline, do not put its
final comparison on a separate line if that comparison and the preceding line
fit together within the 80-column limit. This applies to `==`, `!=`, `<`,
`<=`, `>` and `>=`; `FMT-IF-COMPARATOR-WRAP` reports unnecessary breaks.
The check does not force joins across comments or preprocessor directives,
or within compound logical conditions.

```c
// bad: the final comparison fits on the preceding line
if ((status = CY_OPTIONS_GET_FOR_GROUP(generic, "composite", name,
                                       &integer))
    < 0) {
}

// good
if ((status = CY_OPTIONS_GET_FOR_GROUP(generic, "composite", name,
                                       &integer)) < 0) {
}
```

## Function declaration and definition

For declarations (prototypes), keep the qualifiers, return type, function
name and first parameter on the opening line whenever the aligned layout
fits. See `FMT-FUNC-DECL-FIRST` in `c-guidelines.md`.

Project-specific prefixes can be listed in `.csanecheck-extras.conf`, one
identifier per directive (for example, `function-annotation CY_PUBLIC`).

In the definition, put a newline before the function name and parameters:

```c
static int32
function(int32 arg) {
    return 0;
}
```

If the function header is long, and needs more than one line,
break the line but keep the identation, if it fits in 80 columns:
```c
// good
static void
function_with_long_name_and_multiple_arguments(void *pointer,
                                               char *argument_long_name) {
    return;
}

// bad
static void
function_with_long_name_and_multiple_arguments(
    void *pointer,
    char *argument_long_name
) {
    return;
}
```

If the function header is long, and the identation makes it not fit in 80
columns, break, put an extra new
line before the closing parenthesis:
```c
// bad
static void
function_with_long_name_and_multiple_arguments(void *pointer,
    char *argument_long_name_very_long) {
    return;
}

// good
static void
function_with_long_name_and_multiple_arguments(
    void *pointer,
    char *argument_long_name_very_long
) {
    return;
}
```

For functions with many parameters, it is a good idea to group by types/intent
of the parameter, even if it adds more lines:
```c
// bad
static void function_with_multiple_arguments(MyStruct *handle, int32 x,
                                             int32 y, double a, double b);

// good
static void function_with_multiple_arguments(MyStruct *handle,
                                             int32 x, int32 y,
                                             double a, double b);
```

In calls/definitions/headers, keep a variable with its `_len`, an array with
`LENGTH(array)`, or a string with `opt_strlen32(string)` or `strlen32(string)`
on the same line. The same name-based pairing rules apply to struct and union
members reached through identical member-access paths, e.g. `spec->name` and
`spec->name_len`. If the pair spans lines, each argument must be alone on its
line:
```c
// bad
static void function_with_multiple_arguments(MyStruct *, char *,
                                             int32);
function_with_multiple_arguments(handle, string_name,
                                 string_name_len);

// good
static void function_with_multiple_arguments(MyStruct *, char *, int32);
function_with_multiple_arguments(handle, string_name, string_name_len);

// bad (note how the strings are not together with their lengths).
if (STREQUAL(my_long_string,
             my_long_string_len, my_other_long_string,
             my_other_long_string_len)) {
    // do stuff
}

// bad (note how my_other_long_string and my_other_long_string_len are apart).
if (STREQUAL(my_long_string, my_long_string_len, my_other_long_string,
             my_other_long_string_len)) {
    // do stuff
}

// good (note how my_other_long_string and my_other_long_string_len are together).
if (STREQUAL(my_long_string, my_long_string_len,
             my_other_long_string, my_other_long_string_len)) {
    // do stuff
}

// bad
if (STREQUAL(string, string_len, other,
             other_len)) {
    // do stuff
}

// good
if (STREQUAL(string, string_len, other, other_len)) {
    // do stuff
}
```

In the pattern above, if it is not possible to put string and string_len side by
side withtout going over 80 columns, put them in separate lines.

In standalone function declarations, add parameter names only when there are
two or more parameters of that type (see `STYLE-DECL-PARAM-NAME` in
`c-guidelines.md`):
```c
// bad
void my_function(MyStruct *, int32, int32);

// bad
void my_function(MyStruct *struct, int32 x, int32 y);

// good
void my_function(MyStruct *, int32 x, int32 y);
```

Prefer to break after an argument than before the equal sign, specially if the
first argument fits in the first line:
```c
// bad
    array->items
        = realloc2(array->items, old_cap, new_cap, SIZEOF(*array->items));
// good (1)
    array->items = realloc2(array->items,
                            old_cap, new_cap, SIZEOF(*array->items));

// bad
    array->items = realloc2(extremelly_long_argument_that_does_not_fit_in_this_line,
                            old_cap, new_cap, SIZEOF(*array->items));
// good (2) (but ONLY IF good(1) style does not fit!!!)
    array->items =
        realloc2(extremelly_long_argument_that_does_not_fit_in_this_line,
                 old_cap, new_cap, SIZEOF(*array->items));
```

## Preprocessor directives
- Macro continuation line: indent using 0, 2 or 4 spaces (feel free to decide at
  each case).
- In a multiline `#define`, align all line-continuation backslashes in the
  same column, including the backslash on the `#define` line. Pad shorter
  lines with spaces before the backslash, keeping the line within 80 columns.
  `csanecheck` enforces this with `FMT-MACRO-BACKSLASH-ALIGN`:
  ```c
  // bad: the continuation backslashes are staggered
  #define CY_EMIT_DEFAULT_FLAG(FIELD) \
      if (sys->simulation_defaults[CY_META_SIM_FIELD_##FIELD].set) { \
          if (any_default) { \
              STR_APPEND(out, "\n        | "); \
          } \
          STR_APPEND(out, "CY_SIM_DEFAULT_FIELD(" #FIELD ")"); \
          any_default = true; \
      }

  // good: every continuation backslash is in the same column
  #define CY_EMIT_DEFAULT_FLAG(FIELD)                                  \
      if (sys->simulation_defaults[CY_META_SIM_FIELD_##FIELD].set) {   \
          if (any_default) {                                           \
              STR_APPEND(out, "\n        | ");                         \
          }                                                            \
          STR_APPEND(out, "CY_SIM_DEFAULT_FIELD(" #FIELD ")");         \
          any_default = true;                                          \
      }
  ```
Don't use `#ifdef` and `#ifndef`, use `#if defined()` and `#if !defined()`
instead. Prefer explicitly setting the macro to 0 or 1 and checking its value
directly instead of checking if it is defined:
```c
#if MY_MACRO_CONDITION
// stuff
#endif
```

Break lines longer than 80 characters with the backslash. Example:
```c
#define MY_VERY_EXTREMELY_LONG_MACRO_NAME \
  12.4779847021478714732904782347234237409192312
```

## Initialization
Use line breaks and indentation for designated struct initialization with
multiple members, including compound struct literals. A single designated
member may remain on one line, with or without a trailing comma. Positional
struct initialization may also remain on one line. Zero initialization with
`{0}` is exempt:

```c
typedef struct MyStruct {
    char *string;
    char *other;
} MyStruct;

// good: one designated member
MyStruct my_struct = {.string = "string"};

// good: one designated member with a trailing comma
MyStruct my_struct = {.string = "string",};

// good
MyStruct my_struct = {
    .string = "string",
};

// good
MyStruct my_struct = {
    .string = "string",
    .other = "other",
};

// bad: two designated members on one line
MyStruct my_struct = {.string = "string", .other = "other"};

// bad
MyStruct my_struct = {
    0
};

// good
MyStruct my_struct = {0};

// good: positional initialization
MyStruct my_struct2 = {"string", "other"};

// good: one designated member in a compound literal
my_struct = (MyStruct){.string = "string"};

// good: multiple designated members in a compound literal
my_struct = (MyStruct){
    .string = "string",
    .other = "other",
};
```

Also indent structs inside structs.
```c
typedef struct MyStruct {
    char *string;
    struct {
        char *inner_string;
    } inner;
} MyStruct;

// good
MyStruct my_struct = {
    .string = "string",
    .inner = {
        .inner_string = "inner_string",
    },
};

```

## Ternary operator usage
Align '?' and ':', unless it fits entirely in a single line.
```c
// bad
int32 var = this_is_a_condition_very_long ? if_condition_is_true
                 : if_condition_is_false;
// good
int32 var = this_is_a_condition_very_long ? if_condition_is_true
                                          : if_condition_is_false;

// bad (it fits in a single line, but its broken)
int32 var = this_is_a_condition_fits ? if_is_true
                                     : if_is_false;
// good
int32 var = this_is_a_condition_fits ? if_is_true : if_is_false;
```
