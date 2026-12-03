#!/usr/bin/env python3
"""Generate the MSP3520 (Hosyond 3.5" ILI9488 SPI) mechanical board for STEP export.

Writes, next to this script:
  3dmodels/*.step          simple box solids (LCD, touch panel, active area, SD socket)
  MSP3520.pretty/*.kicad_mod  footprints that carry those models
  fp-lib-table             registers MSP3520.pretty as ${KIPRJMOD}
  <project>.kicad_pcb      board outline, mounting holes, header, LCD, SD socket (or the
                           "must be removed" note where it was, see SD_SOCKET_FITTED)

All dimensions come from lcdwiki's MSP3520_Size.pdf (LCM OUTLINE V1.0) and are in mm,
measured in the FRONT view (display side up, 14-pin header at the bottom edge),
x from the board's left edge, y from its top edge. Change a value and re-run with the
system python3 (needs KiCad's pcbnew module) while the PCB editor is closed:
    python3 make_board.py
"""
import os
import pcbnew

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = "Hosyond 3.5 Inches TFT LCD Touch Screen Shield Display Module"
LIB = "MSP3520"

# ---- Board -----------------------------------------------------------------
BOARD_W, BOARD_H, BOARD_T = 56.34, 98.00, 1.60
# KiCad's STEP export (no stackup defined, so default copper/mask/silk) makes the board body
# KICAD_BODY_LOSS thinner than the board thickness and seats every 3D model KICAD_MODEL_GAP out
# from the body face (measured from an exported STL). Compensate so the exported body is
# BOARD_T and models touch it: real stack heights then come out exact in the STEP.
KICAD_BODY_LOSS, KICAD_MODEL_GAP = 0.09, 0.085
ORIGIN = (100.0, 100.0)  # KiCad position of the board's top-left corner (front view)

# ---- Mounting holes: 49.50 x 92.00 hole pitch, centred; non-plated (checked on the part)
HOLE_DRILL = 3.20
HOLE_SILK_RING = 4.70  # drawing's 4-Ø4.70 is a silkscreen ring on the real board, not copper
HOLE_X = ((BOARD_W - 49.50) / 2, (BOARD_W + 49.50) / 2)  # 3.42, 52.92
HOLE_Y = ((BOARD_H - 92.00) / 2, (BOARD_H + 92.00) / 2)  # 3.00, 95.00

# ---- 14-pin male header, on the back, pins pointing away from the display ---
HEADER_PIN1 = (11.66, BOARD_H - 2.00)  # pin 1 (VCC) is on the left in the front view
HEADER_PINS, HEADER_PITCH = 14, 2.54
HEADER_BODY_T = 2.54     # plastic spacer height on the PCB back
HEADER_BELOW = 8.40      # PCB back surface to pin tip (calipers; drawing says 8.38)
HEADER_TAIL = 1.19       # pin stub above the PCB front (drawing: 11.17 pin - 8.38 - 1.60)
HEADER_PIN_W = 0.64
HEADER_PIN_NAMES = ("VCC", "GND", "CS", "RESET", "DC/RS", "SDI(MOSI)", "SCK", "LED", "SDO(MISO)",
                    "T_CLK", "T_CS", "T_DIN", "T_DO", "T_IRQ")  # pin 1..14, silkscreen beside each pin
HEADER_LABEL_SIZE, HEADER_LABEL_GAP = 1.0, 0.6  # text height; gap from header body edge

# ---- Display stack on the front (PCB surface up): tape 0.5 + LCD 2.5 + RTP 1.2 = 5.8
LCD_BL = dict(x=0.42, y=6.54, w=55.50, h=84.96)    # LCD backlight/frame outline
LCD_T = 0.50 + 2.50                                  # back tape + LCD without tape
RTP_OD = dict(x=0.67, y=6.64, w=55.00, h=84.36)    # resistive touch panel outline
RTP_T = 1.20
LCD_AA = dict(x=3.69, y=9.95, w=48.96, h=73.44)    # active (pixel) area
RTP_VA = dict(x=2.89, y=9.05, w=50.56, h=77.84)    # touch panel viewing area (Fab only)

