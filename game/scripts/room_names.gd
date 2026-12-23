extends RefCounted
const TITLES:=["Цитадель","Рынок и аукцион","Регистрация арены","Банк","Трактир","Конюшни","Гильдейская управа"]
const SEALS:=["♜","◇","⚑","◆","✦","♞","✧"]
static func title(type:int)->String:return TITLES[type] if type>=0 and type<TITLES.size() else "Здание"
