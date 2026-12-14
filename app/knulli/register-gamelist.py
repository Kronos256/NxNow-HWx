#!/usr/bin/env python3
"""Adds NxNow's picture and description to the Ports list of EmulationStation.

    python3 register-gamelist.py <ports folder>

Reads nxnow/gameinfo.xml and merges its entry into <ports folder>/gamelist.xml:
the entry is added when missing, and only its empty fields are filled when
present (the player's own changes and the other ports stay as they are). A
description written by an earlier NxNow version is replaced with the new one.
Exit status: 0 when gamelist.xml was changed, 1 when nothing had to be, 2 on
an error (gamelist.xml unreadable: it is then left untouched).
"""

import os
import sys
import xml.etree.ElementTree as ET

FIELDS = ("name", "desc", "developer", "publisher", "genre", "players", "image", "thumbnail", "marquee")
# First sentence of every description NxNow wrote: such a text is NxNow's own.
OWN_DESCRIPTION = "GeForce NOW cloud gaming on your Anbernic handheld."


def main() -> int:
    ports = sys.argv[1]
    here = os.path.dirname(os.path.abspath(__file__))
    entry = ET.parse(os.path.join(here, "gameinfo.xml")).getroot().find("game")
    gamelist = os.path.join(ports, "gamelist.xml")

    if os.path.exists(gamelist):
        try:
            tree = ET.parse(gamelist)
        except ET.ParseError:
            return 2
        root = tree.getroot()
    else:
        root = ET.Element("gameList")
        tree = ET.ElementTree(root)

    wanted = entry.findtext("path")
    game = None
    for candidate in root.findall("game"):
        path = (candidate.findtext("path") or "").strip()
        if path in (wanted, wanted[2:], os.path.join(ports, wanted[2:])):
            game = candidate
            break

    changed = False
    if game is None:
        root.append(entry)
        changed = True
    else:
        for field in FIELDS:
            value = entry.findtext(field)
            node = game.find(field)
            if node is None:
                ET.SubElement(game, field).text = value
                changed = True
            elif not (node.text or "").strip():
                node.text = value
                changed = True
            elif (field == "desc" and node.text.strip() != (value or "").strip()
                  and node.text.strip().startswith(OWN_DESCRIPTION)):
                node.text = value
                changed = True

    if not changed:
        return 1
    if hasattr(ET, "indent"):
        ET.indent(tree, space="  ")
    temporary = gamelist + ".nxnow-tmp"
    tree.write(temporary, encoding="utf-8", xml_declaration=True)
    os.replace(temporary, gamelist)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception:  # never stop NxNow from starting
        sys.exit(2)