# ---- SD card socket on the back (measured off the drawing's back view, not dimensioned
# except 32.15). Card opening faces the board's left edge in the front view.
SD_BODY = dict(x=1.55, y=19.82, w=19.11, h=26.98)
SD_TAB = dict(x=1.55, y=17.46, w=8.94, h=2.36)     # push-push latch bump on the top side
SD_T = 3.00                                          # "3.00 Max (SMD)" back-side height
# The socket is desoldered for the thermostat: it hangs over the board's JP5 terminal block.
# False leaves it off the board and puts SD_REMOVED_NOTE on the back silk over its outline.
SD_SOCKET_FITTED = False
SD_REMOVED_NOTE = "SD CARD\nSOCKET\nMUST BE\nREMOVED"
SD_REMOVED_NOTE_MAX_SIZE, SD_REMOVED_NOTE_MARGIN = 3.0, 1.0   # text shrinks to fit the outline less margin

# ---- Back silkscreen label, running along the long edge nearest pin 14 (T_IRQ), centred on
# the board length; 4.06 mm in from that edge as on the drawing's back view.
BACK_LABEL = '3.5" TFT SPI 480X320 V1.0'
BACK_LABEL_POS = (BOARD_W - 4.06, BOARD_H / 2)
BACK_LABEL_SIZE, BACK_LABEL_STROKE = 2.0, 0.25


