// Weak fallbacks for module builders that are not compiled in (or not written yet), so the film always links.
#include "modules.h"
#define WEAK __attribute__((weak))
WEAK void buildStationExterior(Scene&, const Xf&) {}
WEAK void buildSpine(Scene&, const Xf&) {}
WEAK void buildRing(Scene&, const Xf&) {}
WEAK void buildMirror(Scene&, const Xf&) {}
WEAK void buildDockPort(Scene&, const Xf&) {}
WEAK void poseDock(Scene&, float) {}
WEAK void setDockLamps(Scene&, const CockpitRig&, int) {}
WEAK void buildTugExterior(Scene&, const Xf&) {}
WEAK CockpitRig buildCockpit(Scene&, const Xf&) { return {}; }
WEAK void drawCrt(Scene&, const CockpitRig&, const DockingState&) {}
WEAK void buildCorridor(Scene&, const Xf&) {}
WEAK void buildFloaters(Scene&, const Xf&) {}
WEAK AvionicsRig buildAvionics(Scene&, const Xf&) { return {}; }
WEAK void poseRecorder(Scene&, const AvionicsRig&, float, float) {}
WEAK HatchRig buildHatch(Scene&, const Xf&) { return {}; }
WEAK void poseHatch(Scene&, const HatchRig&, float, float) {}
WEAK void buildGreenhouse(Scene&, const Xf&) {}
WEAK void buildCupola(Scene&, const Xf&) {}
WEAK void buildDroplets(Scene&, const Xf&, int, uint32_t) {}
WEAK RobotRig buildRobot(Scene&) { return {}; }
WEAK void poseRobot(Scene&, RobotRig&, const RobotPose&) {}
WEAK int armMesh(Scene& sc, const ArmSpec&) { return sc.mesh("arm_stub"); }
WEAK TabletRig buildTablet(Scene&, const Xf&) { return {}; }
WEAK void poseTablet(Scene&, const TabletRig&, const Xf&, const TabletState&) {}
