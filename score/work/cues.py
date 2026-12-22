# The cue sheet: every clip of the score, film time in seconds. Takes: see ../SCORE.md
WET, SFX_DB, CEIL, TARGET, SCORE_LUFS = 0.5, 0., -1.6, -16., -16.
SCORE_IN_MIX = [(0,-2),(9,-3),(10,-4),(17,-4),(18.3,-2),(20,-1),(30,-3),(38,0),(43.5,-1),(45,-4),(52,-4),(60,-2.5),(62,-2),(64.4,0),(75,0)]   # dB, how far the score steps back under the sound design
# 1 Earth: the figure (D-A-D-A) far away over a slow organ chord
clip("ost0","G2", 8.0,18.0, 0.0, fi=2.5, fo=.12, level=[(0,-36),(3,-29),(7,-27),(10,-25)], rev=.45, lp=6000)
clip("pad0","B1", 16.5,28.6, 0.05, fi=2.5, fo=2.2, level=[(0,-30),(4,-26),(9,-26),(12,-34)], rev=.3)
clip("ped0","E1", 5.0,16.5, 0.0, fi=3.5, fo=2.0, level=[(0,-36),(5,-31),(11,-34)], rev=.1, lp=900)
# 2 docking: tick and tightening pulse, cut off by the contact at 18.35
clip("dock","D1", 5.6,20.0, 5.6+2.31, fi=1.5, fo=.3, auto=[(8,9),(12,7),(16,5),(18.3,4),(19,2),(22,0)], rev=.35)
# 3 corridor: a thin drone and three-note piano calls (the greenhouse theme, not yet warm)
clip("dron","A1", 4.0,16.4, 18.8, fi=2.5, fo=1.5, level=[(18.8,-36),(22,-33),(29,-34),(31,-38)], rev=.3, hp=150, lp=3500)
clip("call","C1", 8.98,16.95, 21.98, fi=.01, fo=.6, gain=-10, hp=180, lp=3000, rev=.9)
# 4 avionics: dark low chord on the cut, dies with the lamps
clip("dark","A1", 29.98,40.4, 29.98, fi=.06, fo=1.2, level=[(30,-25),(34,-27),(37,-33),(40,-52)], lp=1100, hp=38, rev=.3)
clip("bus","E1", 8.0,17.8, 30.0, fi=1.2, fo=1.0, level=[(30,-30),(35,-30),(37,-33),(39.8,-55)], lp=500, rev=.1)
# 5 hatch and greenhouse
clip("rise","C1", 17.03,22.3, 44.03-5.27, fi=1.0, fo=.01, gain=-2, hp=150, reverse=True, rev=.35)
clip("pno","C1", 1.0,21.5, 44.0, fi=.004, fo=1.2, auto=[(44,1),(48,-1),(56,-1),(59.9,-2.5),(61.9,-2.5),(62.1,-14),(63.5,-40)], rev=.25)
clip("pad1","B1", 47.62,51.55, 44.1, fi=.35, fo=.35, level=[(44,-28),(48,-26)], rev=.3)
clip("pad1","B1", 60.0,64.15, 48.0, fi=.35, fo=.35, level=[(48,-26),(52,-26)], rev=.3, hp=70)
clip("pad1","B1", 31.92,39.95, 52.0, fi=.2, fo=.25, level=[(52,-27),(56,-24),(60,-20.5)], rev=.3)
clip("pad1","B1", 47.6,49.65, 59.98, fi=.15, fo=.06, level=[(60,-23.5),(62,-19.5)], rev=.45)
# 6-7 the long ostinato crescendo, hushed for the choice, let go by the press
clip("ost1","G2", 0.0,28.0, 44.0, fi=.05, fo=.5, level=[(44,-60),(46,-44),(48,-33),(52,-28),(56,-24),(60,-20.5),(61.95,-18),(62.08,-37),(64.4,-37),(66,-29),(67.9,-20),(68.1,-20),(75,-20)], auto=[(44,0),(68,0),(69.5,-10),(72,-40)], rev=.4)
clip("hush","A1", 5.0,8.4, 61.7, fi=.5, fo=1.0, level=[(61.7,-38),(65,-38)], hp=300, rev=.4)
# 7-8 the press opens a D major swell that lands on G with the sunrise
clip("swel","A1t", 80.0,91.0, 80.0-18.03, fi=.3, fo=1.8, gain=0, auto=[(62,0),(64.4,3),(66,0),(67.95,-4.5),(68.02,-2),(69,-3),(73,-6)], hp=40, rev=.2)
clip("fin","F1", .2,3.32, 68.0, fi=.01, fo=.12, gain=1.5, rev=.2)
clip("fin","F1", 10.44,12.4, 70.84, fi=.10, fo=.25, gain=1, rev=.2)
clip("fin","F1", 15.4,20.0, 72.55, fi=.25, fo=.5, gain=1, rev=.2)
clip("ost2","G2", 16.0,21.0, 68.0, fi=.02, fo=.1, gain=-5, rev=.4)
