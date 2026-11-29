"""Writes plugin.pipl from core/resources/pipl.json with the SDK's PiPL generator.

Usage: python pipl.py <sdk-pipl-tool-dir> <pipl.json> <output-file>

The SDK's own create_pipl.py writes the binary through a text-mode file,
where a 0x0A byte becomes CR LF on Windows. This wrapper builds the same
bytes in memory and writes them in binary mode.
"""
import io
import json
import os
import sys


def main(argv):
    if len(argv) != 4:
        sys.stderr.write(__doc__)
        return 2
    tool_dir, input_path, output_path = argv[1], argv[2], argv[3]
    sys.path.insert(0, tool_dir)
    from pipl_gen import pipl_gen  # noqa: E402  (the SDK's module)

    with open(input_path, encoding='utf-8') as f:
        entries = json.load(f)
    if not isinstance(entries, list) or not entries:
        sys.stderr.write('pipl.json must hold a non-empty list\n')
        return 1

    objects = []
    for entry in entries:
        obj = pipl_gen.pipl()
        if entry.get('name'):
            obj.add_plugin_name(str(entry['name']))
        if entry.get('entry_point'):
            obj.add_plugin_entry(str(entry['entry_point']))
        if entry.get('stsp') is True:
            obj.add_plugin_stsp(1)
        objects.append(obj)

    buf = io.StringIO()
    buf.write(pipl_gen.make_4_byte_hex_string(len(objects)))
    for obj in objects:
        pipl_gen.generate_pipl_bin(obj, buf)
    data = buf.getvalue().encode('latin-1')

    os.makedirs(os.path.dirname(os.path.abspath(output_path)), exist_ok=True)
    tmp = output_path + '.tmp'
    with open(tmp, 'wb') as f:
        f.write(data)
    os.replace(tmp, output_path)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
