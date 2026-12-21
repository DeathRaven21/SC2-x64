"""Read-only round trips through SCM factories and mounted search paths."""
from collections import defaultdict
from check_sca import mounted, resources
from check_scm import checked_mesh


def main():
    total = logical = 0
    for archive, batch in groups():
        mounted("scmfactory", {archive: batch})
        total += len(batch)
        logical += len({name.lower().replace("\\", "/").replace(".win.", ".") for name, _ in batch})
    if not total:
        raise ValueError("No meshes")
    print(f"SCM factory reloaded {logical} names from {total} physical records")


def groups():
    # A .win.scm can be shadowed by a literal .scm in the same archive.
    # Keep aliases together and limit native fixture memory per invocation.
    group = defaultdict(list)
    last = None
    for archive, name, data in resources(".scm"):
        checked_mesh(data)
        if archive != last:
            yield from batches(last, group)
            group.clear()
            last = archive
        key = name.lower().replace("\\", "/").replace(".win.", ".")
        group[key].append((name, data))
    yield from batches(last, group)


def batches(archive, group):
    files = []
    size = 0
    for items in group.values():
        files.extend(items)
        size += sum(len(data) for _, data in items)
        if size >= 12 << 20:
            yield archive, files
            files = []
            size = 0
    if files:
        yield archive, files


if __name__ == "__main__":
    main()
