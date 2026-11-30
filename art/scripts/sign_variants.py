"""T-130: colourway table for the T-120 sign kit (shared by SM_SignVariants.py and T130_previews.py).

Slot names on the SM_Sign_* / SM_Kiosk meshes are unchanged (M_Sign_Red, ...). A colourway re-colours the warm slots only;
every other slot (Cream, Khaki, Olive, Teal, Dirt, ...) and the pizza billboards keep their colours.
Variant material name = "M_Sign_" + colourway + "_" + role   e.g. M_Sign_Teal_Red replaces M_Sign_Red.
"""
COLOURWAYS = {
    # bright teal #00D1D1 fields, dark teal #007A80 frames, pale-teal ink
    "Teal": {"Red": "#00D1D1", "RedDark": "#007A80", "Orange": "#00A5AA", "OrangeDark": "#007A80",
             "Yellow": "#B8F5F0", "YellowDark": "#6FD6D2", "Body": "#00A5AA", "BodyDark": "#007A80"},
    # dark teal #007A80 fields
    "DarkTeal": {"Red": "#007A80", "RedDark": "#004A4F", "Orange": "#00969B", "OrangeDark": "#005F64",
                 "Yellow": "#9FE3DF", "YellowDark": "#5BB8B5", "Body": "#007A80", "BodyDark": "#004A4F"},
    # deep purple #3B1F6B fields, lavender ink
    "Purple": {"Red": "#3B1F6B", "RedDark": "#24114A", "Orange": "#6B45B5", "OrangeDark": "#4A2C86",
               "Yellow": "#D2C2F7", "YellowDark": "#A890DD", "Body": "#3B1F6B", "BodyDark": "#24114A"},
}


def variant_name(colourway, role):
    return "M_Sign_%s_%s" % (colourway, role)
