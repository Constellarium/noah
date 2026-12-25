#!/usr/bin/env python3
"""Compile a text AndroidManifest.xml into Android binary XML (AXML).

This replaces the one thing aapt2 would do for NOAH's APK, so the APK can be
built on hosts where aapt2 does not run (it ships for x86-64 only). Only what
a manifest needs is supported: elements and attributes, no text nodes, and
references to framework resources only (@android:type/name), since the APK
carries no resources.arsc.

Resource ids of android: attributes, framework resources and the named enum
and flag values are read from android.jar with javap, so nothing is
hard-coded.

usage: axml.py --android-jar android.jar --javap javap in.xml out.xml
"""

import argparse
import re
import struct
import subprocess
import sys
import xml.etree.ElementTree as ET

ANDROID_NS = "http://schemas.android.com/apk/res/android"

RES_XML_TYPE = 0x0003
RES_STRING_POOL_TYPE = 0x0001
RES_XML_RESOURCE_MAP_TYPE = 0x0180
RES_XML_START_NAMESPACE_TYPE = 0x0100
RES_XML_END_NAMESPACE_TYPE = 0x0101
RES_XML_START_ELEMENT_TYPE = 0x0102
RES_XML_END_ELEMENT_TYPE = 0x0103

TYPE_REFERENCE = 0x01
TYPE_STRING = 0x03
TYPE_INT_DEC = 0x10
TYPE_INT_HEX = 0x11
TYPE_INT_BOOLEAN = 0x12

NO_INDEX = 0xFFFFFFFF

INT_ATTRS = {"versionCode", "minSdkVersion", "targetSdkVersion", "maxSdkVersion"}
# attribute -> (class in android.jar, constant prefix) for named values.
ENUM_ATTRS = {
    "launchMode": ("android.content.pm.ActivityInfo", "LAUNCH_"),
    "screenOrientation": ("android.content.pm.ActivityInfo", "SCREEN_ORIENTATION_"),
    "installLocation": ("android.content.pm.PackageInfo", "INSTALL_LOCATION_"),
}
FLAG_ATTRS = {
    "configChanges": ("android.content.pm.ActivityInfo", "CONFIG_"),
}


class Javap:
    def __init__(self, javap, jar):
        self.javap = javap
        self.jar = jar
        self.cache = {}

    def constants(self, cls):
        if cls not in self.cache:
            out = subprocess.run([self.javap, "-classpath", self.jar, "-constants", cls],
                                 check=True, capture_output=True, text=True).stdout
            self.cache[cls] = {m.group(1): int(m.group(2)) for m in
                               re.finditer(r"static final int (\w+) = (-?\d+);", out)}
        return self.cache[cls]

    def attr_id(self, name):
        ids = self.constants("android.R$attr")
        if name not in ids:
            sys.exit(f"axml: unknown attribute android:{name}")
        return ids[name]

    def resource_id(self, rtype, name):
        ids = self.constants(f"android.R${rtype}")
        key = name.replace(".", "_")
        if key not in ids:
            sys.exit(f"axml: unknown resource @android:{rtype}/{name}")
        return ids[key]


def snake(name):
    return re.sub(r"(?<!^)(?=[A-Z])", "_", name).upper()


class StringPool:
    def __init__(self):
        self.strings = []
        self.index = {}

    def add(self, s):
        if s not in self.index:
            self.index[s] = len(self.strings)
            self.strings.append(s)
        return self.index[s]

    def encode(self):
        offsets = []
        data = bytearray()
        for s in self.strings:
            offsets.append(len(data))
            units = s.encode("utf-16-le")
            n = len(units) // 2
            if n > 0x7FFF:
                sys.exit("axml: string too long")
            data += struct.pack("<H", n) + units + b"\0\0"
        while len(data) % 4:
            data += b"\0"
        header_size = 28
        strings_start = header_size + 4 * len(offsets)
        size = strings_start + len(data)
        return (struct.pack("<HHIIIIII", RES_STRING_POOL_TYPE, header_size, size,
                            len(self.strings), 0, 0, strings_start, 0)
                + b"".join(struct.pack("<I", o) for o in offsets) + bytes(data))


