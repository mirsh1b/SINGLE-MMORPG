extends SceneTree
var errors:=0
func ck(valid:bool,msg:String):
	if not valid:push_error(msg);errors+=1
func _initialize():call_deferred("_test")
func _test():
	var s=load("res://scenes/main.tscn").instantiate();s.save_folder_override=OS.get_temp_dir().path_join("actual-bank-%d-%d"%[OS.get_process_id(),Time.get_ticks_usec()])
	root.add_child(s);await process_frame
	s.expedition._create(0,"Роса",0);s.expedition._enter(0);s.set_process(false)
	var i:Dictionary=s.sim.inventory_state();var id:int=i.equipped.main_hand.instanceId;var gs:int=i.gearScore
	var take:={"fromZone":"equipped","fromSlot":"main_hand","toZone":"bag","toSlot":0,"instanceId":id,"qty":1,"expectedRevision":i.revision}
	ck(s.sim.inventory_action("unequip",take)==0,"Unequip sword")
	i=s.sim.inventory_state();ck(i.gearScore<gs,"Actual Gear Score change")
	var park:={"fromZone":"bag","fromSlot":0,"toZone":"bank","toSlot":47,"instanceId":id,"qty":1,"expectedRevision":i.revision}
	ck(s.sim.inventory_action("bank_deposit",park)!=0 and not i.bankAllowed,"Remote storage rejected")
	ck(s.sim.travel(Vector2(860.5,755.5)),"Real road to bank")
	while s.sim.ticks()<3700:s.sim.advance(.5,Vector2.ZERO,false)
	s._refresh();s._use_context();ck(s.services.state.get("open",false),"Bank clerk present")
	s.services.vault_button.pressed.emit();ck(s.bank_items.visible and s.bank_items.allowed,"Live vault opened")
	i=s.sim.inventory_state();park.expectedRevision=i.revision;s.bank_items.action_requested.emit("bank_deposit",park)
	i=s.sim.inventory_state();ck(i.bank.size()==60 and i.bank[47].instanceId==id and i.bag[0]==null,"Second page stored exact item #")
	var save:Dictionary=s.sim.snapshot();var other=ClassDB.instantiate("WorldBridge");ck(other.restore_snapshot(save) and other.enter_slot(0),"Native saved active world and bank items");i=other.inventory_state()
	ck(i.bank[47].instanceId==id,"Reload preserves original item in physical bank")
	var get_it:={"fromZone":"bank","fromSlot":47,"toZone":"bag","toSlot":4,"instanceId":id,"qty":1,"expectedRevision":i.revision}
	ck(other.inventory_action("bank_withdraw",get_it)==0 and other.inventory_state().bag[4].instanceId==id,"Withdraw same original sword")
	print("LIVE SAVED BANK: reached staff, 60 real cells, stored original gear, reloaded and withdrew same item; errors=",errors)
	quit(errors)
