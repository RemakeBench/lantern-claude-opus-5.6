// Material palette. Every id below is registered by Scene(). Assets may add variants: `Mat m = sc.mats[M_X]; m.wear=..; int id = sc.mat(m);`
#pragma once
enum MatId : int {
    // --- structure & exterior
    M_NONE = 0,
    M_WHITE_EXT,        // weathered white paint over aluminium, sun-bleached, streaked (stencil/panel hull)
    M_WHITE_EXT_OLD,    // same, yellower, more chips
    M_GREY_EXT,         // mid grey exterior paint
    M_DARK_EXT,         // near-black exterior coating
    M_ORANGE_EXT,       // safety orange exterior paint
    M_HAZARD_EXT,       // yellow/black diagonal stripes, scuffed (object xy)
    M_ALU,              // bare machined aluminium
    M_ALU_DARK,         // hard-anodised dark grey aluminium
    M_ALU_BRUSHED,      // brushed (uv.x direction)
    M_STEEL,            // polished stainless: shafts, bolts, handles
    M_STEEL_DARK,       // blackened steel: fasteners, springs
    M_TITANIUM,         // struts, nodes
    M_BRASS, M_COPPER, M_GOLD_CONTACT,
    M_ANOD_BLUE, M_ANOD_RED, M_ANOD_ORANGE,
    M_MLI_GOLD, M_MLI_SILVER,      // crinkled foil blankets
    M_SOLAR_CELL, M_RADIATOR,      // radiator: glossy white tubes panel
    M_MIRROR_SILVER, M_MIRROR_GOLD, M_MIRROR_BACK,
    // --- interior paint
    M_CREAM_INT,        // aged off-white interior panel paint
    M_WHITE_INT,        // cleaner white interior paint
    M_GREY_INT, M_DARK_INT,        // equipment greys (dark = charcoal crinkle finish)
    M_SAGE_INT,         // grey-green panel paint
    M_YELLOW_RAIL,      // handrail yellow, worn through where hands go
    M_ORANGE_BOX,       // flight-recorder orange, chipped
    M_RED_PAINT, M_BLUE_PAINT, M_HAZARD_INT,
    // --- polymers
    M_PLASTIC_BLACK, M_PLASTIC_GREY, M_PLASTIC_WHITE, M_PLASTIC_YELLOW, M_PLASTIC_RED, M_PLASTIC_GREEN,
    M_RUBBER_BLACK, M_RUBBER_GREY, M_GASKET,
    M_CABLE_BLACK, M_CABLE_GREY, M_CABLE_WHITE, M_CABLE_RED, M_CABLE_BLUE, M_CABLE_YELLOW, M_CABLE_ORANGE,
    M_RIBBON,           // grey ribbon cable
    M_PCB,              // green circuit board
    // --- cloth
    M_SUIT,             // off-white pressure-suit cloth
    M_SUIT_ORANGE,      // orange band
    M_SUIT_GREY,        // darker reinforcement cloth
    M_QUILT_WHITE,      // quilted insulation blanket (uv)
    M_STRAP_GREY, M_STRAP_BLUE, M_STRAP_ORANGE, M_VELCRO,
    M_PAPER, M_TAPE_GREY, M_TAPE_YELLOW,
    M_GLOVE_PAD,        // silicone/rubber palm and fingertip pads, grey-blue
    // --- transparent
    M_GLASS,            // clean thin window sheet
    M_GLASS_DIRTY,      // thin window sheet with dust film and fingerprints
    M_GLASS_LENS,       // small lens / cover, slight tint
    M_WATER,            // droplets (closed mesh)
    // --- light emitting (radiance is scaled by Inst::emit)
    M_LED_GREEN, M_LED_AMBER, M_LED_RED, M_LED_WHITE, M_LED_BLUE, M_LED_OFF,
    M_LAMP_WARM, M_LAMP_COLD, M_LAMP_RED, M_LAMP_GROW, M_LAMP_AMBER,
    // --- print/stencil (use for text and markings; geometry floats just above its surface)
    M_INK_BLACK, M_INK_WHITE, M_INK_RED, M_INK_YELLOW, M_INK_ORANGE, M_INK_GREY, M_INK_BLUE,
    // --- living things
    M_LEAF_LETTUCE, M_LEAF_RED, M_LEAF_BASIL, M_LEAF_DARK, M_LEAF_VINE, M_LEAF_STRAW, M_LEAF_HERB, M_LEAF_DRY,
    M_STEM_GREEN, M_STEM_WOODY, M_FRUIT_RED, M_FRUIT_ORANGE, M_FRUIT_GREEN, M_FRUIT_PURPLE, M_PETAL_WHITE, M_PETAL_YELLOW,
    M_ROCKWOOL, M_SOIL, M_ROOT,
    // --- robot
    M_BOT_WHITE, M_BOT_YELLOW,
    M_CHROME,           // reflector bowls
    M_COUNT
};
