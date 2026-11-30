from pathlib import Path
import json
import re
import uuid

import pcbnew

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / "04_Hardware" / "KiCad" / "AulaViva_Custom_PCB"
OUT.mkdir(parents=True, exist_ok=True)
PROJECT = "AulaViva_Custom_PCB"
KICAD = Path(r"C:\Program Files\KiCad\10.0\share\kicad")
LIBS = KICAD / "symbols"
FPS = KICAD / "footprints"


def uid():
    return str(uuid.uuid4())


def sexp_block(data, start):
    quote = False
    escaped = False
    depth = 0
    for i in range(start, len(data)):
        ch = data[i]
        if quote:
            if escaped:
                escaped = False
            elif ch == "\\":
                escaped = True
            elif ch == '"':
                quote = False
        elif ch == '"':
            quote = True
        elif ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
            if depth == 0:
                return data[start:i + 1]
    raise ValueError("Unbalanced KiCad S-expression")


def library_symbol(lib, name):
    path = LIBS / f"{lib}.kicad_sym"
    data = path.read_text(encoding="utf-8-sig")
    start = data.find(f'(symbol "{name}"')
    if start < 0:
        raise KeyError(f"Missing KiCad symbol {lib}:{name}")
    return sexp_block(data, start)


def pins_from_symbol(block):
    pins = []
    for match in re.finditer(r"\(pin\s+\w+\s+\w+\s+\(at\s+([^)]+)\)", block):
        pin = sexp_block(block, match.start())
        at = re.search(r"\(at\s+([-\d.]+)\s+([-\d.]+)\s+([-\d.]+)\)", pin)
        name = re.search(r'\(name\s+"([^"]*)"', pin)
        number = re.search(r'\(number\s+"([^"]*)"', pin)
        kind = re.match(r"\(pin\s+(\w+)", pin)
        if at and name and number and kind:
            pins.append({
                "x": float(at.group(1)), "y": float(at.group(2)),
                "angle": float(at.group(3)), "name": name.group(1),
                "number": number.group(1), "kind": kind.group(1)
            })
    return pins


symbols = {}


def add_symbol(lib, name, parent=None):
    key = f"{lib}:{name}"
    if key in symbols:
        return
    if parent:
        add_symbol(lib, parent)
    block = library_symbol(lib, name)
    block = block.replace(f'(symbol "{name}"', f'(symbol "{key}"', 1)
    symbols[key] = {"block": block, "pins": pins_from_symbol(block)}


for lib, name, parent in [
    ("RF_Module", "ESP32-WROOM-32E", None),
    ("Regulator_Switching", "TPS62130", None),
    ("power", "PWR_FLAG", None),
    ("Connector_Generic", "Conn_01x02", None),
    ("Connector_Generic", "Conn_01x04", None),
    ("Connector_Generic", "Conn_01x06", None),
    ("Connector_Generic", "Conn_01x08", None),
    ("Device", "R", None), ("Device", "C", None),
    ("Device", "L", None), ("Device", "LED", None),
]:
    add_symbol(lib, name, parent)

ROOT_UUID = uid()
items = []
symbol_instances = []
project_symbol_paths = []
component_records = {}


def prop(name, value, x, y, hide=False, justify="left"):
    hidden = " (hide yes)" if hide else ""
    justify_part = f" (justify {justify})" if justify else ""
    return (f'\t\t(property "{name}" "{value}" (at {x:.4f} {y:.4f} 0) '
            f'(effects (font (size 1.27 1.27)){justify_part}{hidden}))')


