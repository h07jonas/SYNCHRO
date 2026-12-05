"""
SYNCHRO_Zentrale: Gehaeuse v2 (Schnapphaken, ohne Schrauben)
Unterteil, Deckel, Tastenkappen. LEDs ueber Lichtrohre im Deckel, Antenne ueber Wandausschnitt.

Koordinaten: X = KiCad-x, Y = -KiCad-y (Draufsicht wie in KiCad), z = 0 an der Gehaeuse-Unterseite.
Alle Positionen aus SYNCHRO_Zentrale.kicad_pcb (Stand Dezember 2026). Masse in mm.
"""
import os, sys
import cadquery as cq
from cadquery import Workplane as W

# ------------------------------------------------------------ Parameter
BX0, BX1 = 90.17, 174.625          # Platinenkante links / rechts (KiCad x)
BY0, BY1 = 31.75, 121.92           # Platinenkante oben / unten (KiCad y)
PCB_T = 1.6

CLR, WALL, FLOOR = 0.5, 2.2, 2.0
STANDOFF = 4.0                     # Platinenunterseite ueber Boden (Platz fuer THT-Beine)
PCB_BOT = FLOOR + STANDOFF         # 6.0
PCB_TOP = PCB_BOT + PCB_T          # 7.6
Z_TOP = 20.0                       # Oberkante Wand = Unterkante Deckel (hoechstes Bauteil USB-B ca. 18.5)
LID_T = 2.4
LID_TOP = Z_TOP + LID_T
R_OUT, R_IN = 3.0, 1.0

# Deckellippe + Schnapparme (wie im Booster-Gehaeuse)
LIP_H, LIP_W, LIP_GAP = 2.0, 1.2, 0.3
SNAP_L, SNAP_T, HK = 11.0, 1.2, 1.0
# (Wand, Mittelpunkt entlang der Wand in KiCad-x bzw. KiCad-y, Breite)
SNAPS = [("T", 95.0, 12.0), ("T", 150.0, 12.0), ("B", 105.0, 12.0), ("B", 145.0, 12.0),
         ("L", 40.0, 8.0), ("L", 105.0, 12.0), ("R", 62.0, 12.0), ("R", 100.0, 12.0)]

# Platinenhalter: Saeulen mit Zentrierstift, Deckel-Dome mit Sackloch
MH = [(170.18, 36.195), (96.52, 103.505), (170.18, 117.475)]
REST = [(92.7, 34.0), (103.0, 120.6), (148.0, 119.4), (172.4, 72.0), (144.0, 108.0), (140.0, 66.0)]
PILLAR_D, REST_D = 7.0, 6.0
PIN_D, PIN_TOP = 2.8, PCB_TOP + 1.8          # Stift steckt im 3.2-mm-Loch der Platine
BOSS_D, BOSS_BORE, BOSS_BORE_DEPTH, BOSS_GAP = 6.4, 3.4, 2.4, 0.1

# Bauteile
SW_H = 4.3                         # Oberkante Taster ueber Platine  (ANNAHME, nachmessen)
LED_H = 8.7                        # Oberkante LED ueber Platine     (ANNAHME, nachmessen)
SW = {"SW1 EN": (112.32, 58.765), "SW2 BOOT": (122.48, 58.71),
      "SW3": (97.5, 113.665), "SW5": (109.51, 113.74), "SW4": (121.575, 113.74), "SW6": (133.64, 113.665)}
LED = {"D2": (104.14, 104.458), "D3": (111.76, 104.458), "D4": (119.38, 104.458),
       "D5": (127.0, 104.458), "D6 3V3": (96.525, 86.995), "D7 5V": (96.52, 94.615)}
XH_X = [167.64, 154.94]
XH_Y = {167.64: [49.59, 64.77, 80.03, 95.31], 154.94: [49.59, 64.79, 80.07, 95.27]}