# =============================================================================
# Minimal STEP (AP214) writer for coloured axis-aligned boxes
# =============================================================================
def write_step(path, boxes):
    """boxes: list of (name, (x0, y0, z0), (x1, y1, z1), (r, g, b))."""
    lines, n = [], [0]

    def add(s):
        n[0] += 1
        lines.append(f"#{n[0]}={s};")
        return f"#{n[0]}"

    def pt(p):
        return add("CARTESIAN_POINT('',(%.4f,%.4f,%.4f))" % p)

    def d(v):
        return add("DIRECTION('',(%.1f,%.1f,%.1f))" % v)

    ctx_items = []
    appctx = add("APPLICATION_CONTEXT('core data for automotive mechanical design processes')")
    add(f"APPLICATION_PROTOCOL_DEFINITION('international standard','automotive_design',2000,{appctx})")
    pctx = add(f"PRODUCT_CONTEXT('',{appctx},'mechanical')")
    name = os.path.splitext(os.path.basename(path))[0]
    prod = add(f"PRODUCT('{name}','{name}','',({pctx}))")
    pdf = add(f"PRODUCT_DEFINITION_FORMATION('','',{prod})")
    pdc = add(f"PRODUCT_DEFINITION_CONTEXT('part definition',{appctx},'design')")
    pd = add(f"PRODUCT_DEFINITION('design','',{pdf},{pdc})")
    pds = add(f"PRODUCT_DEFINITION_SHAPE('','',{pd})")
    lu = add("(LENGTH_UNIT() NAMED_UNIT(*) SI_UNIT(.MILLI.,.METRE.))")
    au = add("(NAMED_UNIT(*) PLANE_ANGLE_UNIT() SI_UNIT($,.RADIAN.))")
    su = add("(NAMED_UNIT(*) SI_UNIT($,.STERADIAN.) SOLID_ANGLE_UNIT())")
    unc = add(f"UNCERTAINTY_MEASURE_WITH_UNIT(LENGTH_MEASURE(1.E-07),{lu},'distance_accuracy_value','confusion accuracy')")
    ctx = add(f"(GEOMETRIC_REPRESENTATION_CONTEXT(3) GLOBAL_UNCERTAINTY_ASSIGNED_CONTEXT(({unc})) "
              f"GLOBAL_UNIT_ASSIGNED_CONTEXT(({lu},{au},{su})) REPRESENTATION_CONTEXT('Context #1','3D Context with UNIT and UNCERTAINTY'))")
    origin = add(f"AXIS2_PLACEMENT_3D('',{pt((0, 0, 0))},{d((0, 0, 1))},{d((1, 0, 0))})")
    ctx_items.append(origin)

    styled = []
    for bname, lo, hi, rgb in boxes:
        V = {}
        for i in (0, 1):
            for j in (0, 1):
                for k in (0, 1):
                    c = (hi[0] if i else lo[0], hi[1] if j else lo[1], hi[2] if k else lo[2])
                    V[(i, j, k)] = (c, add(f"VERTEX_POINT('',{pt(c)})"))
        E = {}

        def edge(a, b):
            if (b, a) in E:
                return E[(b, a)], ".F."
            if (a, b) not in E:
                pa, pb = V[a][0], V[b][0]
                vec = tuple(pb[t] - pa[t] for t in range(3))
                ln = max(abs(x) for x in vec)
                dirn = tuple(x / ln for x in vec)
                line = add(f"LINE('',{pt(pa)},{add(f'VECTOR({chr(39)}{chr(39)},{d(dirn)},{ln:.4f})')})")
                E[(a, b)] = add(f"EDGE_CURVE('',{V[a][1]},{V[b][1]},{line},.T.)")
            return E[(a, b)], ".T."

        faces = []
        for axis in range(3):
            for side in (0, 1):
                # four corners of this face, ordered around the face
                o = [t for t in range(3) if t != axis]
                corners = []
                for u, v in ((0, 0), (1, 0), (1, 1), (0, 1)):
                    key = [0, 0, 0]
                    key[axis], key[o[0]], key[o[1]] = side, u, v
                    corners.append(tuple(key))
                normal = [0.0, 0.0, 0.0]
                normal[axis] = 1.0 if side else -1.0
                # (o0 x o1) points along +axis for cyclic order; reverse loop for the other cases
                cyclic = (o[0] - axis) % 3 == 1
                if (normal[axis] > 0) != cyclic:
                    corners.reverse()
                oes = []
                for t in range(4):
                    e, sense = edge(corners[t], corners[(t + 1) % 4])
                    oes.append(add(f"ORIENTED_EDGE('',*,*,{e},{sense})"))
                loop = add(f"EDGE_LOOP('',({','.join(oes)}))")
                bound = add(f"FACE_OUTER_BOUND('',{loop},.T.)")
                ref = [0.0, 0.0, 0.0]
                ref[o[0]] = 1.0
                plane = add(f"PLANE('',{add(f'AXIS2_PLACEMENT_3D({chr(39)}{chr(39)},{pt(V[corners[0]][0])},{d(tuple(normal))},{d(tuple(ref))})')})")
                faces.append(add(f"ADVANCED_FACE('',({bound}),{plane},.T.)"))
        shell = add(f"CLOSED_SHELL('',({','.join(faces)}))")
        solid = add(f"MANIFOLD_SOLID_BREP('{bname}',{shell})")
        ctx_items.append(solid)
        col = add("COLOUR_RGB('',%.3f,%.3f,%.3f)" % rgb)
        # Part 21 allows no inline entity instances: each style entity gets its own #id.
        fac = add(f"FILL_AREA_STYLE_COLOUR('',{col})")
        fill = add(f"FILL_AREA_STYLE('',({fac}))")
        ssfa = add(f"SURFACE_STYLE_FILL_AREA({fill})")
        sss = add(f"SURFACE_SIDE_STYLE('',({ssfa}))")
        ssu = add(f"SURFACE_STYLE_USAGE(.BOTH.,{sss})")
        psa = add(f"PRESENTATION_STYLE_ASSIGNMENT(({ssu}))")
        styled.append(add(f"STYLED_ITEM('color',({psa}),{solid})"))

    rep = add(f"ADVANCED_BREP_SHAPE_REPRESENTATION('{name}',({','.join(ctx_items)}),{ctx})")
    add(f"SHAPE_DEFINITION_REPRESENTATION({pds},{rep})")
    add(f"MECHANICAL_DESIGN_GEOMETRIC_PRESENTATION_REPRESENTATION('',({','.join(styled)}),{ctx})")
    with open(path, "w") as f:
        f.write("ISO-10303-21;\nHEADER;\nFILE_DESCRIPTION(('MSP3520 mechanical model'),'2;1');\n")
        f.write(f"FILE_NAME('{os.path.basename(path)}','2026-12-02T00:00:00',(''),(''),'make_board.py','','');\n")
        f.write("FILE_SCHEMA(('AUTOMOTIVE_DESIGN { 1 0 10303 214 1 1 1 1 }'));\nENDSEC;\nDATA;\n")
        f.write("\n".join(lines))
        f.write("\nENDSEC;\nEND-ISO-10303-21;\n")


