SFML 2.6.1
world.csv uses local anchor coordinates relative to the upper left of each IntRect. Use sprite.setOrigin(anchorX,anchorY) after assigning the texture rectangle. Use texture.setSmooth(false). For terrain use scale 0.375 for a 48-unit cell and position by center. For complete towers and separate bases use the same scale (about 64/272). Attach the rotating top near the center of the upper platform. The crews belong to the complete versions only.
Terrain uses 12 columns, 128 px cells, 32 logical pixels at 4x.
grass0-3 meadow, 4-7 detailed, 8 light, 9 dark, 10-11 vegetation, 12-13 soil, 14-15 gravel.
roadA and roadB use the same adjacency mask N=1 E=2 S=4 W=8. Add connected sides. Zero is isolated.
water, dirt and rock use corner flags NW=1 NE=2 SE=4 SW=8. Share flags at common vertices. 0 is grass and 15 is solid material. Use grass between different materials. Do not mix corner masks and road masks along non-grass edges.
Cave and gate suffix is the direction toward the path. North faces away from the viewer. Draw units behind the north entrance when crossing the threshold.
