# Gray-code conversion: ZipCPU versus PULP common_cells

This self-contained C11 experiment traces every intermediate bit pattern for binary-to-Gray conversion and **three** approaches to the inverse conversion.

## References

- [ZipCPU afifo.v](https://github.com/ZipCPU/website/blob/master/examples/afifo.v): `wgraynext = (wbinnext >> 1) ^ wbinnext;`
- [PULP cc_binary_to_gray.sv at the requested commit](https://github.com/pulp-platform/common_cells/blob/63b7c50d43e462b59506f69d341ff1e40202866d/src/cc_binary_to_gray.sv): `a_ext = {1'b0,a_i}; z_o = a_i ^ a_ext[Width:1];`
- [PULP cc_gray_to_binary.sv at the requested commit](https://github.com/pulp-platform/common_cells/blob/63b7c50d43e462b59506f69d341ff1e40202866d/src/cc_gray_to_binary.sv): `z_o[i] = ^a_i[Width-1:i];`

ZipCPU and PULP implement **identical** binary-to-Gray logic. Zero extension and slicing are a different notation for logical right shift; ZipCPU additionally uses this as combinational next-pointer logic within a clocked asynchronous FIFO.

## Run on Ubuntu

```bash
cd gray_code
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 gray_code_lab.c -o gray_code_lab
./gray_code_lab 7 4
./gray_code_lab 8 4
./gray_code_lab 13 4
./gray_code_lab 0x9b 8
./gray_code_lab --test
```

The program shows:

1. The original input, PULP's `a_ext`, its slice, ZipCPU's shift, and the XOR result.
2. PULP's per-output-bit **reduction XOR**: for each bit `i`, XOR Gray bits from `Width-1` down to `i`. Prints each selected suffix and the progressively assembled output.
3. A mathematically equivalent **recursive** decoder: `binary[i] = binary[i+1] ^ gray[i]`, starting from the most significant bit. Prints each successive recovered bit.
4. A third equivalent **progressive-shift prefix** decoder: `x ^= x >> 1`, then `x ^= x >> 2`, `x ^= x >> 4`, and so forth. Prints the intermediate whole vector after each shift. This third form is an educational alternative, not code from PULP.

## Derivation without memorizing a formula

For binary bits `b[3:0]`, Gray bits are:

```text
g3 = b3
g2 = b3 ^ b2
g1 = b2 ^ b1
g0 = b1 ^ b0
```

So the inverse is:

```text
b3 = g3
b2 = b3 ^ g2 = g3 ^ g2
b1 = b2 ^ g1 = g3 ^ g2 ^ g1
b0 = b1 ^ g0 = g3 ^ g2 ^ g1 ^ g0
```

This is exactly what PULP's `^a_i[Width-1:i]` expresses. It is a **unary reduction XOR**, not XORing two separate vectors.

For binary `0111`, shifted `0011`, Gray `0100`. For binary `1000`, shifted `0100`, Gray `1100`. Only one Gray bit changes at the binary transition 7 → 8.

## Verify

`--test` checks *all* binary values at every width from 1 through 16 (131070 width/value pairs): ZipCPU/PULP encoder equivalence, three decoder round trips, and one-bit Gray transitions between adjacent values. It does not model SystemVerilog four-state X/Z values, asynchronous clock crossing, or actual gate timing. C loops execute sequentially for printout; a SystemVerilog `genvar` loop elaborates concurrent hardware, and synthesis may restructure the XOR network.

Next experiment: synthesize PULP's reduction-XOR version and a recursive/parallel-prefix version with Yosys, then compare optimized gate count and critical path using the same library and constraints.