def centred(r):
    return (r["x"] + r["w"] / 2, r["y"] + r["h"] / 2)


def frame_strips(outer, inner):
    """The four rects (left, right, top, bottom) that fill outer minus inner."""
    ox1, oy1 = outer["x"] + outer["w"], outer["y"] + outer["h"]
    ix1, iy1 = inner["x"] + inner["w"], inner["y"] + inner["h"]
    return [
        dict(x=outer["x"], y=outer["y"], w=inner["x"] - outer["x"], h=outer["h"]),
        dict(x=ix1, y=outer["y"], w=ox1 - ix1, h=outer["h"]),
        dict(x=inner["x"], y=outer["y"], w=inner["w"], h=inner["y"] - outer["y"]),
        dict(x=inner["x"], y=iy1, w=inner["w"], h=oy1 - iy1),
    ]


def box_about(anchor, r, z0, z1, mirror_x=False):
    """Box for rect r (front-view coords) in a model frame centred on anchor (front-view coords).
    KiCad model axes: +x right, +y up (front-view y is down). mirror_x for back-side parts,
    whose footprints are authored un-flipped and then flipped left/right onto the back."""
    cx, cy = centred(r)
    mx = (cx - anchor[0]) * (-1 if mirror_x else 1)
    my = -(cy - anchor[1])
    return ((mx - r["w"] / 2, my - r["h"] / 2, z0), (mx + r["w"] / 2, my + r["h"] / 2, z1))


# =============================================================================
# Footprints
# =============================================================================
def fp_rect(r, anchor, layer, width=0.1, mirror_x=False):
    cx, cy = centred(r)
    ox = (cx - anchor[0]) * (-1 if mirror_x else 1)
    oy = cy - anchor[1]
    return (f'\t(fp_rect (start {ox - r["w"]/2:.4f} {oy - r["h"]/2:.4f}) (end {ox + r["w"]/2:.4f} {oy + r["h"]/2:.4f})'
            f' (stroke (width {width}) (type solid)) (fill no) (layer "{layer}"))\n')


def fp_text(kind, txt, y, layer, hide=False):
    h = " hide" if hide else ""
    return (f'\t(fp_text {kind} "{txt}" (at 0 {y}) (layer "{layer}"){h}\n'
            f'\t\t(effects (font (size 1 1) (thickness 0.15))))\n')


def write_fp(name, descr, body, model):
    path = os.path.join(HERE, f"{LIB}.pretty", f"{name}.kicad_mod")
    with open(path, "w") as f:
        f.write(f'(footprint "{name}" (version 20240108) (generator "make_board.py") (layer "F.Cu")\n')
        f.write(f'\t(descr "{descr}")\n\t(attr exclude_from_pos_files exclude_from_bom)\n')
        f.write(body)
        if model:
            f.write(f'\t(model "${{KIPRJMOD}}/3dmodels/{model}"\n\t\t(offset (xyz 0 0 {-KICAD_MODEL_GAP})) (scale (xyz 1 1 1)) (rotate (xyz 0 0 0)))\n')
        f.write(")\n")


