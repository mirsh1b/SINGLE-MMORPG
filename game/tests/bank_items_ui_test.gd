extends SceneTree
var requests:Array=[]
func _initialize():call_deferred("_run")
func ask(ok:bool,msg:String)->bool:
	if not ok:push_error(msg);quit(1)
	return ok
func item(id:int,name:String,icon:String,quality:int,qty:int)->Dictionary:
	return {"instanceId":id,"definitionId":id,"qty":qty,"name":name,"kind":"material","quality":quality,"grade":1,
		"requiredClass":-1,"requiredLevel":1,"equipSlot":"","stats":{},"affixes":[],"icon":icon}
func capture(path:String):
	await RenderingServer.frame_post_draw
	var im:=root.get_texture().get_image()
	if im and not im.is_empty():im.save_png(path)
func button(at:Vector2,pressed:bool):
	var ev:=InputEventMouseButton.new();ev.button_index=MOUSE_BUTTON_LEFT;ev.pressed=pressed
	ev.position=at;ev.global_position=at;ev.button_mask=MOUSE_BUTTON_MASK_LEFT if pressed else 0
	Input.parse_input_event(ev);await process_frame
func motion(at:Vector2,relative:Vector2,pressed:bool):
	var ev:=InputEventMouseMotion.new();ev.position=at;ev.global_position=at
	ev.relative=relative;ev.button_mask=MOUSE_BUTTON_MASK_LEFT if pressed else 0
	Input.parse_input_event(ev);await process_frame
func drag(from:Control,to:Control)->bool:
	var p:=from.get_global_rect().get_center();var q:=to.get_global_rect().get_center()
	await motion(p,Vector2.ZERO,false);await button(p,true)
	await motion(p+Vector2(24,18),Vector2(24,18),true);await motion(q,q-p-Vector2(24,18),true)
	var active:=root.gui_is_dragging();await button(q,false);await process_frame
	return active
func _run():
	var bg:=TextureRect.new()
	bg.texture=load("res://tests/bank_backdrop.png") if ResourceLoader.exists("res://tests/bank_backdrop.png") else load("res://art/front/gate_landscape.png")
	bg.expand_mode=TextureRect.EXPAND_IGNORE_SIZE;bg.stretch_mode=TextureRect.STRETCH_SCALE;bg.size=Vector2(1280,720)
	root.add_child(bg)
	var p=load("res://scripts/inventory/bank_items_panel.gd").new();root.add_child(p)
	p.action_requested.connect(func(a:String,v:Dictionary):requests.append([a,v.duplicate(true)]))
	var bag:Array=[];bag.resize(30)
	var bank:Array=[];bank.resize(60)
	bag[0]=item(101,"Железная руда","ore",0,16);bag[1]=item(102,"Целебные травы","herb",0,23)
	bag[2]=item(103,"Сосновая древесина","wood",0,12);bag[3]=item(104,"Осколок кристалла","gem",2,3)
	bag[6]=item(105,"Льняная ткань","cloth",1,14)
	bank[0]=item(201,"Кожа","leather",0,32);bank[1]=item(202,"Железная руда","ore",0,18)
	bank[5]=item(203,"Кристалл","gem",2,5);bank[30]=item(301,"Ткань","cloth",1,24)
	var snap={"revision":6,"bag":bag,"bank":bank,"bankAllowed":true,"gold":375,"bankBalance":1200,
		"character":{"name":"Герой","job":0,"level":11}}
	p.setup(snap,true);await process_frame
	if not ask(p.cells.size()==60 and p.allowed and p.cells[30].index==0,"30 bag + 30 visible bank cells"):return
	p._select(p.cells[0]);p.qty.value=4
	var frames:bool="--capture" in OS.get_cmdline_user_args()
	if frames:await capture("res://../bank-items.png")
	p._quick()
	if not ask(requests[-1][0]=="bank_deposit" and requests[-1][1].qty==4 and p.model.bag[0].qty==16,"partial deposit request only"):return
	p.next.pressed.emit()
	if not ask(p.bank_page==1 and p.cells[30].index==30,"absolute second page"):return
	if frames:
		if not ask(await drag(p.cells[3],p.cells[32]),"actual GUI drag"):return
	else:p.cells[32]._drop_data(Vector2.ZERO,{"source":{"zone":"bag","slot":3},"item":bag[3],"instanceId":104})
	if not ask(requests[-1][0]=="bank_deposit" and requests[-1][1].toSlot==32 and requests[-1][1].expectedRevision==6,"correct page transfer"):return
	p._select(p.cells[30]);p.qty.value=2;p._quick()
	if not ask(requests[-1][0]=="bank_withdraw" and requests[-1][1].fromSlot==30 and requests[-1][1].qty==2,"absolute withdrawal"):return
	snap.bankAllowed=false;p.apply_snapshot(snap)
	p._select(p.cells[0]);p._quick()
	if not ask(requests.size()==3 and p.transfer.disabled,"access disables requests"):return
	print("BANK ITEMS PASS: 30+60, absolute page addresses, partial deposit/withdraw, no local mutation, proximity gate")
	quit()
