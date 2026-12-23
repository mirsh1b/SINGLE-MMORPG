extends SceneTree
var requests:Array=[]
func _initialize():call_deferred("_run")
func ask(ok:bool,msg:String)->bool:
	if not ok:push_error(msg);quit(1)
	return ok
func item(id:int,name:String,icon:String,quality:int,qty:int,kind:String="material")->Dictionary:
	return {"instanceId":id,"definitionId":id,"qty":qty,"name":name,"kind":kind,"quality":quality,"grade":1,
		"requiredClass":-1,"requiredLevel":1,"equipSlot":"","stats":{},"affixes":[],"icon":icon}
func listing(id:int,entry:Dictionary,seller:String,price:int,remaining:int,mine:bool=false,status:int=0)->Dictionary:
	return {"listingId":id,"sellerOwnerId":id+90,"sellerName":seller,"instanceId":entry.instanceId,"item":entry,
		"unitPrice":price,"originalQty":entry.qty,"remainingQty":remaining,"postedTick":100,"expiresTick":9000,
		"listingRevision":2,"state":status,"isMine":mine}
func capture(path:String):
	await RenderingServer.frame_post_draw
	var im:=root.get_texture().get_image()
	if im and not im.is_empty():im.save_png(path)
func _run():
	var bg:=TextureRect.new()
	bg.texture=load("res://tests/market_backdrop.png") if ResourceLoader.exists("res://tests/market_backdrop.png") else load("res://art/front/gate_landscape.png")
	bg.expand_mode=TextureRect.EXPAND_IGNORE_SIZE;bg.stretch_mode=TextureRect.STRETCH_SCALE;bg.size=Vector2(1280,720)
	root.add_child(bg)
	var ui=load("res://scripts/menu/market_panel.gd").new();root.add_child(ui)
	ui.action_requested.connect(func(a:String,p:Dictionary):requests.append([a,p.duplicate(true)]))
	var bag:Array=[];bag.resize(30);bag[0]=item(101,"Железная руда","ore",0,16);bag[1]=item(102,"Целебные травы","herb",0,12)
	var sword:=item(205,"Клинок следопыта","rare_sword",2,1,"equipment");sword.equipSlot="main_hand";sword.stats={"attack":34}
	var values:Array=[listing(1,item(201,"Кристалл","gem",2,7),"Лисса",15,7),
		listing(2,item(202,"Железная руда","ore",0,23),"Рун",3,16),
		listing(3,sword,"Мира",150,1),
		listing(4,item(204,"Целебные травы","herb",0,20),"Герой",5,15,true),
		listing(5,item(207,"Сосновая древесина","wood",0,10),"Герой",2,0,true,1)]
	var snap={"marketId":1,"marketName":"Липовец","marketAllowed":true,"gold":375,"revision":6,"currentTick":200,
		"listings":values,"bag":bag}
	ui.setup(snap,true);await process_frame
	if not ask(ui._listings().size()==3 and ui._listings()[0].listingId==2,"buy excludes own and inactive; fixed price order"):return
	ui.selected_id=2;ui._render_rows();ui.qty.value=4
	var frames:bool="--capture" in OS.get_cmdline_user_args()
	if frames:await capture("res://../market-buy.png")
	ui.primary.pressed.emit()
	if not ask(requests[-1][0]=="buy" and requests[-1][1].listingId==2 and requests[-1][1].instanceId==202 and requests[-1][1].qty==4 and requests[-1][1].unitPrice==3 and requests[-1][1].expectedRevision==6 and requests[-1][1].listingRevision==2,"buy request exact revisions"):return
	if not ask(ui.state.gold==375 and ui.state.listings[1].remainingQty==16,"buy no local mutation"):return
	ui.acknowledge(snap);ui._set_mode("mine");ui.selected_id=4;ui._render_rows()
	if not ask(ui._listings().size()==2,"own listings only"):return
	ui.primary.pressed.emit()
	if not ask(requests[-1][0]=="cancel" and requests[-1][1].listingId==4,"cancel exact listing"):return
	ui.acknowledge(snap);ui.selected_id=5;ui._render_rows();ui.primary.pressed.emit()
	if not ask(requests[-1][0]=="claim","claim from actual state"):return
	ui.acknowledge(snap);ui._set_mode("list");ui._select_bag(0);ui.qty.value=5;ui.unit_price.value=9;ui.ttl.select(0)
	snap.currentTick=205;ui.present(snap)
	if not ask(int(ui.qty.value)==5 and int(ui.unit_price.value)==9 and ui.ttl.selected==0,"live ticks preserve draft"):return
	if frames:
		await process_frame
		await capture("res://../market-list.png")
	ui.primary.pressed.emit()
	if not ask(requests[-1][0]=="list" and requests[-1][1].instanceId==101 and requests[-1][1].ttl==3000 and requests[-1][1].qty==5 and requests[-1][1].unitPrice==9,"list exact own instance price qty ttl"):return
	snap.marketAllowed=false;ui.present(snap)
	if not ask(ui.primary.disabled and requests.size()==4 and ui.state.bag[0].qty==16,"access gating and no local ownership change"):return
	print("MARKET UI PASS: actual listing fields, buy/list/cancel/claim intents, revisions, fixed price, no local mutation")
	quit()
