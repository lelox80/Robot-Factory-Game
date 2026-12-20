"""Keyboard-driven test panel and top-down perception monitor for Workshop."""
import math
import unreal as ue
from pursuit import COVER, HALF_FOV, first_block

V = ue.Vector
P = ue.Vector2D
BG = ue.LinearColor(.012,.019,.032,1)
WHITE = ue.LinearColor(.95,.97,1,1)
MUTED = ue.LinearColor(.48,.59,.72,1)
CYAN = ue.LinearColor(.05,.87,1,1)
AMBER = ue.LinearColor(1,.51,.09,1)
RED = ue.LinearColor(1,.12,.1,1)
SELECTED = ue.LinearColor(.014,.075,.13,1)
WALL = ue.LinearColor(.14,.20,.27,1)

# Group, direct key, label, action. Each group is also a navigation stop.
ROWS = (
    ('Wahrnehmung','Eight','Geräuschradius','noise'),
    ('Wahrnehmung','Nine','Sichtfeld des Roboters','vision'),
    ('Spieler','Three','Spieltempo','fast'),
    ('Spieler','One','Zum Arbeitsplatz','desk'),
    ('Spieler','Two','Zu den Spinden','locker'),
    ('Spieler','Six','Zum Flur','hall'),
    ('Roboter','Four','Türsequenz neu starten','restart'),
    ('Roboter','Five','Jumpscare und Tod','lethal'),
    ('Grafik','Seven','Fisheye','fisheye'),
    ('Grafik','Zero','Lichtkegel und Volumetrik','lighting'),
)
DIGITS = ('Zero','One','Two','Three','Four','Five','Six','Seven','Eight','Nine')
KEYS = ('Up','Down','Left','Right','Enter','SpaceBar') + tuple(row[1] for row in ROWS)