def add_component(lib, name, ref, value, footprint, x, y, pin_nets,
                  rotation=0, note="", on_board=True, in_bom=True):
    # KiCad electrical coordinates must lie on the 1.27 mm schematic grid.
    x = round(x / 1.27) * 1.27
    y = round(y / 1.27) * 1.27
    key = f"{lib}:{name}"
    data = symbols[key]
    comp_uuid = uid()
    # Positions are intentionally spaced for a first, readable functional schematic.
    props = [
        prop("Reference", ref, x - 7.62, y - 2.54),
        prop("Value", value, x - 7.62, y + 0.0),
        prop("Footprint", footprint or "", x, y, True, "left"),
        prop("Datasheet", "~", x, y, True, "left"),
    ]
    pin_defs = data["pins"]
    # A symbol pin is instantiated once, even if the package number bundles several grounds.
    seen_numbers = set()
    pin_entries = []
    for p in pin_defs:
        if p["number"] in seen_numbers:
            continue
        seen_numbers.add(p["number"])
        pin_entries.append(f'\t\t(pin "{p["number"]}" (uuid "{uid()}"))')
        net = pin_nets.get(p["number"], "NC")
        # KiCad symbol-space y increases upward; page-space y increases downward.
        import math
        a = math.radians(rotation)
        sx = p["x"] * math.cos(a) - p["y"] * math.sin(a)
        sy = p["x"] * math.sin(a) + p["y"] * math.cos(a)
        px = x + sx
        py = y - sy
        if net == "NC":
            items.append(f'\t(no_connect (at {px:.4f} {py:.4f}) (uuid "{uid()}"))')
            continue
        pa = math.radians(p["angle"] + rotation)
        # Pin directions are expressed in symbol coordinates (Y up); convert the
        # vertical direction when producing page coordinates (Y down).
        dx = -math.cos(pa)
        dy = -math.sin(pa)
        ex = px + dx * 2.54
        ey = py + dy * 2.54
        wire_uuid = uid()
        items.append(f'''\t(wire (pts (xy {px:.4f} {py:.4f}) (xy {ex:.4f} {ey:.4f}))
\t\t(stroke (width 0) (type default)) (uuid "{wire_uuid}"))''')
        items.append(f'''\t(label "{net}" (at {ex:.4f} {ey:.4f} 0)
\t\t(effects (font (size 1.0 1.0)) (justify left bottom)) (uuid "{uid()}"))''')
    inst = f'''\t(symbol (lib_id "{key}") (at {x:.4f} {y:.4f} {rotation}) (unit 1)
\t\t(exclude_from_sim no) (in_bom {"yes" if in_bom else "no"}) (on_board {"yes" if on_board else "no"}) (dnp no)
\t\t(uuid "{comp_uuid}")
{chr(10).join(props)}
{chr(10).join(pin_entries)}
\t\t(instances (project "{PROJECT}" (path "/{ROOT_UUID}" (reference "{ref}") (unit 1)))))'''
    items.append(inst)
    component_records[ref] = {"lib": key, "value": value, "footprint": footprint,
                              "x": x, "y": y, "pins": pin_nets}


def pinmap(connector, nets):
    return {str(i + 1): net for i, net in enumerate(nets)}


# Provisional interface choices are documented separately and are not Fallen approvals.
add_component("Connector_Generic", "Conn_01x02", "J1", "5V REGULATED INPUT (PROVISIONAL)",
              "Connector_PinHeader_2.54mm:PinHeader_1x02_P2.54mm_Vertical", 38, 36,
              {"1": "VIN_5V", "2": "GND"})
add_component("Regulator_Switching", "TPS62130", "U2", "TPS62132 (3V3 fixed, provisional)",
              "Package_DFN_QFN:VQFN-16-1EP_3x3mm_P0.5mm_EP1.68x1.68mm_ThermalVias", 86, 47,
              {"1": "SW", "2": "SW", "3": "SW", "4": "NC", "5": "GND",
               "6": "GND", "7": "GND", "8": "GND", "9": "SS_CAP", "10": "VIN_5V",
               "11": "VIN_5V", "12": "VIN_5V", "13": "VIN_5V", "14": "3V3", "15": "GND",
               "16": "GND", "17": "GND"})
add_component("Device", "L", "L1", "2.2 uH (reference value; part TBD)",
              "Inductor_SMD:L_Coilcraft_XAL4040-XXX", 115, 39, {"1": "SW", "2": "3V3"}, 90)
add_component("Device", "C", "C1", "10 uF (reference value; part TBD)",
              "Capacitor_SMD:C_0603_1608Metric", 65, 26, {"1": "VIN_5V", "2": "GND"})