# Anschluesse
USB_Y, USB_Z, USB_W, USB_H = 56.21, PCB_TOP + 5.45, 14.8, 12.6
BARREL_Y, BARREL_Z, BARREL_D = 73.66, PCB_TOP + 6.35, 11.0
XH_CUT_L, XH_CUT_W = 13.8, 7.6
# ESP32-Antenne: Ausschnitt in der oberen Wand (Modul ragt 5.9 mm ueber die Platinenkante)
ANT_X0, ANT_X1 = 116.94 - 10.0, 116.94 + 10.0
ANT_Z0 = PCB_TOP - 1.0

# LED-Lichtrohre (haengen am Deckel, LED steckt von unten hinein)
TUBE_OD, TUBE_ID, TUBE_OVERLAP, LED_WIN = 7.2, 5.6, 3.0, 5.0
# Tastenkappen
CAP_HOLE_D = 8.0
CAP_D, CAP_FL_D, CAP_FL_T, CAP_STICK = 7.6, 9.6, 1.0, 1.8
STEM_D, STEM_GAP = 4.0, 0.2
VENT_W, VENT_L = 2.2, 16.0
LABEL_SIZE, LABEL_DEPTH = 2.4, 0.4


# ------------------------------------------------------------ Helfer (KiCad-ky -> CAD-y = -ky)
def rbox(x0, x1, y0, y1, z0, z1, r):
    w = W().box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))
    return w.edges("|Z").fillet(r) if r > 0 else w


def box(x0, x1, ky0, ky1, z0, z1):
    return W().box(x1 - x0, ky1 - ky0, z1 - z0, centered=False).translate((x0, -ky1, z0))


def cyl(x, ky, d, z0, z1):
    return W().circle(d / 2).extrude(z1 - z0).translate((x, -ky, z0))


# Hohlraum und Aussenmasse (CAD-Koordinaten)
CX0 = 83.2                         # links: knapp vor USB-B-/Hohlstecker-Front
CX1 = BX1 + CLR
CY0, CY1 = -(BY1 + CLR), -(BY0 - CLR)
OX0, OX1, OY0, OY1 = CX0 - WALL, CX1 + WALL, CY0 - WALL, CY1 + WALL


def window_poly(u0, u1, z0, zv):
    uc, hw = (u0 + u1) / 2, (u1 - u0) / 2
    return [(u0, z0), (u1, z0), (u1, zv), (uc + 1.5, zv + hw - 1.5), (uc - 1.5, zv + hw - 1.5), (u0, zv)]


# ------------------------------------------------------------ Schnapphaken-Geometrie
ZB = Z_TOP - SNAP_L
HOOK = [(-0.2, ZB), (0, ZB), (HK, ZB + 1.4), (0, ZB + 2.4), (-0.2, ZB + 2.4)]
POCKET = [(0.0, ZB - 0.5), (1.3, ZB - 0.5), (1.3, ZB + 1.7), (0.0, ZB + 3.0)]


def canon_prism(pts, width):
    return W("YZ").polyline(pts).close().extrude(width / 2, both=True)


def place(shape, wall, pos):
    """Kanonisch: Tangente = X, nach aussen = +Y, Lippen-Aussenflaeche bei y = 0.
    Wand T/B/L/R = oben/unten/links/rechts in der KiCad-Draufsicht."""
    rot = {"T": 0, "L": 90, "B": 180, "R": 270}[wall]
    shape = shape.rotate((0, 0, 0), (0, 0, 1), rot)
    if wall == "T": return shape.translate((pos, CY1 - LIP_GAP, 0))
    if wall == "B": return shape.translate((pos, CY0 + LIP_GAP, 0))
    if wall == "R": return shape.translate((CX1 - LIP_GAP, -pos, 0))
    return shape.translate((CX0 + LIP_GAP, -pos, 0))


