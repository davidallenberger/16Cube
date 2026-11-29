// Original full-material hinge raster from commit 730a610, Planes.h.
// Frozen reference for brightness/footprint regression; independent of HEAD.
for (uint8_t u = 0; u <= max_l; u++) {
                    for (uint8_t v = 0; v <= arm_len; v++) {
                        int16_t cf = f_pos + dir_f * lroundf((float)v * sin_a), cp = pin_pos + dir_p * lroundf((float)v * cos_a);
                        uint8_t x, y, z;
                        if (f_axis == 0) x = constrain(cf, 0, max_f); else if (pin_axis == 0) x = constrain(cp, 0, max_p); else x = u;
                        if (f_axis == 1) y = constrain(cf, 0, max_f); else if (pin_axis == 1) y = constrain(cp, 0, max_p); else y = u;
                        if (f_axis == 2) z = constrain(cf, 0, max_f); else if (pin_axis == 2) z = constrain(cp, 0, max_p); else z = u;
                        setVoxel(x, y, z, tex.getColor(x, y, z));
                    }
                }
