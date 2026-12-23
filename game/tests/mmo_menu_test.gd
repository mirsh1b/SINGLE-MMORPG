extends SceneTree
var routes:Array=[]
var guild_actions:Array=[]
func _initialize():call_deferred("_run")
func ask(ok:bool,msg:String)->bool:
	if not ok:push_error(msg);quit(1)
	return ok
func capture(path:String):
	await RenderingServer.frame_post_draw
	var im:=root.get_texture().get_image()
	if im and not im.is_empty():im.save_png(path)
func _run():
	var bg:=TextureRect.new()
	var path:="res://tests/menu_backdrop.png" if ResourceLoader.exists("res://tests/menu_backdrop.png") else "res://art/front/gate_landscape.png"
	bg.texture=load(path)
	bg.expand_mode=TextureRect.EXPAND_IGNORE_SIZE
	bg.stretch_mode=TextureRect.STRETCH_SCALE;bg.size=Vector2(1280,720)
	bg.mouse_filter=Control.MOUSE_FILTER_IGNORE
	root.add_child(bg)
	var menu=load("res://scripts/menu/mmo_menu.gd").new()
	root.add_child(menu)
	menu.action_requested.connect(func(k:String):routes.append(k))
	menu.guild_requested.connect(func(a:String,p:Dictionary):guild_actions.append([a,p]))
	var sample:Array=[]
	var names:=["Герой","Лисса","Рун","Кай","Мира","Тарен","Брен","Ная","Альрик","Сая","Нор","Элир","Кори"]
	for i in names.size():
		sample.append({"id":i+1,"name":names[i],"job":i%3,"level":((i+1)*3)%9+1,"xp":30+i*7})
	sample[2].elo=1314;sample[2].wins=3;sample[2].losses=1
	sample[4].elo=1190;sample[4].wins=1;sample[4].losses=2
	sample[6].elo=1200;sample[6].matches=0
	sample[0].gearScore=37;sample[2].gearScore=0;sample[5].gearScore=122
	var snap:={"playerId":1,"leaders":sample,"availability":{"arena":false},"guild":{"available":false}}
	menu.present(snap)
	var badge:=Label.new();badge.text="ПРОТОТИП · ТЕСТОВЫЕ ДАННЫЕ"
	badge.position=Vector2(845,680);badge.add_theme_font_size_override("font_size",15)
	badge.add_theme_constant_override("outline_size",4)
	badge.add_theme_color_override("font_color",Color("#ffe0b6"))
	root.add_child(badge)
	await process_frame
	var show_frames:bool="--capture" in OS.get_cmdline_user_args()
	if not ask(menu.buttons.size()==6 and menu.buttons[5].disabled,"6 routes, arena unavailable"):return
	if show_frames:await capture("res://../menu-toolbar.png")
	menu.buttons[0].pressed.emit();menu.buttons[1].pressed.emit();menu.buttons[4].pressed.emit()
	if not ask(routes==["character","inventory","map"],"external action routing"):return
	menu.buttons[3].pressed.emit()
	if not ask(menu.opened=="leaderboard" and menu.leaderboard.visible,"open leaderboard"):return
	var ranked:Array=menu.leaderboard._sorted()
	if not ask(ranked[0].level>=ranked[1].level and ranked.size()==13,"real sort and rows"):return
	if show_frames:
		await process_frame
		await capture("res://../menu-leaders.png")
	menu.leaderboard.mode_elo.pressed.emit()
	if not ask(menu.leaderboard._sorted().size()==2,"only real match rating, no zero-match default"):return
	menu.leaderboard.mode_gear.pressed.emit()
	var gear:Array=menu.leaderboard._sorted()
	if not ask(gear.size()==3 and gear[0].gearScore==122 and gear[2].gearScore==0,"authoritative Gear Score separate; absent not invented"):return
	if show_frames:
		await process_frame
		await capture("res://../menu-gear-score.png")
	menu.close_panel()
	menu.buttons[2].pressed.emit()
	if not ask(menu.guild.visible and menu.guild.register.disabled and menu.guild.join.disabled and guild_actions.is_empty(),"unavailable guild actions disabled"):return
	if show_frames:
		await process_frame
		await capture("res://../menu-guild.png")
	snap.guild={"available":true,"id":0,"canRegister":true,"canJoin":true,"availableGuilds":[{"id":21,"name":"Северная стража","memberCount":4}]}
	menu.present(snap)
	menu.guild.name_input.text="Новая гильдия"
	menu.guild.register.pressed.emit()
	if not ask(guild_actions==[["register",{"name":"Новая гильдия"}]],"register request only"):return
	snap.guild={"available":true,"id":77,"name":"Северная стража","role":"Лидер","memberCount":4,
		"members":[{"id":1,"name":"Герой","job":0,"level":4,"role":"Лидер"},{"id":3,"name":"Рун","job":2,"level":1,"role":"Офицер"},
		{"id":5,"name":"Мира","job":1,"level":7,"role":"Участник"},{"id":6,"name":"Тарен","job":2,"level":1,"role":"Участник"}],
		"canInvite":true,"canPromote":true,"canKick":true,"canLeave":true,
		"inviteCandidates":[{"id":9,"name":"Альрик"}]}
	menu.present(snap)
	menu.guild.rows.get_child(2).pressed.emit()
	if not ask(menu.guild.selected_member==5 and not menu.guild.promote.disabled,"real selected member permissions"):return
	if show_frames:
		await process_frame
		await capture("res://../menu-guild-member.png")
	menu.guild.promote.pressed.emit()
	if not ask(guild_actions[-1]==["promote",{"memberId":5}] and snap.guild.members[2].role=="Участник","request-only role change"):return
	menu.set_blocked(true)
	if not ask(not menu.toolbar.visible and not menu.has_open_panel(),"other modal blocking"):return
	print("MMO MENU PASS: real routes, sorted/paged leaders, no invented Elo, guild permissions and registration signals")
	quit()
