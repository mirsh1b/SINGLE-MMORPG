extends SceneTree
var failures:=0
func check(ok:bool,msg:String)->void:
	if not ok:push_error(msg);failures+=1
func _initialize()->void:call_deferred("_run")
func travel(sim:WorldBridge,dst:Vector2)->bool:
	if not sim.travel(dst):return false
	for i in 2000:
		sim.advance(.5,Vector2.ZERO,false)
		var a:=sim.actors()
		if Vector2(a[2],a[3]).distance_to(dst)<.4:return true
	return false
func _run()->void:
	var sc=load("res://scenes/main.tscn").instantiate()
	root.add_child(sc);current_scene=sc;await process_frame
	sc.set_process(false)
	var sim:WorldBridge=sc.sim
	check(sim.create_slot(0,"Марен",0),"Create persistent profile")
	sc.expedition._enter(0)
	check(not sim.market_near(),"No remote access")
	var found:=false
	for site:Dictionary in sc.places:
		if site.name=="Каменный двор":
			found=travel(sim,site.position);break
	check(found,"Walk to real quarry")
	for i in 3:
		sim.advance(.1,Vector2.ZERO,true)
		for j in 5:sim.advance(.5,Vector2.ZERO,false)
	check(travel(sim,Vector2(823.5,785.5)),"Walk to auction customer side")
	sc._refresh();sc._action(1)
	check(sc.market.panel.visible,"E opens real auction panel")
	var data:Dictionary=sc.market.panel.state
	check(bool(data.get("marketAllowed")) and data.get("listings",[]).size()>0,"Live merchant offers")
	var item:Dictionary={}
	for i:Variant in data.get("bag",[]):
		if i is Dictionary and i.kind=="material":item=i;break
	check(not item.is_empty(),"Ore from actual resource node")
	if not item.is_empty():
		var purse:=int(data.gold);var amount:=int(item.qty)
		sc.market.panel.action_requested.emit("list",{"instanceId":int(item.instanceId),"qty":amount,"unitPrice":1,"ttl":3000,"expectedRevision":int(data.revision)})
		var fresh:Dictionary=sim.market_state()
		var lid:=0
		for row:Dictionary in fresh.get("listings",[]):
			if row.isMine:lid=int(row.listingId)
		check(lid>0,"Listing escrow created")
		var saved:=sim.snapshot();var other:=WorldBridge.new()
		check(int(saved.get("version",0))>=7 and other.restore_snapshot(saved) and other.enter_slot(0),"Market+roster save restored")
		var before:=int(other.market_state().get("gold",0))
		for i in 60:
			other.advance(.5,Vector2.ZERO,false)
			if int(other.market_state().get("gold",0))==purse+amount:break
		check(before==purse and int(other.market_state().get("gold",0))==purse+amount,"Actual merchant paid restored seller")
		print("Escrow=",lid," seller purse ",purse," -> ",other.market_state().get("gold")," units=",amount)
	print("LIVE MARKET: physical quarry, E, UI listing, restored escrow, finite purses; failures=",failures)
	quit(1 if failures else 0)