add_component("Device", "C", "C2", "22 uF (reference value; part TBD)",
              "Capacitor_SMD:C_0603_1608Metric", 126, 26, {"1": "3V3", "2": "GND"})
add_component("Device", "C", "C3", "3.3 nF (soft-start reference; part TBD)",
              "Capacitor_SMD:C_0603_1608Metric", 86, 70, {"1": "SS_CAP", "2": "GND"})

# The chosen module symbol/footprint is from the installed KiCad library and matches
# Espressif's WROOM-32E land-pattern family. Its use remains pending Fallen approval.
add_component("RF_Module", "ESP32-WROOM-32E", "U1", "ESP32-WROOM-32E (PENDING APPROVAL)",
              "RF_Module:ESP32-WROOM-32E", 206, 89,
              {"2": "3V3", "3": "EN", "4": "NC", "5": "NC", "6": "NC", "7": "NC",
               "8": "NC", "9": "NC", "10": "LED_R_N", "11": "LED_G_N", "12": "LED_B_N",
               "13": "NC", "14": "NC", "16": "NC", "17": "NC", "18": "NC", "19": "NC",
               "20": "NC", "21": "NC", "22": "NC", "23": "NC", "24": "NC", "25": "BOOT_N",
               "26": "NC", "27": "PMS_TX", "28": "PMS_RX", "29": "NC", "30": "NC",
               "31": "NC", "32": "NC", "33": "SDA", "34": "UART0_RX", "35": "UART0_TX",
               "36": "SCL", "37": "NC", "[1,15,38,39]": "GND"})

# Board-defined 2.54 mm headers; cable adapters are required. Breakout acceptance,
# exact models and pin order on purchased sensor boards remain pending.
add_component("Connector_Generic", "Conn_01x08", "J2", "PMS5003 interface (adapter header; pending module)",
              "Connector_PinHeader_2.54mm:PinHeader_1x08_P2.54mm_Vertical", 40, 105,
              pinmap("J2", ["VIN_5V", "GND", "PM_SET", "PMS_RX", "PMS_TX", "PM_RESET_N", "NC", "NC"]))
for ref, val, y in [("J3", "SCD41 breakout I2C (PENDING APPROVAL)", 135),
                    ("J4", "BME280 breakout I2C (PENDING APPROVAL)", 155),
                    ("J5", "OLED I2C panel (PENDING APPROVAL)", 175)]:
    add_component("Connector_Generic", "Conn_01x04", ref, val,
                  "Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical", 40, y,
                  {"1": "3V3", "2": "GND", "3": "SDA", "4": "SCL"})
add_component("Connector_Generic", "Conn_01x06", "J6", "3V3 TTL UART programming adapter",
              "Connector_PinHeader_2.54mm:PinHeader_1x06_P2.54mm_Vertical", 270, 69,
              {"1": "3V3", "2": "GND", "3": "UART0_TX", "4": "UART0_RX", "5": "EN", "6": "BOOT_N"})

# On-board I2C pull-ups; external module pull-ups must be checked/disabled if they
# make the combined bus pull-up resistance too low.
for ref, net, y in [("R1", "SDA", 133), ("R2", "SCL", 147)]:
    add_component("Device", "R", ref, "4.7 kOhm (provisional bus pull-up)",
                  "Resistor_SMD:R_0603_1608Metric", 75, y, {"1": "3V3", "2": net})
for ref, net, y in [("R3", "PM_SET", 107), ("R4", "PM_RESET_N", 121)]:
    add_component("Device", "R", ref, "10 kOhm (PMS control pull-up)",
                  "Resistor_SMD:R_0603_1608Metric", 75, y, {"1": "3V3", "2": net})
for ref, net, y in [("R5", "EN", 44), ("R6", "BOOT_N", 57)]:
    add_component("Device", "R", ref, "10 kOhm (ESP32 strap pull-up)",
                  "Resistor_SMD:R_0603_1608Metric", 151, y, {"1": "3V3", "2": net})