def encode_value(jp, pool, local, raw):
    """Return (rawValue string index or NO_INDEX, dataType, data)."""
    if raw.startswith("@android:"):
        rtype, _, name = raw[len("@android:"):].partition("/")
        return NO_INDEX, TYPE_REFERENCE, jp.resource_id(rtype, name)
    if raw.startswith("@"):
        sys.exit(f"axml: only framework references are supported: {raw}")
    if local in ENUM_ATTRS:
        cls, prefix = ENUM_ATTRS[local]
        consts = jp.constants(cls)
        key = prefix + snake(raw)
        if key not in consts:
            sys.exit(f"axml: unknown value {raw!r} for android:{local}")
        return NO_INDEX, TYPE_INT_DEC, consts[key] & 0xFFFFFFFF
    if local in FLAG_ATTRS:
        cls, prefix = FLAG_ATTRS[local]
        consts = jp.constants(cls)
        bits = 0
        for flag in raw.split("|"):
            key = prefix + snake(flag.strip())
            if key not in consts:
                sys.exit(f"axml: unknown flag {flag!r} for android:{local}")
            bits |= consts[key]
        return NO_INDEX, TYPE_INT_HEX, bits & 0xFFFFFFFF
    if raw in ("true", "false"):
        return NO_INDEX, TYPE_INT_BOOLEAN, 0xFFFFFFFF if raw == "true" else 0
    if re.fullmatch(r"0x[0-9a-fA-F]+", raw):
        return NO_INDEX, TYPE_INT_HEX, int(raw, 16) & 0xFFFFFFFF
    if local in INT_ATTRS:
        return NO_INDEX, TYPE_INT_DEC, int(raw) & 0xFFFFFFFF
    idx = pool.add(raw)
    return idx, TYPE_STRING, idx


def compile_manifest(src, jp):
    root = ET.parse(src).getroot()

    # Pass 1: every android: attribute name, in resource-id order, goes first in
    # the string pool so the resource map can line up with it.
    attr_names = set()
    for el in root.iter():
        for key in el.attrib:
            if key.startswith("{" + ANDROID_NS + "}"):
                attr_names.add(key.split("}", 1)[1])
    res_attrs = sorted(attr_names, key=jp.attr_id)
    pool = StringPool()
    for name in res_attrs:
        pool.add(name)
    resmap = [jp.attr_id(n) for n in res_attrs]

    prefix_idx = pool.add("android")
    uri_idx = pool.add(ANDROID_NS)

    body = bytearray()
    line = [1]

    def node_header(ctype, size):
        line[0] += 1
        return struct.pack("<HHIII", ctype, 16, size, line[0], NO_INDEX)

    def emit(el):
        tag = el.tag
        if tag.startswith("{"):
            sys.exit(f"axml: namespaced element {tag} not supported")
        name_idx = pool.add(tag)
        attrs = []
        for key, raw in el.attrib.items():
            if key.startswith("{" + ANDROID_NS + "}"):
                local = key.split("}", 1)[1]
                ns, resid = uri_idx, jp.attr_id(local)
            elif key.startswith("{"):
                sys.exit(f"axml: unsupported namespace in {key}")
            else:
                local, ns, resid = key, NO_INDEX, 0
            raw_idx, dtype, data = encode_value(jp, pool, local, raw)
            attrs.append((resid, ns, pool.add(local), raw_idx, dtype, data))
        attrs.sort(key=lambda a: (a[0], a[2]))
        attr_bytes = b"".join(struct.pack("<IIIHBBI", ns, nm, raw_idx, 8, 0, dtype, data)
                              for _, ns, nm, raw_idx, dtype, data in attrs)
        ext = struct.pack("<IIHHHHHH", NO_INDEX, name_idx, 20, 20, len(attrs), 0, 0, 0)
        body.extend(node_header(RES_XML_START_ELEMENT_TYPE, 16 + len(ext) + len(attr_bytes)))
        body.extend(ext + attr_bytes)
        for child in el:
            emit(child)
        body.extend(node_header(RES_XML_END_ELEMENT_TYPE, 24))
        body.extend(struct.pack("<II", NO_INDEX, name_idx))

    body.extend(node_header(RES_XML_START_NAMESPACE_TYPE, 24))
    body.extend(struct.pack("<II", prefix_idx, uri_idx))
    emit(root)
    body.extend(node_header(RES_XML_END_NAMESPACE_TYPE, 24))
    body.extend(struct.pack("<II", prefix_idx, uri_idx))

    pool_bytes = pool.encode()
    resmap_bytes = struct.pack("<HHI", RES_XML_RESOURCE_MAP_TYPE, 8, 8 + 4 * len(resmap)) + \
        b"".join(struct.pack("<I", r) for r in resmap)
    total = 8 + len(pool_bytes) + len(resmap_bytes) + len(body)
    return struct.pack("<HHI", RES_XML_TYPE, 8, total) + pool_bytes + resmap_bytes + bytes(body)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--android-jar", required=True)
    ap.add_argument("--javap", default="javap")
    ap.add_argument("src")
    ap.add_argument("dst")
    args = ap.parse_args()
    out = compile_manifest(args.src, Javap(args.javap, args.android_jar))
    with open(args.dst, "wb") as f:
        f.write(out)


if __name__ == "__main__":
    main()
