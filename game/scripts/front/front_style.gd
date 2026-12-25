extends RefCounted
## Pixel game's shared front-screen visual language. No storage or simulation.
const WHITE:=Color("#fff0d4")
const SOFT:=Color("#bdcec3")
const GOLD:=Color("#eec879")
const DARK:=Color("#122529")
const BORDER:=Color("#537165")
const HERO:=preload("res://art/guild_heroes.png")

static func box(fill:Color,border:Color=BORDER,thick:int=1,radius:int=10)->StyleBoxFlat:
	var s:=StyleBoxFlat.new()
	s.bg_color=fill
	s.border_color=border
	s.set_border_width_all(thick)
	s.set_corner_radius_all(radius)
	s.anti_aliasing=true
	return s

static func pane(parent:Control,area:Rect2,fill:Color=Color("#14282cf7"),border:Color=BORDER)->Panel:
	var p:=Panel.new()
	p.position=area.position
	p.size=area.size
	p.mouse_filter=Control.MOUSE_FILTER_IGNORE
	var s:=box(fill,border,1,13)
	s.shadow_color=Color(0,0,0,.37)
	s.shadow_size=8
	s.shadow_offset=Vector2(0,4)
	p.add_theme_stylebox_override("panel",s)
	parent.add_child(p)
	return p

static func label(parent:Control,area:Rect2,value:String,px:int=16,ink:Color=WHITE,align:int=HORIZONTAL_ALIGNMENT_LEFT)->Label:
	var t:=Label.new()
	t.position=area.position
	t.size=area.size
	t.text=value
	t.add_theme_font_size_override("font_size",px)
	t.add_theme_color_override("font_color",ink)
	t.horizontal_alignment=align as HorizontalAlignment
	t.vertical_alignment=VERTICAL_ALIGNMENT_CENTER
	t.mouse_filter=Control.MOUSE_FILTER_IGNORE
	parent.add_child(t)
	return t

static func image(parent:Control,area:Rect2,tex:Texture2D)->TextureRect:
	var t:=TextureRect.new()
	t.position=area.position
	t.size=area.size
	t.texture=tex
	t.texture_filter=CanvasItem.TEXTURE_FILTER_NEAREST
	t.expand_mode=TextureRect.EXPAND_IGNORE_SIZE
	t.stretch_mode=TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	t.mouse_filter=Control.MOUSE_FILTER_IGNORE
	parent.add_child(t)
	return t

static func portrait(parent:Control,area:Rect2,job:int)->TextureRect:
	var tex:=AtlasTexture.new()
	tex.atlas=HERO
	tex.region=Rect2(0,clampi(job,0,3)*48,40,48)
	return image(parent,area,tex)

static func button(parent:Control,area:Rect2,title:String,primary:bool,selected:bool=false)->Button:
	var b:=Button.new()
	b.position=area.position
	b.size=area.size
	b.text=title
	b.mouse_default_cursor_shape=Control.CURSOR_POINTING_HAND
	b.add_theme_font_size_override("font_size",19 if primary else 16)
	paint_button(b,primary,selected)
	parent.add_child(b)
	return b

static func paint_button(b:Button,primary:bool,selected:bool=false)->void:
	var normal:=Color("#dca957") if primary else Color("#1c393b")
	var hover:=Color("#f4ca7a") if primary else Color("#2d5450")
	var down:=Color("#ad7535") if primary else Color("#193333")
	var edge:=GOLD if selected or primary else BORDER
	var ink:=Color("#1c2b2c") if primary else WHITE
	for k in ["font_color","font_hover_color","font_pressed_color","font_focus_color"]:
		b.add_theme_color_override(k,ink)
	b.add_theme_color_override("font_disabled_color",Color("#78908b"))
	b.add_theme_stylebox_override("normal",box(normal,edge,2 if selected else 1,8))
	b.add_theme_stylebox_override("hover",box(hover,GOLD,2,8))
	b.add_theme_stylebox_override("pressed",box(down,GOLD,2,8))
	b.add_theme_stylebox_override("disabled",box(Color("#263a3a"),BORDER,1,8))
	var focus:=box(Color.TRANSPARENT,GOLD,2,8)
	focus.draw_center=false
	b.add_theme_stylebox_override("focus",focus)

static func line(parent:Control,at:Vector2,width:float)->ColorRect:
	var c:=ColorRect.new()
	c.position=at
	c.size=Vector2(width,1)
	c.color=Color("#607163")
	c.mouse_filter=Control.MOUSE_FILTER_IGNORE
	parent.add_child(c)
	return c
