file(READ "${SRC}" hex HEX)
string(LENGTH "${hex}" hex_len)
math(EXPR byte_len "${hex_len} / 2")
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1, " bytes "${hex}")
file(WRITE "${DST}"
    "#pragma once\n"
    "static const unsigned char noah_icon_png[] = {\n"
    "    ${bytes}\n"
    "};\n"
    "static const unsigned int noah_icon_png_size = ${byte_len};\n"
)
