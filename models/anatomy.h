// A body to build on, in metres: y up, z forward, q = +1 is the left side.
#pragma once
#include "sculpt.h"
struct Build { bool plain = false, neckless = false; float wide = 1, waist = 1, hips = 1, arms = 1, legs = 1, bust = 0, belly = 0, muscle = 1; };
inline bool real(Sculpt& s, bool neck) { // the real body, once per part; true when there is one
    if (!BODY) return false; for (const Prim& p : s.ps) if (p.kind == Prim::Body) return true; s.at(Z_TORSO); s.body(BODY, neck ? 15 : 7); return true; }
inline void torso(Sculpt& s, const Build& b) {
    if (real(s, !b.neckless)) { s.at(Z_TORSO); if (b.bust > 0) { s.egg({0,1.292f,.074f}, {.122f,.078f,.074f}, .06f); s.egg({0,1.210f,.060f}, {.100f,.080f,.058f}, .06f); }; s.egg({0,.900f,.020f}, {.085f,.075f,.085f}, .05f); if (b.belly > 0) s.egg({0,1.06f,.045f}, {.115f*b.waist,.105f,.075f + b.belly}, .05f); return; }
    float w = b.wide, a = b.waist, m = b.muscle; s.at(Z_TORSO);
    s.egg({0,.955f,-.004f}, {.140f*b.hips,.092f,.098f}, .04f); s.egg({0,1.09f,.002f}, {.124f*a,.155f,.092f + b.belly*.5f}, .05f); if (b.belly > 0) s.egg({0,1.06f,.045f}, {.115f*a,.105f,.075f + b.belly}, .05f);
    s.egg({0,1.285f,-.006f}, {.152f*w,.180f,.112f}, .05f); if (!b.neckless) s.cone({0,1.44f,-.014f}, {0,1.58f,.004f}, .062f, .056f, .035f); else s.cone({0,1.43f,-.014f}, {0,1.47f,-.010f}, .062f, .056f, .035f);
    for (int q = -1; q <= 1; q += 2) { float x = float(q);
        s.egg({.062f*x*b.hips,.915f,-.052f}, {.074f*b.hips,.080f,.066f}, .035f); s.egg({.122f*x*w,1.25f,-.040f}, {.050f*w,.125f,.062f}, .035f); s.egg({.100f*x*a,1.06f,.016f}, {.042f*a,.085f,.068f}, .035f);
        s.cone({.030f*x,1.505f,-.030f}, {.142f*x*w,1.440f,-.016f}, .036f, .030f, .035f); s.cone({.022f*x,1.438f,.046f}, {.152f*x*w,1.440f,.010f}, .022f, .024f, .022f); if (b.plain) continue;
        if (b.bust > 0 && b.neckless) s.egg({.040f*x,1.318f,.062f + b.bust*.3f}, {.088f,.082f,.046f + b.bust}, .05f); else if (b.bust > 0) s.egg({.062f*x,1.318f,.072f + b.bust*.3f}, {.066f,.066f,.044f + b.bust}, .04f); else s.egg({.070f*x*w,1.342f,.074f}, {.080f*w,.056f,.040f + .006f*m}, .018f, {0,.22f*x,0});
        if (m > .9f && b.bust <= 0) for (int i = 0; i < 3; i++) s.egg({.033f*x,1.215f - i*.064f,.086f - i*.006f}, {.031f,.031f,.019f}, .014f); }
}
inline void arm(Sculpt& s, int q, const Build& b) {
    if (real(s, false)) { s.at(Z_ARM, q); return; }
    float x = .185f * q, o = float(q), g = b.arms, m = b.muscle; s.at(Z_ARM, q); s.cone({x,1.392f,0}, {x,1.14f,0}, .045f*g, .037f*g, .03f); s.egg({x - .002f*o,1.364f,0}, {.049f*g,.076f,.057f*g}, .035f);
    s.egg({x,1.283f,.020f}, {.037f*g,.082f,.036f*g + .005f*m}, .018f); s.egg({x,1.298f,-.022f}, {.038f*g,.092f,.034f*g + .005f*m}, .018f); s.egg({x,1.140f,-.008f}, {.036f*g,.036f,.040f*g}, .02f);
    s.cone({x,1.13f,0}, {x,.895f,0}, .038f*g, .025f*g, .02f); s.egg({x + .009f*o,1.072f,.012f}, {.035f*g,.082f,.036f*g}, .02f); s.egg({x - .009f*o,1.066f,-.006f}, {.032f*g,.080f,.034f*g}, .02f); s.egg({x,.905f,.002f}, {.022f*g,.040f,.029f*g}, .015f);
}
inline void leg(Sculpt& s, int q, const Build& b) {
    if (real(s, false)) { s.at(Z_LEG, q); return; }
    float h = .095f * q, o = float(q), g = b.legs, m = b.muscle; s.at(Z_LEG, q); s.cone({h,.90f,0}, {h,.52f,.006f}, .080f*g, .052f*g, .04f); s.egg({h + .010f*o,.735f,.028f}, {.056f*g,.150f,.046f*g + .006f*m}, .025f); s.egg({h,.72f,-.030f}, {.054f*g,.145f,.042f*g + .006f*m}, .025f);
    s.egg({h - .022f*o,.590f,.028f}, {.028f*g,.058f,.028f*g}, .018f); s.egg({h - .028f*o,.83f,-.002f}, {.046f*g,.090f,.056f*g}, .03f); s.egg({h,.505f,.012f}, {.044f*g,.052f,.046f*g}, .02f); s.egg({h,.512f,.046f}, {.026f*g,.032f,.016f}, .014f);
    s.cone({h,.49f,.004f}, {h,.10f,-.006f}, .046f*g, .031f*g, .025f); s.egg({h - .010f*o,.362f,-.028f}, {.036f*g,.095f,.036f*g + .005f*m}, .02f); s.egg({h + .014f*o,.374f,-.024f}, {.032f*g,.085f,.033f*g}, .02f);
}
inline void hand(Sculpt& s, int q, float g, float curl = 1) { // relaxed, palm to the thigh, thumb forward
    if (BODY) { s.at(Z_ARM, q); s.body(BODY, 0, .0022f); s.block({.185f*q,.775f,.006f}, {.11f,.145f,.064f}, .002f, .004f).keep(); s.block({.100f*q,.76f,-.092f}, {.048f,.060f,.039f}, .001f, .002f).cut(); return; } // the hand alone, not the thigh behind it
    float x = .185f * q, o = float(q); s.at(Z_ARM, q); s.cone({x,.905f,0}, {x,.870f,.002f}, .027f*g, .026f*g, .012f); s.block({x,.838f,.003f}, {.0155f*g,.043f,.039f*g}, .014f, .014f); s.egg({x - .004f*o,.850f,.026f}, {.016f*g,.032f,.018f*g}, .012f);
    static const float z[4] = {.031f,.0105f,-.010f,-.0295f}, L[4] = {.072f,.080f,.074f,.058f}; for (int i = 0; i < 4; i++) { float t = L[i], c = curl * (1 + .12f * i); V3 a{x,.800f,z[i]*g}, b{x - .008f*o*c,.800f - t*.46f,z[i]*g*1.02f}, d{x - .026f*o*c,.800f - t*(.96f - .12f*c),z[i]*g}; s.cone(a, b, .0108f*g, .0098f*g, .006f); s.cone(b, d, .0098f*g, .0082f*g, .003f); }
    s.cone({x - .004f*o,.866f,.032f}, {x - .010f*o,.822f,.055f}, .0135f*g, .0115f*g, .010f); s.cone({x - .010f*o,.822f,.055f}, {x - .016f*o,.788f,.056f}, .0115f*g, .0092f*g, .004f);
}
inline void foot(Sculpt& s, int q, float g) { // a boot's upper, no sole
    float h = .095f * q, o = float(q); s.at(Z_LEG, q); s.cone({h,.20f,-.008f}, {h,.085f,-.006f}, .043f*g, .038f*g, .03f); s.egg({h,.055f,-.018f}, {.038f*g,.050f,.046f}, .03f); s.egg({h + .002f*o,.055f,.055f}, {.041f*g,.040f,.085f}, .03f); s.egg({h + .004f*o,.040f,.130f}, {.044f*g,.032f,.055f}, .025f); s.block({h + .002f*o,-.02f,.05f}, {.2f,.038f,.3f}, .002f, .004f).cut();
}
inline void sole(Sculpt& s, int q, float g) { float h = .095f * q, o = float(q); s.at(Z_LEG, q); s.egg({h,.012f,-.018f}, {.043f*g,.030f,.054f}, .03f); s.egg({h + .002f*o,.012f,.060f}, {.044f*g,.030f,.090f}, .03f); s.egg({h + .004f*o,.012f,.130f}, {.048f*g,.030f,.062f}, .03f); s.block({h,.013f,.05f}, {.2f,.013f,.3f}, .004f, .004f).keep(); for (int i = 0; i < 9; i++) if (i != 3) s.block({h,.0f,-.055f + i * .028f}, {.1f,.006f,.005f}, .002f, .002f).cut(); }

