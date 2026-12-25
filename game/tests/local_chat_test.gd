extends SceneTree
var failures:=0
func check(yes:bool,what:String):
	if not yes:push_error(what);failures+=1
func _initialize():call_deferred("_run")
func _run():
	var sc=load("res://scenes/main.tscn").instantiate()
	root.add_child(sc);current_scene=sc;await process_frame
	sc.hud._choose(0)
	var chat=sc.hud.chat
	var e:=InputEventKey.new();e.keycode=KEY_ENTER;e.pressed=true
	root.push_input(e,true);await process_frame
	check(chat.expanded and chat.editor.has_focus(),"Enter opens offline chat")
	chat.editor.text_submitted.emit("/кто")
	check(not chat.expanded and chat.records[-1].begins_with("Рядом: "),"Actual nearby NPC query")
	chat.open();chat.editor.text_submitted.emit("/где")
	check(chat.records[-1].contains("Зелёный"),"Real physical region")
	chat.open();chat.editor.text_submitted.emit("/цель")
	check(not chat.records[-1].begins_with("Герой: "),"Real resident intent")
	chat.open();chat.editor.text_submitted.emit("/характер Лисса")
	var traits:Dictionary=sc.sim.resident_traits(2)
	check(chat.records[-1].contains("смелость %d"%traits.bravery),"Report came from persistent NPC traits")
	chat.open();chat.editor.text_submitted.emit("/навыки Лисса")
	check(chat.expanded and chat.feed.text.contains("Реакция %d"%traits.reaction) and chat.records[-3].contains("Упорство %d"%traits.persistence),"Skill report remains visible")
	check(chat.records[-2].contains("Темп прокачки %d/100"%traits.leveling_pace) and chat.records[-1].contains("%d%%"%traits.break_percent),"Separate pace and scheduled breaks")
	chat.editor.text_submitted.emit("/навыки Рун")
	check(chat.records[-2].contains("Заядлый гриндер"),"Run has his own pace")
	chat.editor.text_submitted.emit("/навыки")
	check(chat.records[-6].contains("Навыки из 100"),"Nearest resident skills")
	chat.close()
	chat.open();var count:int=chat.records.size()
	chat.editor.text_submitted.emit("Привет всем")
	check(chat.records.size()==count+1 and chat.records[-1]=="Герой: Привет всем","No fabricated NPC response")
	var resource:float=sc.sim.actors()[9]
	chat.open()
	sc._action(0)
	check(sc.sim.actors()[9]==resource,"Typing cannot consume skill energy")
	chat.close()
	sc._action(0)
	check(sc.sim.actors()[9]<resource and sc.sim.cooldown()==15,"Actual hotbar uses stamina and cooldown")
	check(sc.sim.actors().size()==2000*18,"Population unchanged")
	print("LOCAL CHAT: Enter, focus, real roster/location/goal, player input; failures=",failures)
	quit(1 if failures else 0)
