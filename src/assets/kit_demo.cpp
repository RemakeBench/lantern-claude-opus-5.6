#include "assets.h"
static void demo(Scene& sc) {
    int id = sc.mesh("kit"); Pen g = sc.pen(id, M_WHITE_INT); 
    Pen w = g.at(T(0, 0, 0) * Rx(90)); w.mt(M_CREAM_INT).at(0, 0, -.01f).plate(rrect(1.5f, .84f, .03f), .02f, .002f);
    auto at = [&](int i, int j) { return w.at(-.62f + i * .178f, .30f - j * .2f, 0); };
    boltHex(at(0, 0), .02f); screwSocket(at(0, 0).at(.05f, 0, 0), .02f); screwPan(at(0, 0).at(0, -.05f, 0), .02f); rivet(at(0, 0).at(.05f, -.05f, 0), .02f); quarterTurn(at(0, 0).at(-.05f, -.03f, 0), .016f);
    panel(at(1, 0).mt(M_SAGE_INT), .15f, .15f); ventGrille(at(2, 0), .15f, .15f, 9); ventSlots(at(3, 0).mt(M_GREY_INT), .15f, .15f, 7); meshGrille(at(4, 0), .13f, .13f, .013f); placard(at(5, 0), .16f, .09f, {"DOCK A", "CAPTURE LATCH 3", "TORQUE 14 N·m"}); placard(at(5, 0).at(0, -.075f, 0), .16f, .045f, {"CAUTION HOT"}, {M_PLASTIC_YELLOW}); gauge(at(6, 0), .055f, .3f, "kPa"); 
    handrail(at(1, 1).at(-.05f, 0, 0), .42f); handleU(at(3, 1), .12f, .045f, .006f); toggle(at(4, 1), .02f); toggleGuarded(at(4, 1).at(.06f, 0, 0), .016f); pushButton(at(5, 1), .03f, .03f, M_LAMP_AMBER, "A"); pushButton(at(5, 1).at(.06f, 0, 0), .04f, .025f, M_PLASTIC_GREY, "ARM", M_INK_WHITE); roundButton(at(5, 1).at(0, -.05f, 0), .014f, M_PLASTIC_RED); knob(at(6, 1), .025f); knobRing(at(6, 1), .025f, 11, -130, 130); led(at(7, 1), .006f, M_LED_GREEN); led(at(7, 1).at(.03f, 0, 0), .006f, M_LED_RED); keypad(at(7, 0), 3, 4, .022f);
    footRestraint(at(0, 2).at(.09f, 0, 0)); hinge(at(3, 2).at(-.03f, .04f, 0), .16f); drawLatch(at(3, 2).at(.09f, 0, 0), .09f); camLatch(at(3, 2).at(-.03f, -.04f, 0), .05f, 20); connector(at(5, 2), .018f); connector(at(5, 2).at(.08f, 0, 0), .018f, M_ALU, M_RUBBER_BLACK, false); valveWheel(at(6, 2).at(.05f, 0, .04f), .07f, 5); springCoil(at(7, 2).at(.04f, 0, 0), .014f, .002f, .06f, 7); carabiner(at(7, 2).at(-.02f, -.05f, .01f), .07f);
    loom(w, {{-.7f, -.32f, .03f}, {-.4f, -.30f, .03f}, {-.1f, -.33f, .035f}, {.2f, -.30f, .03f}}, 9, .005f, {M_CABLE_BLACK, M_CABLE_RED, M_CABLE_WHITE, M_CABLE_BLUE}); pipe(w, {{.26f, -.38f, .02f}, {.26f, -.30f, .02f}, {.55f, -.30f, .02f}, {.55f, -.38f, .02f}}, .008f, .03f, M_COPPER); hazardBar(w.at(.6f, -.24f, 0), .2f, .03f); tape(w.at(.65f, -.32f, 0), .12f, .04f); hoseCorrugated(w, {{-.7f, -.38f, .02f}, {-.3f, -.37f, .03f}, {.1f, -.39f, .02f}}, .012f); warnTriangle(at(7, 1).at(.0f, -.06f, 0), .05f); 
    sc.add(id, Xf{});
}
REGISTER_ASSET("kit/demo", demo)
static void mats(Scene& sc) {   // material test: one bevelled test piece per palette entry
    int ids[] = {M_WHITE_EXT, M_WHITE_EXT_OLD, M_DARK_EXT, M_ORANGE_EXT, M_HAZARD_EXT, M_ALU, M_ALU_DARK, M_ALU_BRUSHED, M_STEEL, M_TITANIUM, M_BRASS, M_COPPER, M_ANOD_BLUE, M_MLI_GOLD, M_MLI_SILVER, M_SOLAR_CELL, M_MIRROR_SILVER, M_MIRROR_GOLD, M_CREAM_INT, M_GREY_INT, M_DARK_INT, M_SAGE_INT, M_YELLOW_RAIL, M_ORANGE_BOX, M_PLASTIC_BLACK, M_RUBBER_BLACK, M_SUIT, M_SUIT_ORANGE, M_QUILT_WHITE, M_STRAP_GREY, M_PCB, M_BOT_YELLOW, M_LEAF_LETTUCE, M_FRUIT_RED, M_WATER, M_LAMP_WARM};
    int i = 0; for (int id : ids) { int m = sc.mesh("s"); Pen g = sc.pen(m, id); g.at(0, 0, .055f).box(.09f, .09f, .11f, .006f, 3); g.at(0, 0, .15f).sphere(.035f, 48); int x = i % 9, y = i / 9; sc.add(m, T((x - 4) * .14f, (y - 1.5f) * .17f, 0)); i++; }
    int f = sc.mesh("floor"); sc.pen(f, M_GREY_INT).at(0, 0, -.01f).box(1.5f, .9f, .02f, .004f); sc.add(f, Xf{});
}
REGISTER_ASSET("kit/materials", mats)
