extends RefCounted
const ATLAS:=preload("res://art/inventory/items.png")
const ICONS:=["iron_sword","shield","helmet","body","legs","boots","amulet","bow","staff","health_potion","mana_potion","herb","ore","wood","gem","scroll","coin_pouch","leather","cloth","ring","rare_sword","rare_shield","master_staff","book","greatsword"]
const QUALITY:=["Обычное","Добротное","Редкое","Мастерское"]
const COLORS:=[Color("#bdc6c1"),Color("#98d086"),Color("#78b9f1"),Color("#e9bf73")]
const GRADES:=["I","II","III","IV","V","VI"]
const GEAR:=["main_hand","off_hand","head","body","legs","boots","accessory"]
const GEAR_NAMES:=["Основная рука","Вторая рука","Голова","Доспех","Ноги","Обувь","Аксессуар"]
const CLASSES:=["Воин","Лучник","Маг","Мечник"]
const STATS:={"attack":"Урон","damage":"Урон","defense":"Защита","hp":"Здоровье","energy":"Энергия","speed":"Скорость","reach":"Дистанция","crit":"Крит. шанс"}
static func quality(i:Dictionary)->int:
	return clampi(int(i.get("quality",0)),0,3)
static func ink(i:Dictionary)->Color:
	return COLORS[quality(i)]
static func grade(i:Dictionary)->String:
	var n:=int(i.get("grade",0))
	return GRADES[n-1] if n>=1 and n<=6 else "—"
static func tex(i:Dictionary)->AtlasTexture:
	var n:int=ICONS.find(str(i.get("icon","")))
	if n<0:n=23
	var a:=AtlasTexture.new()
	a.atlas=ATLAS
	a.region=Rect2((n%6)*32,(n/6)*32,32,32)
	return a
static func is_gear(i:Dictionary)->bool:
	return str(i.get("equipSlot","")) in GEAR
static func display_stat(key:String)->String:
	return str(STATS.get(key,key))
