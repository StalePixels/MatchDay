"""The colours of a match on Layer 2, by index. src/view/colours.h has the names that the program needs."""
NAMES = {}
COLOURS = [0] * 256


def ramp(first, name, values):
    for i, v in enumerate(values):
        COLOURS[first + i] = v
    NAMES[name] = first


ramp(0, 'BLACK', [0o000, 0o111, 0o222, 0o333, 0o444, 0o555, 0o666, 0o777])     # greys too
ramp(8, 'GRASS', [0o020, 0o130, 0o131, 0o141, 0o141, 0o151, 0o161, 0o030])
ramp(16, 'LINE', [0o777, 0o676, 0o464])
ramp(20, 'NET', [0o575, 0o363])
ramp(24, 'RED', [0o200, 0o400, 0o600, 0o722])
ramp(28, 'BLUE', [0o002, 0o014, 0o026, 0o247])
ramp(32, 'YELLOW', [0o420, 0o640, 0o760, 0o775])
ramp(36, 'GREEN', [0o010, 0o021, 0o042, 0o163])
ramp(40, 'ORANGE', [0o310, 0o520, 0o730, 0o752])
# the crowd: skins, then clothes of four stands, dark and light
ramp(48, 'FACE', [0o311, 0o532, 0o743, 0o764])
ramp(52, 'COAT', [0o111, 0o223, 0o200, 0o511, 0o013, 0o135, 0o320, 0o651, 0o021, 0o143, 0o222, 0o555, 0o302, 0o514, 0o110, 0o432])
ramp(68, 'STAND', [0o011, 0o112, 0o223, 0o445])
COLOURS[227] = 0o707
