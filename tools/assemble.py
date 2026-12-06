"""Build the read-only instruction array from one line-oriented VM script."""
import pathlib
import sys

registers = (
    "MODE", "PLAYER", "ROW", "CELL", "HAZARD", "SCORE", "LIVES",
    "MOVE", "ACTION", "BEAT", "RANDOM_CELL", "RANDOM_GAP"
)
patterns = {
    "HALT": "", "SET": "av", "COPY": "ab", "ADD": "av", "MOD": "av",
    "JEQ": "avt", "JEQR": "abt", "JLTR": "abt", "JLT": "avt", "JMP": "t",
}
source, destination = map(pathlib.Path, sys.argv[1:])
labels = {}
instructions = []
for number, line in enumerate(source.read_text(encoding="utf-8").splitlines(), 1):
    tokens = line.partition("#")[0].split()
    if not tokens:
        continue
    if len(tokens) == 1 and tokens[0].endswith(":"):
        name = tokens[0][:-1]
        if name in labels:
            raise SystemExit(f"{source}:{number}: duplicate label")
        labels[name] = len(instructions)
        continue
    instructions.append((number, tokens))

def encode(operation, args):
    form = patterns[operation]
    if len(args) != len(form):
        raise ValueError(f"{operation}: expected {len(form)} arguments")
    result = dict(a=0, b=0, t=0, v=0)
    for field, argument in zip(form, args):
        value = (registers.index(argument) if field in "ab"
                 else labels[argument] if field == "t" else int(argument))
        if field == "t" and not 0 <= value < min(len(instructions), 256):
            raise ValueError("invalid branch target")
        if field == "v" and not -(2**31) <= value < 2**31:
            raise ValueError("invalid immediate value")
        result[field] = value
    return "    {" + ", ".join([operation, *(str(result[k]) for k in "abtv")]) + "},\n"

with destination.open("w", encoding="utf-8") as file:
    for index, name in enumerate(registers):
        file.write(f"#define R_{name} {index}\n")
    file.write("static const Instruction game_code[] = {\n")
    for number, (operation, *args) in instructions:
        try:
            file.write(encode(operation, args))
        except (ValueError, KeyError) as error:
            destination.unlink(missing_ok=True)
            raise SystemExit(f"{source}:{number}: {error}")
    file.write("};\n")