for ref, net, y in [("R7", "LED_R_N", 25), ("R8", "LED_G_N", 39), ("R9", "LED_B_N", 53)]:
    add_component("Device", "R", ref, "1 kOhm (provisional; recalculate for selected LED)",
                  "Resistor_SMD:R_0603_1608Metric", 225, y, {"1": "3V3", "2": f"{net}_A"})
for ref, color, net, y in [("D1", "Red status LED", "LED_R_N", 25),
                            ("D2", "Green status LED", "LED_G_N", 39),
                            ("D3", "Blue status LED", "LED_B_N", 53)]:
    add_component("Device", "LED", ref, color,
                  "LED_SMD:LED_0603_1608Metric", 246, y, {"1": net, "2": f"{net}_A"})

# ERC source markers only; these have no PCB footprint and are not BOM parts.
for ref, net, x in [("#FLG01", "VIN_5V", 38), ("#FLG02", "3V3", 50), ("#FLG03", "GND", 62)]:
    add_component("power", "PWR_FLAG", ref, "PWR_FLAG", "", x, 195,
                  {"1": net}, on_board=False, in_bom=False)

# Reset and boot controls are provided on the programming header. These capacitors
# decouple the module supply; exact placement is required in PCB layout.
add_component("Device", "C", "C4", "100 nF module decoupling", "Capacitor_SMD:C_0603_1608Metric",
              170, 25, {"1": "3V3", "2": "GND"})
add_component("Device", "C", "C5", "1 uF EN reset delay (provisional; check Espressif ref circuit)",
              "Capacitor_SMD:C_0603_1608Metric", 170, 39, {"1": "EN", "2": "GND"})
add_component("Device", "C", "C6", "100 nF AVIN bypass (reference value; part TBD)",
              "Capacitor_SMD:C_0603_1608Metric", 75, 55, {"1": "VIN_5V", "2": "GND"})

library_text = "\n".join(v["block"] for v in symbols.values())
notes = [
    (43, 15, "AULAVIVA — INITIAL CUSTOM PCB | KiCad 10.0.8"),
    (43, 19, "PROVISIONAL DESIGN: WROOM and all purchased peripheral modules require Fallen approval."),
    (43, 23, "Sensor/display headers are board-defined adapters; verify each module pin order, logic and power before use."),
    (43, 27, "5V input must be externally regulated. No reverse-polarity protection in this draft; keyed input is required."),
    (43, 31, "No selected orderable connector, LED, inductor or capacitor parts. Values/footprints remain review items."),
]
for x, y, text in notes:
    items.append(f'''\t(text "{text}" (at {x} {y} 0)
\t\t(effects (font (size 1.27 1.27)) (justify left bottom)) (uuid "{uid()}"))''')

sch = f'''(kicad_sch (version 20250114) (generator "eeschema") (generator_version "10.0")
 (uuid "{ROOT_UUID}") (paper "A4")
 (title_block (title "AulaViva Custom PCB") (rev "A0 - provisional") (comment 1 "WROOM approval and peripheral models pending"))
 (lib_symbols
{library_text}
 )
{chr(10).join(items)}
 (sheet_instances (path "/" (page "1")))
 (embedded_fonts no)
)
'''
(OUT / f"{PROJECT}.kicad_sch").write_text(sch, encoding="utf-8")

# Project settings copied from the installed KiCad 10 default project template.
template_pro = KICAD / "template" / "kicad.kicad_pro"
pro = json.loads(template_pro.read_text(encoding="utf-8"))
pro["meta"]["filename"] = f"{PROJECT}.kicad_pro"
(OUT / f"{PROJECT}.kicad_pro").write_text(json.dumps(pro, indent=2) + "\n", encoding="utf-8")

# Two-layer preliminary placement board. Outline is a layout study (90 x 65 mm),
# not an enclosure-derived or fabrication-approved dimension.
board = pcbnew.BOARD()
board.SetCopperLayerCount(2)
board.GetTitleBlock().SetTitle("AulaViva Custom PCB")
board.GetTitleBlock().SetRevision("A0 provisional")
board.GetTitleBlock().SetComment(0, "Unrouted draft; WROOM/peripheral approval pending")

