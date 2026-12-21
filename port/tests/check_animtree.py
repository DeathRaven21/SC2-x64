"""Compare the supplied nested animation trees via literal-table fixtures."""
import re

from check_anim import blueprints, compare


def tree_records():
    for source, kind, data in blueprints():
        if kind != "AnimTreeBlueprint":
            continue
        data.setdefault("Source", source)
        name = re.sub(r"^.*/([^/]+)_[a-z]+\.bp$", r"\1", data["Source"].lower())
        data.setdefault("BlueprintId", name)
        yield source, data["BlueprintId"], kind, data


if __name__ == "__main__":
    compare("animtree", tree_records())
