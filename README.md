A compiler for the mini language
Includes a lexer, parser + ast construction, code generator which uses LLVM.

Every function has an implicit return type of int 64, which defaults to 0.

The only type is 64 bit signed integer.

Example

```
// Fibonnaci example function
fn fib(n) {
    if n < 2 {
        return n;
    }

    return fib(n - 1) + fib(n - 2);
}

fn main() {
    print(fib(10));  // Prints 55
}
```

To build you must have cmake and LLVM installed.

```
mkdir build
cd build
cmake ..
cmake --build .
```

You can run with an input file like this.

```
./MiniCompiler test.mini
```

There is no error messages/handling so the input must conform to the language standard.