# ------------------------------------------------------------ Unterteil
def make_shell():
    body = rbox(OX0, OX1, OY0, OY1, 0, Z_TOP, R_OUT).cut(rbox(CX0, CX1, CY0, CY1, FLOOR, Z_TOP + 1, R_IN))
    for (x, y) in MH:
        body = body.union(cyl(x, y, PILLAR_D, FLOOR - 0.1, PCB_BOT))
        body = body.union(cyl(x, y, PIN_D, PCB_BOT - 0.01, PIN_TOP).faces(">Z").edges().chamfer(0.5))
    for (x, y) in REST:
        body = body.union(cyl(x, y, REST_D, FLOOR - 0.1, PCB_BOT))
    # USB-B (Front nach links) und Hohlstecker
    usb = (W("YZ").rect(USB_W, USB_H).extrude(WALL + 3.0).edges("|X").fillet(1.5)
           .translate((CX0 - WALL - 0.5, -USB_Y, USB_Z)))
    bar = W("YZ").circle(BARREL_D / 2).extrude(WALL + 3.0).translate((CX0 - WALL - 0.5, -BARREL_Y, BARREL_Z))
    body = body.cut(usb).cut(bar)
    # Antennenausschnitt in der oberen Wand
    body = body.cut(box(ANT_X0, ANT_X1, BY0 - CLR - WALL - 1, BY0 - CLR + 0.5, ANT_Z0, Z_TOP + 1))
    # Taschen fuer die Schnapphaken
    for (wall, pos, w) in SNAPS:
        body = body.cut(place(canon_prism(POCKET, w + 0.6), wall, pos))
    return body


# ------------------------------------------------------------ Deckel
def label(shape, txt, x, ky, rot=0):
    t = (W("XY").workplane(offset=LID_TOP - LABEL_DEPTH)
         .text(txt, LABEL_SIZE, LABEL_DEPTH + 0.1, combine=False, halign="center", valign="center")
         .rotate((0, 0, 0), (0, 0, 1), rot).translate((x, -ky, 0)))
    return shape.cut(t)


def make_lid():
    lid = rbox(OX0, OX1, OY0, OY1, Z_TOP, LID_TOP, R_OUT)
    lip_o = rbox(CX0 + LIP_GAP, CX1 - LIP_GAP, CY0 + LIP_GAP, CY1 - LIP_GAP, Z_TOP - LIP_H, Z_TOP + 0.01, R_IN - LIP_GAP)
    lip_i = rbox(CX0 + LIP_GAP + LIP_W, CX1 - LIP_GAP - LIP_W, CY0 + LIP_GAP + LIP_W, CY1 - LIP_GAP - LIP_W,
                 Z_TOP - LIP_H - 1, Z_TOP + 1, 0.3)
    lid = lid.union(lip_o.cut(lip_i))
    # Lippe ueber der USB-B-Buchse ausgespart (Buchse ist 10.9 mm hoch)
    lid = lid.cut(box(OX0 - 1, CX0 + LIP_GAP + LIP_W + 0.1, USB_Y - 8.0, USB_Y + 8.0, Z_TOP - LIP_H - 1, Z_TOP))
    for (wall, pos, w) in SNAPS:
        arm = W().box(w, SNAP_T, SNAP_L + 0.01, centered=(True, False, False)).translate((0, -SNAP_T, ZB))
        lid = lid.union(place(arm.union(canon_prism(HOOK, w)), wall, pos))
    # Dome druecken die Platine auf die Saeulen (Sackloch fuer den Zentrierstift)
    for (x, y) in MH:
        z0 = PCB_TOP + BOSS_GAP
        lid = lid.union(cyl(x, y, BOSS_D, z0, Z_TOP + 0.01))
        lid = lid.cut(cyl(x, y, BOSS_BORE, z0 - 0.1, z0 + BOSS_BORE_DEPTH))
    # LED-Lichtrohre: LED steckt von unten hinein, Fenster im Deckel
    z_tube0 = PCB_TOP + LED_H - TUBE_OVERLAP
    for (x, y) in LED.values():
        lid = lid.union(cyl(x, y, TUBE_OD, z_tube0, Z_TOP + 0.01))
    for (x, y) in LED.values():
        lid = lid.cut(cyl(x, y, TUBE_ID, z_tube0 - 1, Z_TOP - 0.5))
        lid = lid.cut(cyl(x, y, LED_WIN, Z_TOP - 0.6, LID_TOP + 1))
    # XH-Stecker, Tastenloecher, Lueftung
    for x in XH_X:
        for y in XH_Y[x]:
            lid = lid.cut(box(x - XH_CUT_W / 2, x + XH_CUT_W / 2, y - XH_CUT_L / 2, y + XH_CUT_L / 2, Z_TOP - 0.1, LID_TOP + 0.1))
    for (x, y) in SW.values():
        lid = lid.cut(cyl(x, y, CAP_HOLE_D, Z_TOP - 0.1, LID_TOP + 0.1))
    for i in range(6):
        xx = 105.2 + i * 3.4
        lid = lid.cut(box(xx - VENT_W / 2, xx + VENT_W / 2, 77.0 - VENT_L / 2, 77.0 + VENT_L / 2, Z_TOP - 0.1, LID_TOP + 0.1))
    # Beschriftung (Bauteilnamen wie im Schaltplan)
    try:
        for k, (x, y) in SW.items():
            if k.startswith(("SW1", "SW2")):
                lid = label(lid, k.split()[-1], x, y - 6.6)
            else:
                lid = label(lid, k, x, y + 6.6)
        for k, (x, y) in LED.items():
            if k in ("D6 3V3", "D7 5V"):
                lid = label(lid, k.split()[-1], x + 6.2, y)
            else:
                lid = label(lid, k, x, y - 5.2)
        for yy, nm in {49.59: "J2", 64.77: "J3", 80.03: "J4", 95.31: "J5"}.items():
            lid = label(lid, nm, 173.4, yy, rot=90)
        for yy, nm in {49.59: "J9", 64.79: "J8", 80.07: "J7", 95.27: "J6"}.items():
            lid = label(lid, nm, 148.9, yy, rot=90)
    except Exception as e:
        print("Beschriftung uebersprungen:", e)
    return lid


