# bin2asm

Build with `make`. Run `make test` with Python 3 to check the command-line tool.

```sh
./bin2asm --offset=0x10 --length=32 --output=data.asm input.bin
```

The output contains up to 16 hexadecimal bytes per `.db` directive.
Omit `--output` to write to standard output. By default, bin2asm reads the
whole file. Empty ranges produce no output.
