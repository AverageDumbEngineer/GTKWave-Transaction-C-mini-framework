# GTKWave Transaction Filter MINI-Framework (WIP)

This repository provides an easy way to write a transaction filter for GTKWave in C. It parses GTKWave vcd for you, and calls functions defined in `vcd_reader.h` to pass it to your protocol filter implementation, just define those functions in a separate src file and link it together.

Functions in `traces_gtkwave.h` will automatically sort your traces and their values into the required format, and print it out to stdout, as required by GTKWave. All colors, that are supported by GTKWave, and their respective rgb values are located in `colors_gtkwave.h`.

An easy way to write a filter is:
1) Make a new C file in `src/`
2) Define methods declared in `vcd_reader.h`
3) Use methods in `traces_gtkwave.h` to pass back the results as traces and markers

## Ready-made filters

Repository contains examples of filters, such as
1) I2C filter - it doesn't use `traces_gtkwave.h` as an example of how to completely avoid dynamic memory allocation with 1 trace generated.

CAUTION: This whole repository is still WIP:
- [ ] Proper tests
- [ ] `assert`s on user input