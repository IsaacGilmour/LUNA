"""Export this repository's committed starter into a fresh local Git project."""
import argparse
import io
import json
from pathlib import Path
import re
import subprocess
import uuid
import zipfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("destination", type=Path, help="New directory, e.g. ../desk-clock")
args = parser.parse_args()
root = Path(__file__).resolve().parent
target = args.destination.absolute()
name = target.name
if not re.fullmatch(r"[a-z][a-z0-9-]{0,30}", name):
    parser.error("Use 1–31 lowercase letters, digits or hyphens, starting with a letter.")
if target.resolve().is_relative_to(root):
    parser.error("Choose a directory outside the template.")
if target.exists() or target.is_symlink():
    parser.error("Destination already exists.")

data = subprocess.check_output(["git", "archive", "--format=zip", "HEAD"], cwd=root)
target.mkdir()
with zipfile.ZipFile(io.BytesIO(data)) as archive:
    archive.extractall(target)
manifest = target / "package.json"
app = json.loads(manifest.read_text())
app["name"] = app["pebble"]["displayName"] = name
app["pebble"]["uuid"] = str(uuid.uuid4())
manifest.write_text(json.dumps(app, indent=2) + "\n")
subprocess.run(["git", "init", "-b", "main"], cwd=target, check=True)
subprocess.run(["git", "add", "--", "."], cwd=target, check=True)
print(target, app["pebble"]["uuid"])
