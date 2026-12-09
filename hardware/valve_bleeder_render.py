# -*- coding: utf-8 -*-
"""
Renders hardware/valve-bleeder-mount.FCStd (made by valve_bleeder_mount.py) from four sides, with the GUI.
Invocation:  /Applications/FreeCAD.app/Contents/MacOS/FreeCAD hardware/valve_bleeder_render.py
             (opens a window, writes the images, quits)
Produces hardware/valve-bleeder-mount-{iso,back,front,side}.png and saves the FCStd with the colours
"""
import os
import FreeCAD as App
import FreeCADGui as Gui
from pivy import coin  # noqa: F401, loads the SWIG wrapper for getCameraNode

here = os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else os.path.join(os.getcwd(), 'hardware')
doc = App.openDocument(os.path.join(here, 'valve-bleeder-mount.FCStd'))
COL = dict(Profile=((0.72, 0.74, 0.76), 70), Clamp=((0.54, 0.56, 0.59), 0), Axle=((0.36, 0.38, 0.41), 0), Base=((0.24, 0.49, 0.85), 0),
           Servo=((0.13, 0.13, 0.13), 0), Horn=((0.94, 0.94, 0.94), 0), Slide=((0.88, 0.54, 0.17), 0), Screws=((0.8, 0.8, 0.82), 0), Bearing=((0.6, 0.63, 0.65), 0),
           Ring=((0.26, 0.63, 0.35), 0), Magnet=((0.82, 0.24, 0.24), 0), Swivel=((0.26, 0.63, 0.35), 0), Spoke=((0.45, 0.45, 0.45), 0),
           Cap=((0.56, 0.36, 0.77), 0), Spokeclamp=((0.72, 0.55, 0.90), 0), Hall=((0.95, 0.76, 0.19), 0))
for o in doc.Objects:
    if o.Name in COL:
        o.ViewObject.Visibility = True
        o.ViewObject.ShapeColor, o.ViewObject.Transparency = COL[o.Name]
Gui.updateGui()
doc.save()                  # the colours go into the FCStd: opened later it shows the parts coloured
v = Gui.activeDocument().activeView()
v.setAnimationEnabled(False)


def look(d, up=(0, 1, 0)):   # view direction d, y up
    d = App.Vector(*d); d.normalize(); up = App.Vector(*up)
    zc = d * -1; xc = up.cross(zc); xc.normalize(); yc = zc.cross(xc)
    q = App.Rotation(App.Matrix(xc.x, yc.x, zc.x, 0, xc.y, yc.y, zc.y, 0, xc.z, yc.z, zc.z, 0, 0, 0, 0, 1)).Q
    v.getCameraNode().orientation.setValue(q[0], q[1], q[2], q[3])


for name, d in (('iso', (-0.9, -0.45, -1.0)), ('back', (0.9, -0.3, 1.0)), ('front', (0, 0, -1)), ('side', (-1, 0, 0))):
    look(d); v.fitAll(); Gui.updateGui()
    v.saveImage(os.path.join(here, 'valve-bleeder-mount-%s.png' % name), 1600, 1200, 'White')
App.closeDocument(doc.Name)
Gui.getMainWindow().close()