def main():
    os.makedirs(os.path.join(HERE, "3dmodels"), exist_ok=True)
    os.makedirs(os.path.join(HERE, f"{LIB}.pretty"), exist_ok=True)

    # --- LCD (front): footprint origin = centre of LCD backlight outline
    lcd_anchor = centred(LCD_BL)
    # Touch-panel layer = a frame of four strips around a dark active-area block, all
    # RTP_T thick, so the active area shows in CAD without overlapping solids.
    write_step(os.path.join(HERE, "3dmodels", "MSP3520_LCD.step"), [
        ("LCD", *box_about(lcd_anchor, LCD_BL, 0.0, LCD_T), (0.75, 0.75, 0.78)),
        *[("Touch panel", *box_about(lcd_anchor, r, LCD_T, LCD_T + RTP_T), (0.55, 0.62, 0.70))
          for r in frame_strips(RTP_OD, LCD_AA)],
        ("Active area", *box_about(lcd_anchor, LCD_AA, LCD_T, LCD_T + RTP_T), (0.05, 0.05, 0.08)),
    ])
    body = fp_text("reference", "REF**", -LCD_BL["h"] / 2 - 1.5, "F.SilkS", hide=True)
    body += fp_text("value", "MSP3520_LCD", 0, "F.Fab")
    for r, layer in ((LCD_BL, "F.Fab"), (RTP_OD, "F.Fab"), (RTP_VA, "F.Fab"), (LCD_AA, "F.Fab"), (LCD_BL, "F.CrtYd")):
        body += fp_rect(r, lcd_anchor, layer, 0.05 if layer == "F.CrtYd" else 0.1)
    write_fp("MSP3520_LCD", "3.5in ILI9488 LCD + resistive touch stack, 4.2 mm above PCB top, 5.8 incl. PCB (lcdwiki MSP3520_Size.pdf)",
             body, "MSP3520_LCD.step")

    # --- SD socket (authored on top, flipped to the back): origin = centre of socket body
    sd_anchor = centred(SD_BODY)
    write_step(os.path.join(HERE, "3dmodels", "MSP3520_SD_Socket.step"), [
        ("SD socket", *box_about(sd_anchor, SD_BODY, 0.0, SD_T, mirror_x=True), (0.80, 0.80, 0.82)),
        ("SD latch", *box_about(sd_anchor, SD_TAB, 0.0, SD_T, mirror_x=True), (0.80, 0.80, 0.82)),
    ])
    body = fp_text("reference", "REF**", -SD_BODY["h"] / 2 - 4, "F.SilkS", hide=True)
    body += fp_text("value", "SD_Socket_FullSize", 0, "F.Fab")
    for r in (SD_BODY, SD_TAB):
        body += fp_rect(r, sd_anchor, "F.Fab", mirror_x=True)
    write_fp("MSP3520_SD_Socket", "Full-size SD socket outline as drawn on MSP3520 back view, 3.0 mm tall", body,
             "MSP3520_SD_Socket.step")

    # --- 14-pin male header (authored on top like KiCad's PinHeader: pin 1 at origin, row
    # along +y; flipped to the back). Model z=0 is the PCB surface it sits on.
    pitch, half = HEADER_PITCH, HEADER_PIN_W / 2
    row_end = (HEADER_PINS - 1) * pitch
    hdr_boxes = [("Header body", (-pitch / 2, -row_end - pitch / 2, 0.0), (pitch / 2, pitch / 2, HEADER_BODY_T),
                  (0.95, 0.85, 0.15))]
    for i in range(HEADER_PINS):
        y = -i * pitch  # model +y is footprint -y
        hdr_boxes.append((f"Pin {i + 1}", (-half, y - half, -(BOARD_T + HEADER_TAIL)), (half, y + half, HEADER_BELOW),
                          (0.86, 0.74, 0.50)))
    write_step(os.path.join(HERE, "3dmodels", "MSP3520_Header_1x14.step"), hdr_boxes)
    body = fp_text("reference", "REF**", -2.5, "F.SilkS", hide=True)
    body += fp_text("value", "MSP3520_Header_1x14", row_end + 2.5, "F.Fab")
    body += (f'\t(fp_rect (start {-pitch/2} {-pitch/2}) (end {pitch/2} {row_end + pitch/2})'
             f' (stroke (width 0.1) (type solid)) (fill no) (layer "F.Fab"))\n')
    # Pin names start just past the body edge and run away from the row (toward the board
    # interior once placed: footprint -x; angle 180 + left-justified so, once flipped to
    # the back, they read bottom-to-top from the pin like the real board), one per pin.
    # (unlocked yes) = KiCad's "keep upright" off; with it on, KiCad re-flips the reading direction.
    label_x = -(pitch / 2 + HEADER_LABEL_GAP)
    for i, pin_name in enumerate(HEADER_PIN_NAMES):
        body += (f'\t(fp_text user "{pin_name}" (at {label_x} {i * pitch:.2f} 180) (unlocked yes) (layer "F.SilkS")\n'
                 f'\t\t(effects (font (size {HEADER_LABEL_SIZE} {HEADER_LABEL_SIZE}) (thickness 0.15)) (justify left)))\n')
    for i in range(HEADER_PINS):
        shape = "rect" if i == 0 else "oval"
        body += (f'\t(pad "{i + 1}" thru_hole {shape} (at 0 {i * pitch:.2f}) (size 1.7 1.7) (drill 1.0)'
                 f' (layers "*.Cu" "*.Mask"))\n')
    write_fp("MSP3520_Header_1x14", f"1x14 2.54 mm male header, {HEADER_BELOW} mm below PCB back to pin tip",
             body, "MSP3520_Header_1x14.step")

    # --- Mounting hole (non-plated)
    body = fp_text("reference", "REF**", -3.5, "F.SilkS", hide=True)
    body += fp_text("value", "MountingHole_3.2mm_NPTH", 3.5, "F.Fab")
    body += (f'\t(pad "" np_thru_hole circle (at 0 0) (size {HOLE_DRILL} {HOLE_DRILL}) (drill {HOLE_DRILL})'
             f' (layers "*.Cu" "*.Mask"))\n')
    body += (f'\t(fp_circle (center 0 0) (end {HOLE_SILK_RING / 2} 0)'
             f' (stroke (width 0.15) (type solid)) (fill no) (layer "F.SilkS"))\n')
    write_fp("MountingHole_3.2mm_NPTH", "MSP3520 corner hole, 3.2 mm non-plated, 4.7 mm silk ring", body, None)

    with open(os.path.join(HERE, "fp-lib-table"), "w") as f:
        f.write(f'(fp_lib_table\n\t(version 7)\n\t(lib (name "{LIB}")(type "KiCad")(uri "${{KIPRJMOD}}/{LIB}.pretty")(options "")(descr "MSP3520 mechanical parts"))\n)\n')

    # --- Board
    board_path = os.path.join(HERE, f"{PROJECT}.kicad_pcb")
    if os.path.exists(os.path.join(HERE, f"~{PROJECT}.kicad_pcb.lck")):
        raise SystemExit("PCB editor has the board open (lock file present): close it before regenerating")
    # Rebuilt from scratch every run (BOARD.Remove() segfaults in pcbnew 10 Python).
    board = pcbnew.NewBoard(board_path)
    mm = pcbnew.FromMM

    def P(x, y):
        return pcbnew.VECTOR2I(mm(ORIGIN[0] + x), mm(ORIGIN[1] + y))

    board.GetDesignSettings().SetBoardThickness(mm(BOARD_T + KICAD_BODY_LOSS))
    rect = pcbnew.PCB_SHAPE(board)
    rect.SetShape(pcbnew.SHAPE_T_RECT)
    rect.SetStart(P(0, 0))
    rect.SetEnd(P(BOARD_W, BOARD_H))
    rect.SetLayer(pcbnew.Edge_Cuts)
    rect.SetWidth(mm(0.1))
    board.Add(rect)

    label = pcbnew.PCB_TEXT(board)
    label.SetText(BACK_LABEL)
    label.SetLayer(pcbnew.B_SilkS)
    label.SetMirrored(True)
    label.SetHorizJustify(pcbnew.GR_TEXT_H_ALIGN_CENTER)
    label.SetVertJustify(pcbnew.GR_TEXT_V_ALIGN_CENTER)
    label.SetTextSize(pcbnew.VECTOR2I(mm(BACK_LABEL_SIZE), mm(BACK_LABEL_SIZE)))
    label.SetTextThickness(mm(BACK_LABEL_STROKE))
    label.SetTextAngleDegrees(90)  # reads top-to-bottom seen from the back, like the real board
    label.SetPosition(P(*BACK_LABEL_POS))
    board.Add(label)

    libdir =os.path.join(HERE, f"{LIB}.pretty")

    def place(lib, name, ref, pos, back=False):
        fp = pcbnew.FootprintLoad(lib, name)
        nickname = os.path.splitext(os.path.basename(lib))[0]  # fp-lib-table name = .pretty folder name
        fp.SetFPID(pcbnew.LIB_ID(nickname, name))
        fp.SetReference(ref)
        fp.SetPosition(pos)
        board.Add(fp)
        if back:
            fp.Flip(pos, pcbnew.FLIP_DIRECTION_LEFT_RIGHT)
        return fp

    n = 1
    for hx in HOLE_X:
        for hy in HOLE_Y:
            place(libdir, "MountingHole_3.2mm_NPTH", f"H{n}", P(hx, hy))
            n += 1
    place(libdir, "MSP3520_LCD", "LCD1", P(*lcd_anchor))
    if SD_SOCKET_FITTED:
        place(libdir, "MSP3520_SD_Socket", "J2", P(*sd_anchor), back=True)
    else:
        note = pcbnew.PCB_TEXT(board)
        note.SetText(SD_REMOVED_NOTE)
        note.SetLayer(pcbnew.B_SilkS)
        note.SetMirrored(True)
        note.SetHorizJustify(pcbnew.GR_TEXT_H_ALIGN_CENTER)
        note.SetVertJustify(pcbnew.GR_TEXT_V_ALIGN_CENTER)
        note.SetPosition(P(*sd_anchor))
        board.Add(note)
        fit_w, fit_h = SD_BODY["w"] - 2 * SD_REMOVED_NOTE_MARGIN, SD_BODY["h"] - 2 * SD_REMOVED_NOTE_MARGIN
        size = SD_REMOVED_NOTE_MAX_SIZE
        while True:  # largest size whose block fits the socket outline
            note.SetTextSize(pcbnew.VECTOR2I(mm(size), mm(size)))
            note.SetTextThickness(mm(size * 0.15))
            bb = note.GetBoundingBox()
            if pcbnew.ToMM(bb.GetWidth()) <= fit_w and pcbnew.ToMM(bb.GetHeight()) <= fit_h:
                break
            size -= 0.1
        print(f"SD note: size {size:.1f} mm, block {pcbnew.ToMM(bb.GetWidth()):.1f} x {pcbnew.ToMM(bb.GetHeight()):.1f} mm")

    hdr = place(libdir, "MSP3520_Header_1x14", "J1", P(*HEADER_PIN1), back=True)
    # Row must run along +x from pin 1; which angle does that depends on the back-side flip.
    for angle in (90, 270):
        hdr.SetOrientationDegrees(angle)
        pads = {p.GetNumber(): p.GetPosition() for p in hdr.Pads()}
        if pads["14"].x > pads["1"].x and abs(pads["14"].y - pads["1"].y) < 10:
            break
    else:
        raise RuntimeError("no orientation puts the header row along +x")
    hdr.Move(P(*HEADER_PIN1) - pads["1"])

    # Front-view bottom-left board corner; STEP export uses it (--grid-origin / --drill-origin)
    board.GetDesignSettings().SetGridOrigin(P(0, BOARD_H))
    board.GetDesignSettings().SetAuxOrigin(P(0, BOARD_H))
    pcbnew.SaveBoard(board_path, board)
    print("wrote", board_path)


if __name__ == "__main__":
    main()