# ------------------------------------------------------------ Tastenkappe
def make_cap():
    z_stem0 = PCB_TOP + SW_H + STEM_GAP
    z_fl0 = Z_TOP - CAP_FL_T
    cap = cyl(0, 0, STEM_D, z_stem0, z_fl0 + 0.01)
    cap = cap.union(cyl(0, 0, CAP_FL_D, z_fl0, Z_TOP))
    cap = cap.union(cyl(0, 0, CAP_D, Z_TOP - 0.01, LID_TOP + CAP_STICK))
    return cap.faces(">Z").edges().chamfer(0.4)


def place_caps(cap):
    out = None
    for (x, y) in SW.values():
        c = cap.translate((x, -y, 0))
        out = c if out is None else out.union(c)
    return out


def caps_print(cap):
    f = cap.rotate((0, 0, 0), (1, 0, 0), 180)
    f = f.translate((0, 0, -f.val().BoundingBox().zmin))
    out = None
    for i in range(6):
        c = f.translate((i * 12.0, 0, 0))
        out = c if out is None else out.union(c)
    return out


def lid_print(lid):
    f = lid.rotate((0, 0, 0), (1, 0, 0), 180)
    return f.translate((0, 0, -f.val().BoundingBox().zmin))


if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "out"
    os.makedirs(out, exist_ok=True)
    shell, lid, cap = make_shell(), make_lid(), make_cap()
    for name, shp in (("Gehaeuse_Unterteil", shell), ("Gehaeuse_Deckel", lid_print(lid)), ("Tastenkappen_x6", caps_print(cap))):
        cq.exporters.export(shp, f"{out}/{name}.step")
        cq.exporters.export(shp, f"{out}/{name}.stl", tolerance=0.02, angularTolerance=0.1)
    print("ok Aussenmass %.1f x %.1f x %.1f" % (OX1 - OX0, OY1 - OY0, LID_TOP))
