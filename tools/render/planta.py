"""Plan of Castrolandín digitised from the PNOA orthophoto (most recent flight served by the
IGN WMS on 2026-12-14; CC BY 4.0) of the consolidated excavation, checked against
Parcero-Oubiña et al. 2009 (Complutum 20(1): 83-108), fig. 25.

All coordinates are pixels of the orthophoto croa.jpg (1260 px = 155.5 m, 0.123 m/px);
geo.ortho_px_to_local turns them into local metres. Diameters are outer diameters in metres.
"""

# Edge of the croa (top of the earthen parapet), clockwise from the north. Traced from the
# orthophoto and the 1 m contours of MDT05; the stone wall on top is a reconstruction.
RING = [(560, 350), (650, 335), (760, 340), (840, 375), (895, 440), (925, 540), (940, 650),
        (950, 760), (950, 870), (925, 965), (875, 1035), (800, 1070), (720, 1065), (660, 1020),
        (615, 940), (575, 850), (545, 760), (515, 680), (485, 600), (470, 510), (490, 420)]

# Gate: position unknown. Placed where the modern path enters the croa, which is also the
# modern cut through the defences, so it is not evidence of a gate (reconstruction).
GATE = (690, 1045)

# "Small ditch to the east" (Ayán coord. 2002: 51): run of the ring it follows (indices of RING).
DITCH_FROM, DITCH_TO = 4, 9

# West run of the ring where the parapet "disappears, taking advantage of the steep slope"
# (Ayán coord. 2002: 51): no earthen bank is added there (indices of RING).
NO_PARAPET_FROM, NO_PARAPET_TO = 15, 20

# Round and oval houses: (px, py, diameter_x_m, diameter_y_m, rotation_deg, certainty).
ROUND_HOUSES = [
    # North group
    (539, 543, 5.2, 5.2, 0, "visible"),
    (695, 483, 4.2, 4.2, 0, "visible"),
    (728, 514, 4.9, 4.9, 0, "visible"),
    (573, 588, 4.2, 4.2, 0, "visible"),
    (598, 520, 4.0, 4.0, 0, "partial"),
    (608, 562, 4.4, 4.4, 0, "partial"),
    (650, 585, 4.0, 4.0, 0, "partial"),
    # South group (the zoomed area of fig. 25 seems to fall on it; reconstruction)
    (640, 797, 6.6, 6.6, 0, "visible"),   # house with the large vestibule (identification: reconstruction)
    (740, 747, 5.4, 4.5, -8, "visible"),  # oval house; may be the earlier-phase oval building (2009: 100)
    (803, 797, 3.7, 3.7, 0, "visible"),   # small round building
]

# Vestibule (atrium) wall around the north side of the big south house: ellipse arc.
# Angles in the local frame (0 = east, 90 = north): the north half of the ellipse, down to
# where it meets the outer face of the house wall.
ATRIUM = {"centre": (643, 768), "rx_m": 4.5, "ry_m": 2.7, "from_deg": -45, "to_deg": 225}
# Houses whose door opens into a vestibule instead of the default south-east (index, angle).
DOORS = {7: 90.0}

# Rectangular building of the last phase (Parcero-Oubiña et al. 2009: 97, 100, "sector 2"); its
# identification with this outline rests on where the zoomed area of fig. 25 seems to fall.
RECT_BUILDING = [(703, 778), (742, 790), (718, 862), (682, 848)]

# Small rectangular room north of the big north house.
RECT_ROOM = [(535, 500), (568, 502), (566, 524), (533, 522)]

# Two long parallel walls west of the north group cross the edge of the croa (x ~ 485 px). They
# may be an access passage, an excavation trench through the defences or museum work: not
# rendered until it is known which.
UNCERTAIN_WALLS = [
    [(400, 583), (450, 579), (500, 576)],
    [(400, 612), (450, 615), (502, 618)],
]

# Low walls (compound and passage walls) as polylines.
LOW_WALLS = [
    [(668, 796), (690, 796)],
    [(676, 864), (720, 878)],
]
