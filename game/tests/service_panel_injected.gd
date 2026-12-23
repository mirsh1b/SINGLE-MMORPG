extends SceneTree
# Presentation signal test with injected state. No native balance changes are simulated.
const ServicePanel=preload("res://scripts/service_panel.gd")
var fail:=0
var sent:Array=[]
var closes:=0
func _initialize()->void:call_deferred("_test")
func check(ok:bool,what:String)->void:
	if not ok:
		push_error(what);fail+=1
func _test()->void:
	var p:=ServicePanel.new()
	root.add_child(p)
	await process_frame
	p.command.connect(func(action:int,amount:int):sent.append([action,amount]))
	p.dismissed.connect(func():closes+=1)
	var data={"station":1003,"kind":1,"staff_name":"Рун","open":true,"gold":47,"bank":23,"food":2,"stock":0,"price":0,"resting":false,"message":""}
	p.present(data)
	check(p.visible and p.primary.text=="Внести" and p.secondary.text=="Снять","bank actions")
	check(p.money_label.text=="47" and p.bank_label.text=="23","authoritative initial balance")
	p.qty.value=9
	p.primary.pressed.emit();p.secondary.pressed.emit()
	check(sent==[[1,9],[2,9]],"exact bank intent values")
	check(p.money_label.text=="47" and p.bank_label.text=="23","no client-side balance mutation")
	data.gold=38;data.bank=32;data.message="Внесено 9"
	p.present(data)
	check(p.money_label.text=="38" and p.bank_label.text=="32" and p.result_label.text=="Внесено 9","authoritative update")
	data.open=false;data.hours="утро — вечер"
	p.present(data)
	check(p.primary.disabled and p.secondary.disabled and "утро" in p.detail_label.text and "нет обслуживания" in p.staff_label.text,"closed state and provided hours")
	p.close_button.pressed.emit();check(not p.visible and closes==1,"close button")
	p.present({"station":1001,"kind":0,"staff_name":"Лисса","open":true,"gold":16,"bank":32,"food":0,"stock":5,"price":4,"resting":false})
	check(p.qty.value==1 and p.primary.text=="Купить рагу" and not p.secondary.visible and not p.eat_button.visible,"vendor view")
	p.qty.value=3;p.primary.pressed.emit()
	check(sent.back()==[0,3],"vendor emits quantity")
	p.present({"station":1002,"kind":2,"staff_name":"","open":true,"gold":16,"bank":32,"food":1,"stock":0,"price":0,"resting":false})
	check(not p.amount_row.visible and p.eat_button.visible,"rest and inventory view")
	p.primary.pressed.emit();p.eat_button.pressed.emit()
	check(sent[-2]==[3,1] and sent[-1]==[5,1],"rest and eat commands")
	p.present({"station":1002,"kind":2,"open":true,"resting":true,"food":0})
	p.primary.pressed.emit();check(sent.back()==[4,1],"end rest command")
	var e:=InputEventKey.new();e.keycode=KEY_ESCAPE;e.pressed=true
	p._input(e);check(not p.visible and closes==2,"Escape closes panel")
	print("ServicePanel: injected-state intents, disabled/closed states, bank/vendor/rest/eat and close; failures=",fail)
	quit(1 if fail else 0)