def v2(x, y):
    return pcbnew.VECTOR2I(pcbnew.FromMM(x), pcbnew.FromMM(y))

outline = pcbnew.PCB_SHAPE(board)
outline.SetShape(pcbnew.SHAPE_T_RECT)
outline.SetStart(v2(0, 0))
outline.SetEnd(v2(90, 65))
outline.SetLayer(pcbnew.Edge_Cuts)
outline.SetWidth(pcbnew.FromMM(0.05))
board.Add(outline)

net_names = sorted({
    "GND", "VIN_5V", "3V3", "SW", "SS_CAP", "EN", "BOOT_N", "SDA", "SCL",
    "PMS_RX", "PMS_TX", "PM_SET", "PM_RESET_N", "UART0_TX", "UART0_RX",
    "LED_R_N", "LED_G_N", "LED_B_N", "LED_R_N_A", "LED_G_N_A", "LED_B_N_A"
})
nets = {}
for index, name in enumerate(net_names, start=1):
    # Local schematic labels export with their sheet path (for example /SDA).
    net = pcbnew.NETINFO_ITEM(board, "/" + name)
    board.Add(net)
    nets[name] = net

fp_by_ref = {}
placements = {
    "U1": ("RF_Module", "ESP32-WROOM-32E", 20, 18, 0),
    "U2": ("Package_DFN_QFN", "VQFN-16-1EP_3x3mm_P0.5mm_EP1.68x1.68mm_ThermalVias", 61, 20, 0),
    "J1": ("Connector_PinHeader_2.54mm", "PinHeader_1x02_P2.54mm_Vertical", 8, 55, 90),
    "J2": ("Connector_PinHeader_2.54mm", "PinHeader_1x08_P2.54mm_Vertical", 68, 36, 90),
    "J3": ("Connector_PinHeader_2.54mm", "PinHeader_1x04_P2.54mm_Vertical", 40, 57, 90),
    "J4": ("Connector_PinHeader_2.54mm", "PinHeader_1x04_P2.54mm_Vertical", 52, 57, 90),
    "J5": ("Connector_PinHeader_2.54mm", "PinHeader_1x04_P2.54mm_Vertical", 64, 57, 90),
    # Keep the programming header clear of the WROOM antenna keep-out region.
    "J6": ("Connector_PinHeader_2.54mm", "PinHeader_1x06_P2.54mm_Vertical", 72, 8, 90),
    "L1": ("Inductor_SMD", "L_Coilcraft_XAL4040-XXX", 72, 19, 0),
}
for ref, val, x, y, angle in [
    ("C1", "10uF", 51, 28, 0), ("C2", "22uF", 79, 25, 0),
    ("C3", "3.3nF", 66, 31, 0), ("C4", "100nF", 28, 36, 0),
    ("C5", "1uF", 34, 36, 0),
    ("C6", "100nF", 55, 36, 0),
    ("R1", "4.7k", 42, 45, 90), ("R2", "4.7k", 46, 45, 90),
    ("R3", "10k", 52, 45, 90), ("R4", "10k", 56, 45, 90),
    ("R5", "10k", 60, 45, 90), ("R6", "10k", 64, 45, 90),
    ("R7", "1k", 42, 50, 90), ("R8", "1k", 46, 50, 90), ("R9", "1k", 50, 50, 90),
    ("D1", "LED_R", 56, 50, 0), ("D2", "LED_G", 60, 50, 0), ("D3", "LED_B", 64, 50, 0),
]:
    if ref.startswith("C"):
        placements[ref] = ("Capacitor_SMD", "C_0603_1608Metric", x, y, angle)
    elif ref.startswith("R"):
        placements[ref] = ("Resistor_SMD", "R_0603_1608Metric", x, y, angle)
    else:
        placements[ref] = ("LED_SMD", "LED_0603_1608Metric", x, y, angle)

