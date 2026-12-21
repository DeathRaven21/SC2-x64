"""Compare native ability loading, mask generation and Lua write-back on bp.scd."""
import subprocess

from blueprint_data import BUILD, blueprints, pack_record


def compare(test, kind):
    records = [(path, pack_record(path, name, fields))
               for path, name, fields in blueprints() if name == kind]
    if not records:
        raise ValueError(f"No {kind} records in supplied archive")
    data = b"".join(blob for _, blob in records)

    def run(arch):
        return subprocess.run([str(BUILD / f"{arch}_{test}.exe"), "--input"],
                              cwd=BUILD, input=data, stdout=subprocess.PIPE, check=True).stdout

    expected = run("orig32")
    actual = run("port64")
    if actual != expected:
        for index, (a, b) in enumerate(zip(actual, expected)):
            if a != b:
                raise ValueError(f"{kind} mismatch at {index}: {actual[index:index+160]!r} != {expected[index:index+160]!r}")
        raise ValueError(f"{kind} transcript length mismatch")
    for path, _ in records:
        if path.encode() not in expected:
            raise ValueError(f"Missing {path} in transcript")
    print(f"{len(records)} supplied {kind} records matched, {len(expected):,} transcript bytes")


if __name__ == "__main__":
    compare("abilitybp", "AbilityBlueprint")
