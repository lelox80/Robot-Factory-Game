"""Two interlocked fire shutters within Dispatch Control. Dimensions in metres."""
zone('07 Transfer/Fire lock')
dp_trim='/Game/Kits/Entry/M_Trim'
dp_buff='/Game/Kits/Entry/M_Paper'
dp_hazard='/Game/Kits/Entry/M_Cable'
dp_steel='M_Steel'
# The upper landing is a smoke lobby. The far shutter cannot release until the
# stair shutter latches. Keep both tracks on the Dispatch side of the connector.
box((143.51,3,7.7),(.16,4.04,3.4),dp_steel,True,key='Interlock')
for x,w in ((138,2.94),(143.51,4.04)):
    for side in (-1,1):
        y=3+side*(w*.5+.09)
        box((x,y,7.7),(.47,.18,3.4),dp_trim)
        for dx in (-.216,.216):
            box((x+dx,y,7.71),(.048,.15,3.34),dp_steel,False)
        for z in (6.28,6.53,6.78,8.88,9.13):
            box((x,y,z),(.51,.19,.085),dp_hazard,False)
    box((x,3,9.46),(.56,w+.43,.10),dp_trim,False)
    box((x,3,9.42),(.26,w,.07),tube,False)
# This housing wraps the right jamb. A runner sees its edge lamp on the stairs,
# but can only push the button after getting past the shutter.
box((138.23,4.68,7.34),(.38,.47,.86),dp_trim,False)
box((138.45,4.68,7.34),(.068,.43,.81),dp_hazard,False)
box((138.49,4.68,7.31),(.033,.348,.40),dp_steel,False)
for i in (-1,1):
    for j in (-1,1):
        mesh('/Engine/BasicShapes/Cylinder',(138.496,4.68+i*.179,7.34+j*.35),scale=(.025,.025,.02),material=dp_trim,pitch=90)
for x,d,h,m in ((138.53,.29,.068,dp_trim),(138.575,.245,.031,dp_buff)):
    mesh('/Engine/BasicShapes/Cylinder',(x,4.68,7.31),scale=(d,d,h),material=m,pitch=90)
mesh('/Engine/BasicShapes/Cylinder',(138.618,4.68,7.31),scale=(.204,.204,.085),key='FireSwitch',material='/Game/Factory/M_Stop',pitch=90)
box((138.22,4.46,7.68),(.48,.07,.095),tube,False)
box((138.5,4.68,7.598),(.022,.35,.112),dp_trim,False)
sign('CLOSE',(138.518,4.68,7.598),0,.072,white)
box((138.198,4.72,8.53),(.09,.09,1.58),dp_trim,False)
box((138.267,4.68,8.16),(.055,.91,.46),dp_steel,False)
sign('FIRE DOOR',(138.305,4.68,8.16),0,.115,white)
point((139.07,4.2,7.94),amber,1.94,3.65)
# Face the approaching player with a fixed instruction on the shutter housing.
box((143.145,3,9.095),(.21,3.88,.443),dp_trim,False)
sign('CLOSE FIRE DOOR FIRST',(143.026,3,9.095),180,.176,white)
mark('FireStand',(139.39,3.69,6),140)