for ref, (lib, name, x, y, angle) in placements.items():
    fp = pcbnew.FootprintLoad(str(FPS / f"{lib}.pretty"), name)
    if fp is None:
        raise RuntimeError(f"Could not load footprint {lib}:{name}")
    fp.SetReference(ref)
    fp.SetValue(component_records[ref]["value"])
    fp.SetFPIDAsString(f"{lib}:{name}")
    fp.SetPosition(v2(x, y))
    fp.SetOrientationDegrees(angle)
    fp.Reference().SetPosition(v2(x, max(3, y - 3)))
    board.Add(fp)
    fp_by_ref[ref] = fp

# Mirror the schematic pin-to-net definitions on the preliminary PCB.
maps = {
    "U1": {"2":"3V3","3":"EN","10":"LED_R_N","11":"LED_G_N","12":"LED_B_N","25":"BOOT_N","27":"PMS_TX","28":"PMS_RX","33":"SDA","34":"UART0_RX","35":"UART0_TX","36":"SCL","1":"GND","15":"GND","38":"GND","39":"GND"},
    "U2": {"1":"SW","2":"SW","3":"SW","4":"NC","5":"GND","6":"GND","7":"GND","8":"GND","9":"SS_CAP","10":"VIN_5V","11":"VIN_5V","12":"VIN_5V","13":"VIN_5V","14":"3V3","15":"GND","16":"GND","17":"GND"},
    "J1": {"1":"VIN_5V","2":"GND"},
    "J2": {"1":"VIN_5V","2":"GND","3":"PM_SET","4":"PMS_RX","5":"PMS_TX","6":"PM_RESET_N"},
    "J3": {"1":"3V3","2":"GND","3":"SDA","4":"SCL"},
    "J4": {"1":"3V3","2":"GND","3":"SDA","4":"SCL"},
    "J5": {"1":"3V3","2":"GND","3":"SDA","4":"SCL"},
    "J6": {"1":"3V3","2":"GND","3":"UART0_TX","4":"UART0_RX","5":"EN","6":"BOOT_N"},
    "L1": {"1":"SW","2":"3V3"},
    "C1": {"1":"VIN_5V","2":"GND"}, "C2": {"1":"3V3","2":"GND"},
    "C3": {"1":"SS_CAP","2":"GND"}, "C4": {"1":"3V3","2":"GND"},
    "C5": {"1":"EN","2":"GND"}, "C6": {"1":"VIN_5V","2":"GND"},
    "R1": {"1":"3V3","2":"SDA"}, "R2": {"1":"3V3","2":"SCL"},
    "R3": {"1":"3V3","2":"PM_SET"}, "R4": {"1":"3V3","2":"PM_RESET_N"},
    "R5": {"1":"3V3","2":"EN"}, "R6": {"1":"3V3","2":"BOOT_N"},
    "R7": {"1":"3V3","2":"LED_R_N_A","2":"LED_R_N_A"},
    "R8": {"1":"3V3","2":"LED_G_N_A"}, "R9": {"1":"3V3","2":"LED_B_N_A"},
    "D1": {"1":"LED_R_N","2":"LED_R_N_A"}, "D2": {"1":"LED_G_N","2":"LED_G_N_A"},
    "D3": {"1":"LED_B_N","2":"LED_B_N_A"},
}
for ref, fp in fp_by_ref.items():
    pmap = maps.get(ref, {})
    for pad in fp.Pads():
        name = pad.GetNumber()
        if name in pmap and pmap[name] in nets:
            pad.SetNet(nets[pmap[name]])

# Board notes and courtyard-independent provisional outline.
txt = pcbnew.PCB_TEXT(board)
txt.SetText("AULAVIVA | REV A0 PROVISIONAL | UNROUTED")
txt.SetPosition(v2(6, 6))
txt.SetLayer(pcbnew.F_SilkS)
txt.SetTextSize(v2(1.2, 1.2))
txt.SetTextThickness(pcbnew.FromMM(0.18))
board.Add(txt)

# Mounting holes are not placed until enclosure geometry is known. The board is
# intentionally not routed; DRC will report unrouted connections.
pcbnew.SaveBoard(str(OUT / f"{PROJECT}.kicad_pcb"), board)

print(f"Created project sources in {OUT}")
print(f"Schematic components: {len(component_records)}; PCB footprints: {len(fp_by_ref)}")
