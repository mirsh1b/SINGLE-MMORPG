extends RefCounted
const FIRST:=["Герой","Лисса","Рун","Кай","Мира","Тарен","Брен","Ная","Альрик"]
const START:=["Аль","Бер","Вей","Гал","Дей","Иль","Кор","Лин","Мор","Ор","Рей","Сал","Тир","Фар","Эль","Юн"]
const END:=["вар","дис","лейн","мер","нас","рен","тис","фин","гар","лас","вин","ран","бир","мир","лан","тар"]
static func label(id:int)->String:
	if id<=0:return ""
	if id<=FIRST.size():return FIRST[id-1]
	var n:=id-FIRST.size()-1
	# Permanent display identity, not a random roll each time a chunk loads.
	return START[n%START.size()]+END[(int(n/START.size())+3*n)%END.size()]+("" if n<256 else " "+str(1+int(n/256)))
