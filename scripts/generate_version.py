#!/usr/bin/env python3
import argparse
import re
import xml.etree.ElementTree as ET
from pathlib import Path


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
	args = parser.parse_args()
	root = args.root.resolve()

	project = ET.parse(root / "jafnhar.jucer").getroot()
	version = project.attrib["version"]
	match = re.fullmatch(r"(\d+)\.(\d+)\.(\d+)", version)
	if match is None:
		raise ValueError(f"Invalid app version '{version}'; expected major.minor.patch")

	major, minor, patch = (int(part) for part in match.groups())
	if any(part > 255 for part in (major, minor, patch)):
		raise ValueError(f"App version '{version}' components must be in the range 0..255")

	version_number = (major << 16) | (minor << 8) | patch
	cpp_header = (
		"#pragma once\n\n"
		"namespace appVersion\n"
		"{\n"
		f'    inline constexpr char string[] = "{version}";\n'
		f"    inline constexpr int number = 0x{version_number:x};\n"
		"}\n"
	)
	resource_header = (
		f"#define JAFNHAR_VERSION_NUMBERS {major},{minor},{patch},0\n"
		f'#define JAFNHAR_VERSION_STRING "{version}\\0"\n'
	)

	outputs = {
		root / "JuceLibraryCode" / "GeneratedVersion.h": cpp_header,
		root / "Builds" / "VisualStudio2026" / "GeneratedVersion.rc": resource_header,
	}
	for path, content in outputs.items():
		path.parent.mkdir(parents=True, exist_ok=True)
		if not path.exists() or path.read_text(encoding="utf-8") != content:
			path.write_text(content, encoding="utf-8", newline="\n")


if __name__ == "__main__":
	main()