class DebugPanel:
    def __init__(self, station, rows=ROWS):
        self.rows = rows
        self.groups = [i for i,row in enumerate(rows) if i == 0 or row[0] != rows[i-1][0]]
        self.station = station
        self.world = station.player.get_world()
        self.actor = station.menu
        self.selected = 0
        self.noise = False
        self.vision = False
        self.mode = None
        self.refresh = 0.
        self.target = None

    def navigate(self, pressed):
        self.refresh = 0.
        for i,(_,key,_,action) in enumerate(self.rows):
            if key in pressed:
                self.selected = i
                return action
        if 'Up' in pressed or 'Down' in pressed:
            self.selected = (self.selected + (1 if 'Down' in pressed else -1)) % len(self.rows)
        if 'Left' in pressed or 'Right' in pressed:
            group = max(i for i,start in enumerate(self.groups) if start <= self.selected)
            self.selected = self.groups[(group + (1 if 'Right' in pressed else -1)) % len(self.groups)]
        if pressed & {'Enter','SpaceBar'}:
            return self.rows[self.selected][3]
        return None

    def bind(self):
        self.font = ue.load_object(None,'/Engine/EngineFonts/Roboto.Roboto')
        self.target = ue.RenderingLibrary.create_render_target2d(self.world,720,720)
        base = ue.load_object(None,'/Game/Hall/M_DebugPanel.M_DebugPanel')
        self.material = self.actor.static_mesh_component.create_dynamic_material_instance(0,base)
        self.material.set_texture_parameter_value('Panel',self.target)

    def text(self,x,y,label,color=WHITE,scale=2):
        self.canvas.draw_text(self.font,label,P(x,y),P(scale,scale),color,centre_y=True)

    def line(self,a,b,color,width=3):
        self.canvas.draw_line(P(*a),P(*b),width,color)

    def menu(self):
        game = self.station
        values = {'noise':self.noise,'vision':self.vision,'lethal':game.lethal,
                  'lighting':game.accent_lighting}
        self.text(30,40,'Debug-Menü',WHITE,2.6)
        self.text(473,40,'F1   Schließen',MUTED)
        y = 52
        # Keep the selected row visible even when more categories are added.
        first = 0
        while 40*(self.selected-first+1)+42*(1+sum(first<g<=self.selected for g in self.groups)) > 575:
            first += 1
        for i in range(first,len(self.rows)):
            group,key,label,action = self.rows[i]
            heading = i == first or i in self.groups
            if y + (82 if heading else 40) > 627:
                break
            if heading:
                y += 42
                self.text(32,y,group.upper(),CYAN,1.65)
            y += 40
            if i == self.selected:
                self.line((20,y),(700,y),SELECTED,38)
            self.text(44,y,str(DIGITS.index(key)) if key in DIGITS else key,CYAN)
            self.text(104,y,label)
            if action in values:
                self.text(606,y,'AN' if values[action] else 'AUS',CYAN if values[action] else MUTED)
            elif action == 'fisheye':
                self.text(557,y,game.lens_mode,CYAN)
            elif action == 'fast':
                self.text(606,y,'2x' if game.fast else '1x',WHITE)
        self.line((24,645),(696,645),WALL,2)
        self.text(30,680,'↑ ↓  Auswahl     ← →  Bereich     Enter  Ausführen',MUTED,1.8)

    def radar(self,eye,forward,radius):
        game = self.station
        active = game.breach and game.breach.frame >= 216
        robot = game.breach.pursuit if active else None
        player = (eye.x,eye.y)
        distance = math.dist(player,robot.xy) if robot else 0
        extent = max(630,radius*1.07 if self.noise else 0,distance*1.12)
        scale = 275/extent

        def project(point):
            return 360+(point[0]-eye.x)*scale,360+(point[1]-eye.y)*scale

        for x,y,X,Y in COVER:
            left,top = project((x,y))
            right,bottom = project((X,Y))
            top,bottom = max(76,top),min(644,bottom)
            left,right = max(8,left),min(712,right)
            if top < bottom and left < right:
                # Canvas thick lines have square caps. Draw along the longer axis.
                w,h = right-left,bottom-top
                if w >= h:
                    self.line((left+h/2,top+h/2),(right-h/2+.1,top+h/2),WALL,h)
                else:
                    self.line((left+w/2,top+w/2),(left+w/2,bottom-w/2),WALL,w)

        if self.vision and robot:
            color = RED if robot.visible else AMBER
            origin = project(robot.xy)
            # Clip rays against the same walls and fixtures as the AI.
            for i in range(31):
                angle = robot.heading + HALF_FOV*(i/15-1)
                dx,dy = math.cos(angle),math.sin(angle)
                reach = min((710-origin[0] if dx>0 else origin[0]-10)/max(abs(dx),1e-6),
                            (644-origin[1] if dy>0 else origin[1]-76)/max(abs(dy),1e-6))
                end = robot.xy[0]+dx*reach/scale,robot.xy[1]+dy*reach/scale
                fraction = first_block(robot.xy,end,COVER)
                if fraction is not None:
                    reach *= fraction
                self.line(origin,(origin[0]+dx*reach,origin[1]+dy*reach),color,6 if i in (0,30) else 2)
        if self.noise and radius:
            r = radius*scale
            prev = (360+r,360)
            for i in range(1,81):
                angle = math.tau*i/80
                point = (360+r*math.cos(angle),360+r*math.sin(angle))
                self.line(prev,point,CYAN,5)
                prev = point
        if robot:
            x,y = project(robot.xy)
            self.line((x-10,y),(x+10,y),RED if robot.visible else AMBER,20)
        yaw = math.atan2(forward.y,forward.x)
        self.line((360,360),(360+34*math.cos(yaw),360+34*math.sin(yaw)),WHITE,7)
        self.line((350,360),(370,360),CYAN,20)
        if self.noise:
            self.text(24,38,f'Lärm  {radius/100:g} m',CYAN,3)
        if self.vision:
            self.text(366,38,f'Sicht  {math.degrees(2*HALF_FOV):.0f}°',AMBER,3)
        status = 'Roboter inaktiv'
        if robot:
            status = f'{distance/100:.1f} m   '
            if robot.visible and robot.heard:
                status += 'Sieht und hört dich'
            elif robot.visible:
                status += 'Sichtkontakt'
            elif robot.heard:
                status += 'Hört dich'
            elif robot.last is not None:
                status += 'Sucht dich'
            else:
                status += 'Patrouille'
        self.text(24,680,status,WHITE,2.7)

    def draw(self,dt,eye,forward,radius):
        mode = 'menu' if self.station.open else 'radar' if self.noise or self.vision else None
        if mode != self.mode:
            self.mode = mode
            self.refresh = 0.
            self.actor.set_actor_hidden_in_game(mode is None)
        if not mode:
            return
        self.refresh -= dt
        if self.refresh > 0:
            return
        self.refresh = .08
        if self.target is None:
            self.bind()
        width,height = self.station.player.get_viewport_size()
        if not width or not height:
            return
        # The template can constrain either FOV axis depending on the window.
        _,corner = self.station.player.deproject_screen_position_to_world(0,0)
        _,centre = self.station.player.deproject_screen_position_to_world(width/2,height/2)
        cosine = max(.01,min(1.,corner.x*centre.x+corner.y*centre.y+corner.z*centre.z))
        units = 19*math.tan(math.acos(cosine))/math.hypot(width,height)
        half_width,half_height = width*units,height*units
        size = min(half_width,half_height)
        side = size*(1.57 if mode == 'menu' else .66)
        pos = V(19,0,0) if mode == 'menu' else V(19,-half_width*.84+side/2,half_height*.84-side/2)
        self.actor.set_actor_relative_location(pos,False,True)
        self.actor.set_actor_scale3d(V(1,side/64,side/50))
        ue.RenderingLibrary.clear_render_target2d(self.world,self.target,BG)
        self.canvas,_,context = ue.RenderingLibrary.begin_draw_canvas_to_render_target(self.world,self.target)
        try:
            if mode == 'menu':
                self.menu()
            else:
                self.radar(eye,forward,radius)
        finally:
            ue.RenderingLibrary.end_draw_canvas_to_render_target(self.world,context)
            self.canvas = None
