/*
    This file is part of bin2asm.

    bin2asm is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    bin2asm is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with bin2asm.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <string.h>

static char program_version[] = "bin2asm 1.0";

/* Prints usage message and exits. */
static void usage(void)
{
    printf(
        "Usage: bin2asm [--offset=NUM] [--length=NUM] [--output=FILE]\n"
        "               [--help] [--usage] [--version]\n"
        "                FILE\n");
    exit(0);
}

/* Prints help message and exits. */
static void help(void)
{
    printf("Usage: bin2asm [OPTION...] FILE\n\n"
           "  --offset=NUM                    Skip NUM bytes of input\n"
           "  --length=NUM                    Process at most NUM bytes of input\n"
           "  --output=FILE                   Write output to FILE\n"
           "  --help                          Give this help list\n"
           "  --usage                         Give a short usage message\n"
           "  --version                       Print program version\n");
    exit(0);
}

/* Prints version and exits. */
static void version(void)
{
    printf("%s\n", program_version);
    exit(0);
}

static long parse_number(const char *option, const char *value)
{
    char *end;
    errno = 0;
    long number = strtol(value, &end, 0);
    if (errno == ERANGE || end == value || *end || number < 0) {
        fprintf(stderr, "bin2asm: invalid %s '%s'\n", option, value);
        exit(EXIT_FAILURE);
    }
    return number;
}

static void bin2asm(FILE *in, FILE *out, long remaining)
{
    int column = 0;
    int ch;
    while (remaining != 0 && (ch = fgetc(in)) != EOF) {
        if (fprintf(out, "%s$%02X", column ? "," : ".db ", (unsigned int)ch) < 0)
            return;
        if (++column == 16) {
            if (fputc('\n', out) == EOF)
                return;
            column = 0;
        }
        if (remaining > 0)
            --remaining;
    }
    if (column)
        fputc('\n', out);
}

int main(int argc, char **argv)
{
    long offset = 0;
    long length = -1;
    const char *input_filename = NULL;
    const char *output_filename = NULL;

    for (int i = 1; i < argc; ++i) {
        const char *arg = argv[i];
        if (!strncmp(arg, "--offset=", 9)) {
            offset = parse_number("offset", arg + 9);
        } else if (!strncmp(arg, "--length=", 9)) {
            length = parse_number("length", arg + 9);
        } else if (!strncmp(arg, "--output=", 9)) {
            output_filename = arg + 9;
        } else if (!strcmp(arg, "--help")) {
            help();
        } else if (!strcmp(arg, "--usage")) {
            usage();
        } else if (!strcmp(arg, "--version")) {
            version();
        } else if (!strncmp(arg, "--", 2)) {
            fprintf(stderr, "bin2asm: unrecognized option '%s'\n", arg);
            return EXIT_FAILURE;
        } else if (input_filename) {
            fprintf(stderr, "bin2asm: expected a single input file\n");
            return EXIT_FAILURE;
        } else {
            input_filename = arg;
        }
    }
    if (!input_filename) {
        fprintf(stderr, "bin2asm: no filename given\n");
        return EXIT_FAILURE;
    }

    FILE *in = fopen(input_filename, "rb");
    if (!in) {
        fprintf(stderr, "bin2asm: failed to open '%s' for reading\n", input_filename);
        return EXIT_FAILURE;
    }
    if (offset && fseek(in, offset, SEEK_SET) != 0) {
        fprintf(stderr, "bin2asm: failed to seek in '%s'\n", input_filename);
        fclose(in);
        return EXIT_FAILURE;
    }

    FILE *out = stdout;
    if (output_filename) {
        struct stat src, dst;
        if (stat(input_filename, &src) == 0 && stat(output_filename, &dst) == 0 &&
            src.st_dev == dst.st_dev && src.st_ino == dst.st_ino) {
            fprintf(stderr, "bin2asm: input and output must be different files\n");
            fclose(in);
            return EXIT_FAILURE;
        }
        out = fopen(output_filename, "w");
        if (!out) {
            fprintf(stderr, "bin2asm: failed to open '%s' for writing\n", output_filename);
            fclose(in);
            return EXIT_FAILURE;
        }
    }

    bin2asm(in, out, length);
    int read_error = ferror(in);
    int write_error = ferror(out);
    if (fclose(in) != 0 || read_error) {
        fprintf(stderr, "bin2asm: failed to read '%s'\n", input_filename);
        fclose(out);
        return EXIT_FAILURE;
    }
    if (fclose(out) != 0 || write_error) {
        fprintf(stderr, "bin2asm: failed to write output\n");
        return EXIT_FAILURE;
    }
    return 0;
}
